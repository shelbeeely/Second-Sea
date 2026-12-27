"""Check native cadence, job boundaries and real MP4 sample durations."""
import subprocess
import tempfile
import unittest
from pathlib import Path

from director.vfr import Schedule, load


class VariableRate(unittest.TestCase):
    def test_every_partition(self):
        for cut, frames, offset in (("extended", 2671, 0), ("bathysphere", 1735, 612)):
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
