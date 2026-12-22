"""Tests run after the solver bake. No network services or GPU required."""
import hashlib
import json
import os
from pathlib import Path
import subprocess as sp
import tempfile
import unittest
import wave

import numpy as np

import deliver
import film
import score
import review


def render_raw(ids, jobs, width=480):
    out = sp.check_output([str(film.RENDERER), str(film.CACHE), str(width), *map(str, ids)],
                          env={**os.environ, "OMP_NUM_THREADS": str(jobs)}, stderr=sp.DEVNULL)
    return np.frombuffer(out, np.uint8).reshape(len(ids), width*17//40, width, 3)


class Edit(unittest.TestCase):
    def test_seven_cuts(self):
        for n, name in zip((0, 144, 252, 360, 540, 684, 864),
                           ("Open water", "The call", "Undertow", "Breach", "Iris", "Descent", "The second sea")):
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

    def test_every_shot_at_any_size(self):
        # A small proof has to be the same picture as a large one, glow included.
        ids = [60, 200, 330, 474, 640, 800, 1030]
        self.assertGreater(render_raw(ids, 4, 160).std(), 9)
        small, large = render_raw(ids, 4, 320).astype(float), render_raw(ids, 4, 960).astype(float)
        large = large.reshape(len(ids), 136, 3, 320, 3, 3).mean(axis=(2, 4))
        for n, a, b in zip(ids, small, large):
            self.assertLess(np.abs(a.mean(axis=(0, 1))-b.mean(axis=(0, 1))).max(), 5, n)

    def test_exposure_is_continuous(self):
        # Away from cuts, notes and lightning, no shot may flicker.
        for first in (100, 300, 440, 672, 800, 978, 1010):
            frames = render_raw(range(first, first+4), 4).astype(float)
            self.assertLess(abs(np.diff(frames.mean(axis=(1,2,3)))).max(), 1.5, first)

    def test_split_level(self):
        # Two seas, two colours: steel blue above the line, green below it.
        frame = render_raw([1015], 4)[0].astype(float)
        # The great bell is gold on purpose, so the water is read to its left.
        # The sign is brass too, so the sky is read beyond the tower.
        sky, city = frame[10:60, :130], frame[150:200, :200]
        self.assertGreater(sky[..., 2].mean(), 1.1*sky[..., 1].mean())
        self.assertGreater(city[..., 1].mean(), 1.2*city[..., 2].mean())
        self.assertGreater(city[..., 1].mean(), 3*city[..., 0].mean())

    def test_title_is_revealed_and_held(self):
        # Brass in the sky and ivory under water; nothing else in either box is warm.
        # The lamp crosses the letters at 1008-1014, so the hold is measured after it.
        ids = [940, 1020, 1056]
        frames = render_raw(ids, 3).astype(float)
        for rows, columns, floor in ((slice(33, 68), slice(190, 446), .15), (slice(104, 113), slice(246, 390), .12)):
            box = frames[:, rows, columns]
            ink = ((box[..., 0] > 95) & (box[..., 0] > box[..., 2]+15)).mean(axis=(1, 2))
            self.assertLess(ink[0], .01)
            self.assertGreater(ink[1], floor)
            self.assertAlmostEqual(ink[1], ink[2], delta=.03)

    def test_timeline(self):
        states = [json.loads(row) for row in sp.check_output(
            [film.RENDERER, "--timeline"], text=True).splitlines()]
        self.assertEqual([s["frame"] for s in states], list(range(1080)))
        self.assertEqual(sum(s["local"] == 0 for s in states), 7)

    def test_plate_moves(self):
        first, second = render_raw([472, 480], 2).astype(float)
        self.assertGreater(np.abs(first-second).mean(), 2)

    def test_parts_cover_the_film_evenly(self):
        cost = deliver.costs()
        self.assertEqual(len(cost), film.FRAMES)
        self.assertEqual(deliver.plan("proofs"), ["stills"])
        for quality in ("preview", "master", "uhd"):
            parts = deliver.plan(quality)
            self.assertEqual(parts[0], "stills")
            spans = [tuple(map(int, p.split("-"))) for p in parts[1:]]
            self.assertLessEqual(len(spans), deliver.MACHINES)
            self.assertEqual([a for a, _ in spans]+[film.FRAMES], [0]+[b for _, b in spans])
            work = [sum(cost[a:b]) for a, b in spans]
            self.assertLess(max(work), 1.1*min(work))

    def test_rgb_manifests(self):
        self.assertEqual(list(review.intervals([0, 1, 2, 10, 12, 13])), ["0–2", "10", "12–13"])
        ref = Path("review/reference.frames")
        if ref.exists():
            hashes = film.frame_hashes(ref)
            self.assertEqual(list(hashes), list(range(film.FRAMES)))
            self.assertEqual(hashes[0], hashes[1079])
            self.assertGreater(len(set(hashes.values())), 1065)


class Assets(unittest.TestCase):
    def test_title_face_is_pinned(self):
        folder = Path("assets/fonts")
        digest = hashlib.sha256((folder/"Federo-Regular.ttf").read_bytes()).hexdigest()
        self.assertEqual(digest, "5284628c38309ec5046a6bf231e038eaf84c46df03602690607af56cac2b9bc7")
        self.assertIn(digest, (folder/"README.md").read_text())
        self.assertIn("SIL OPEN FONT LICENSE Version 1.1", (folder/"OFL.txt").read_text())

    def test_missing_font_is_an_error(self):
        # No silent substitution: away from the repository the title must fail.
        with tempfile.TemporaryDirectory() as temp:
            run = sp.run([film.RENDERER.resolve(), film.CACHE.resolve(), "320", "1015"],
                         cwd=temp, stdout=sp.DEVNULL, stderr=sp.PIPE, text=True)
        self.assertNotEqual(run.returncode, 0)
        self.assertIn("Federo", run.stderr)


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
        self.assertAlmostEqual(score.loudness(data.T), score.LOUDNESS, delta=.5)
        self.assertTrue(np.max(np.abs(data[-100:])) < .005)
        events = json.loads((film.BUILD/"score.json").read_text())
        self.assertTrue(any(e["source"] == "Buoy bell" for e in events))
        self.assertTrue(any(e["source"] == "Bathysphere pressure motor" for e in events))
        for voice in ("Mother sings the signal", "Calf", "Breach", "Title bell"):
            self.assertTrue(any(e["source"] == voice for e in events), voice)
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
