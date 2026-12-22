"""Tests run after the solver bake. No network services or GPU required."""
import json
import os
from pathlib import Path
import subprocess as sp
import tempfile
import unittest
import wave

import numpy as np

import film
import score
import review


def render_raw(ids, jobs):
    out = sp.check_output([str(film.RENDERER), str(film.CACHE), "480", *map(str, ids)],
                          env={**os.environ, "OMP_NUM_THREADS": str(jobs)}, stderr=sp.DEVNULL)
    return np.frombuffer(out, np.uint8).reshape(len(ids), 204, 480, 3)


class Edit(unittest.TestCase):
    def test_seven_cuts(self):
        for n, name in zip((0, 144, 252, 360, 540, 684, 864),
                           ("Headland", "The call", "Undertow", "Breach", "Iris", "Transit", "The second sea")):
            state = film.describe(n)
            self.assertEqual(state["shot"], name)
            self.assertEqual(state["local"], 0)
            self.assertEqual(state["audio_samples"], [n*2000, (n+1)*2000])
            for path in state["sources"]:
                self.assertTrue(Path(path).is_file())

    def test_notes_meet_picture(self):
        for onset, midi in score.CALL + score.REPLY + score.RETURN:
            n = round(onset * film.FPS)
            state = film.describe(n)
            self.assertGreater(state["reply"] if 23 < onset < 28 else state["call"], .79)
            self.assertIn((onset, midi), [(e["start"], e["midi"]) for e in state["active_events"]
                                           if e["source"] == "Signal"])

    def test_endpoints_and_range(self):
        self.assertFalse(render_raw([0, 1079], 2).any())
        for n in (-1, 1080):
            bad = sp.run([film.RENDERER, "--inspect", str(n)], stdout=sp.DEVNULL)
            self.assertNotEqual(bad.returncode, 0)

    def test_out_of_order_and_thread_count(self):
        ids = [41, 183, 317, 455, 595, 744, 993]
        chronological = render_raw(ids, 1)
        np.testing.assert_array_equal(chronological, render_raw(ids[::-1], 3)[::-1])
        for frame in chronological:
            self.assertGreater(np.std(frame), 9)
            self.assertGreater(np.max(frame), 98)
            self.assertLess(np.mean(frame), 204)

    def test_water_reflection_is_continuous(self):
        # A ridge outside the frame previously caused an exposure jump at 266.
        frames = render_raw([264,265,266,267], 2).astype(float)
        self.assertLess(abs(np.diff(frames.mean(axis=(1,2,3)))).max(), 3.0)

    def test_timeline(self):
        states = [json.loads(row) for row in sp.check_output(
            [film.RENDERER, "--timeline"], text=True).splitlines()]
        self.assertEqual([s["frame"] for s in states], list(range(1080)))
        self.assertEqual(sum(s["local"] == 0 for s in states), 7)

    def test_plate_moves(self):
        first, second = render_raw([472, 480], 2).astype(float)
        self.assertGreater(np.abs(first-second).mean(), 2)

    def test_rgb_manifests(self):
        self.assertEqual(list(review.intervals([0, 1, 2, 10, 12, 13])), ["0–2", "10", "12–13"])
        ref = Path("review/reference.frames")
        if ref.exists():
            hashes = film.frame_hashes(ref)
            self.assertEqual(list(hashes), list(range(film.FRAMES)))
            self.assertEqual(hashes[0], hashes[1079])
            self.assertGreater(len(set(hashes.values())), 1065)


class Solvers(unittest.TestCase):
    def test_bullet_buoy_and_clapper(self):
        states = np.fromfile(film.CACHE/"buoy.bin", "<f4").reshape(144, 4)
        self.assertTrue(np.isfinite(states).all())
        self.assertGreater(np.ptp(states[:, 2]), .08)
        self.assertLess(abs(states[:, 2]).max(), .55)
        self.assertGreater(np.ptp(states[:, 3]-states[:, 2]), .18)

    def test_ocean_and_particles(self):
        waves = [np.fromfile(film.CACHE / f"sea{n:04d}.bin", "<f4").reshape(256,256,3) for n in (53,54)]
        self.assertTrue(np.isfinite(waves).all())
        self.assertGreater(waves[0][:,:,2].std(), .04)
        self.assertGreater(np.mean(np.abs(waves[1]-waves[0])), .0001)
        drops = np.fromfile(film.CACHE/"rain048.bin", "<f4").reshape(-1, 7)
        foam = np.fromfile(film.CACHE/"foam050.bin", "<f4").reshape(-1, 8)
        self.assertLess(drops[:,5].mean(), -4)
        self.assertTrue(np.any(foam[:,5] < 0) and np.any(foam[:,5] > 0))

    def test_score_and_bell(self):
        with wave.open(str(film.BUILD/"score.wav"), "rb") as wav:
            self.assertEqual(wav.getnchannels(), 2)
            self.assertEqual(wav.getframerate(), 48000)
            self.assertEqual(wav.getnframes(), film.FRAMES*2000)
            data = np.frombuffer(wav.readframes(wav.getnframes()), "<i2").reshape(-1,2)/32768
        self.assertLess(np.max(np.abs(data)), .96)
        self.assertGreater(np.std(data[:,0]-data[:,1]), .009)
        self.assertTrue(np.max(np.abs(data[-100:])) < .005)
        events = json.loads((film.BUILD/"score.json").read_text())
        self.assertTrue(any(e["source"] == "Buoy bell" for e in events))
        self.assertTrue(any(e["source"] == "Bathysphere pressure motor" for e in events))
        self.assertGreaterEqual(sum(e["source"] == "Pressure lock and cable ratchet" for e in events), 5)

    def test_h264_aac_clip(self):
        with tempfile.TemporaryDirectory() as temp:
            out = Path(temp)/"clip.mp4"
            film.render(591, 603, 480, 640, out)
            info = json.loads(sp.check_output(["ffprobe", "-v", "error", "-show_streams", "-of", "json", out]))
            picture, sound = info["streams"]
            self.assertEqual((picture["codec_name"], sound["codec_name"]), ("h264", "aac"))
            self.assertEqual(int(picture["nb_frames"]), 12)
            self.assertAlmostEqual(float(picture["duration"]), .5)
            self.assertAlmostEqual(float(sound["duration"]), .5, places=3)
            self.assertEqual(len(film.frame_hashes(out.with_suffix(".frames"))), 12)
