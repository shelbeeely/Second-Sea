"""Check native cadence, job boundaries and real MP4 sample durations."""
import subprocess
import tempfile
import unittest
from pathlib import Path

from director.vfr import Schedule, load


class VariableRate(unittest.TestCase):
    def test_every_partition(self):
        for cut, frames, offset in (("extended", 3775, -1092), ("bathysphere", 3775, -1092)):
            schedule = load(cut, frames)
            durations = [b-a for a,b in zip(schedule.ticks, schedule.ticks[1:]+[schedule.end])]
            self.assertEqual(set(durations), {1, 2, 5})
            self.assertEqual(sum(durations), frames*5)
            for a in range(frames):
                cmd = schedule.raw("shot", offset, a, a+1, 160)
                self.assertEqual(cmd[3], schedule.ticks[schedule.index(a)] + offset*5)
                self.assertEqual(cmd[4]-cmd[3], sum(durations[schedule.index(a):schedule.index(a+1)]))

    def test_bad_cues(self):
        for start, fps in [(0, 60), (-1, 60), (.01, 24), (.125, 30), (1, 24), (.05, 60)]:
            with self.assertRaises(ValueError):
                Schedule([{"start": 0, "fps": 24}, {"start": start, "fps": fps}], 24)

    def test_mux_and_reject_retimed_frames(self):
        timing = Schedule([{"start": 0, "fps": 24}, {"start": .25, "fps": 60},
                           {"start": .5, "fps": 120}, {"start": .75, "fps": 24}], 24)
        with tempfile.TemporaryDirectory() as tmp:
            movie = Path(tmp)/"ticks.mp4"
            subprocess.run(["ffmpeg", "-v", "error", "-f", "lavfi", "-i", "testsrc2=s=64x48:r=120",
                            "-frames:v", str(len(timing.ticks)), "-c:v", "libx264",
                            "-fps_mode:v", "passthrough", *timing.mux_args(), movie], check=True)
            timing.verify(movie)
            timing.ticks[1] += 1
            with self.assertRaises(RuntimeError):
                timing.verify(movie)

    def test_direct_hdr_with_only_phone_audio(self):
        from unittest.mock import patch
        import pixel
        import film
        import hashlib
        timing = Schedule([{"start": 0, "fps": 24}, {"start": .25, "fps": 60},
                           {"start": .5, "fps": 120}, {"start": .75, "fps": 24}], 24)
        with tempfile.TemporaryDirectory() as tmp, patch.multiple(pixel, WIDTH=128, HEIGHT=64):
            folder = Path(tmp)
            movie, audio, order = (folder/name for name in ("test.mp4", "phone.wav", "order.txt"))
            subprocess.run(["ffmpeg", "-v", "error", "-f", "lavfi", "-i", "anullsrc=r=48000:cl=stereo",
                            "-t", "1", "-c:a", "pcm_s24le", audio], check=True)
            frames = [bytes((i, 100, 240))*128*64 for i in range(len(timing.ticks))]
            # Enough short Matroska parts to accumulate a full clock tick
            # of rounding error if concat timestamps leak into the hashes.
            parts = [frames[i:i+2] for i in range(0, len(frames), 2)]
            for i, part in enumerate(parts):
                subprocess.run(["ffmpeg", "-v", "error", "-f", "rawvideo", "-pix_fmt", "rgb24",
                                "-s", "128x64", "-r", "120", "-i", "-", "-c:v", "utvideo",
                                "-pix_fmt", "gbrp", folder/f"{i}.mkv"], input=b"".join(part), check=True)
            order.write_text("".join(f"file '{i}.mkv'\n" for i in range(len(parts))))
            pixel.encode(order, movie, audio, timing=timing)
            report = pixel.validate(movie, "VFR", 24, timing=timing)
            self.assertEqual(report["audio"], [("flac", 2, 48000)])
            self.assertEqual(film.frame_hashes(movie.with_suffix(".frames")),
                             {i: hashlib.sha256(f).hexdigest() for i, f in enumerate(frames)})
