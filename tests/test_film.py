"""Tests run after the solver bake. No network services or GPU required."""
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import re
import subprocess as sp
import tempfile
import unittest
from unittest import mock
import wave

import numpy as np
from scipy.io import wavfile

import deliver
import film
import score
import review


def render_raw(ids, jobs, width=480, *, pov="wide"):
    out = sp.check_output([str(film.RENDERER), str(film.CACHE), str(width), "--crash-pov", pov, *map(str, ids)],
                          env={**os.environ, "OMP_NUM_THREADS": str(jobs)}, stderr=sp.DEVNULL)
    return np.frombuffer(out, np.uint8).reshape(len(ids), width*17//40, width, 3)


class Notice(unittest.TestCase):
    def test_disclaimer_travels_with_the_film(self):
        # One wording, in every place somebody could meet the film without us.
        self.assertIn("unofficial, non-profit fan work", film.DISCLAIMER)
        self.assertIn("not affiliated with or endorsed by 2K Games or Take-Two Interactive", film.DISCLAIMER)
        self.assertEqual(Path("DISCLAIMER.md").read_text().split("**")[1], film.DISCLAIMER)
        self.assertIn(film.DISCLAIMER, Path("README.md").read_text()[:900])
        # The maker of the statue is named wherever the film or its source goes.
        for text in (film.CREDIT, Path("README.md").read_text(), Path("DISCLAIMER.md").read_text(), Path("src/colossus.h").read_text()):
            for part in ("BioShock statue", "JlJ", "cults3d.com/en/3d-model/gadget/bioshock-statue", "creativecommons.org/licenses/by/4.0"):
                self.assertIn(part, text)


class Edit(unittest.TestCase):
    def test_four_shots(self):
        for n, name in zip((0, 144, 252, 360),
                           ("City below", "Undertow", "The call", "The second sea")):
            state = film.describe(n)
            self.assertEqual(state["shot"], name)
            self.assertEqual(state["local"], 0)
            self.assertEqual(state["audio_samples"], [n*2000, (n+1)*2000])          # they lie before the wait
            for path in state["sources"]:
                self.assertTrue(Path(path).is_file())

    def test_notes_meet_picture(self):
        # The lamp flashes the three notes, before her and after her. Only the whale sings them.
        for cue, _ in score.CALL + score.RETURN:
            self.assertGreater(film.describe(round(score.film_time(cue) * film.FPS))["call"], .79)
        data = wavfile.read(film.BUILD/"score.wav")[1].mean(axis=1)/32768
        def tone(at, midi):
            part = data[round(at*48000):][:24000]*np.hanning(24000)
            pitch = np.fft.rfftfreq(1 << 17, 1/48000)
            return (np.abs(np.fft.rfft(part, 1 << 17))[np.abs(pitch/score.hz(midi)-1) < .03]**2).sum()
        for cue, midi in score.REPLY:
            onset = score.film_time(cue)
            state = film.describe(round(onset * film.FPS))
            self.assertGreater(state["reply"], .79)
            self.assertIn("Mother sings the signal", [e["source"] for e in state["active_events"]])
            self.assertGreater(tone(onset+.1, midi), 4*tone(onset-.65, midi), midi)

    def test_endpoints_and_range(self):
        first, last = render_raw([0, film.FRAMES-1], 2)
        self.assertFalse(first.any())
        self.assertGreater(last.std(), 9)
        for n in (-1, film.FRAMES):
            bad = sp.run([film.RENDERER, "--inspect", str(n)], stdout=sp.DEVNULL)
            self.assertNotEqual(bad.returncode, 0)

    def test_out_of_order_and_thread_count(self):
        ids = [62, 163, 243, 291, 401, 740, 850, 924, 1030, 1187]
        chronological = render_raw(ids, 1)
        np.testing.assert_array_equal(chronological, render_raw(ids[::-1], 3)[::-1])
        for frame in chronological:
            self.assertGreater(np.std(frame), 9)
            self.assertGreater(np.max(frame), 98)
            self.assertLess(np.mean(frame), 204)

    def test_every_shot_at_any_size(self):
        # A small proof has to be the same picture as a large one, glow included.
        ids = [60, 170, 250, 330, 460, 770, 924, 1040, 1174]
        self.assertGreater(render_raw(ids, 4, 160).std(), 9)
        small, large = render_raw(ids, 4, 320).astype(float), render_raw(ids, 4, 960).astype(float)
        large = large.reshape(len(ids), 136, 3, 320, 3, 3).mean(axis=(2, 4))
        for n, a, b in zip(ids, small, large):
            self.assertLess(np.abs(a.mean(axis=(0, 1))-b.mean(axis=(0, 1))).max(), 5, n)

    def test_no_pixel_goes_missing(self):
        # The illuminated crown, where the renderer says that the lamp is.
        frames = render_raw([295,296,297], 3, 960).astype(float)
        for n, frame in enumerate(frames, 295):
            x,y = (round(v/2) for v in film.describe(n)["lamp_xy"])
            self.assertGreater(frame[y-3:y+4,x-3:x+4].mean(), 60)

    def test_exposure_is_continuous(self):
        # Away from cuts, notes and lightning, no shot may flicker. The turn from
        # the city to the wide storm has a test of its own: see test_joins. The lens of the
        # lamp faces us at 306 and 324, and the lightning follows. At 504 the lens begins its way back by the time
        # of the ride, which only the director knows: that join is in test_joins too.
        for first in (52, 204, 308, 380, 420, 480, 500, 532, 618, 700, 840, 912, 930, 970, 1020, 1122, 1154, 1184):
            frames = render_raw(range(first, first+4), 4).astype(float)
            self.assertLess(abs(np.diff(frames.mean(axis=(1,2,3)))).max(), 1.5, first)

    def test_split_level(self):
        # Two seas, two colours: the blue of a moonlit night above the line, green below it. It was a grey
        # day until 2026-12-28, when the owner asked for the night of the crash.
        frame = render_raw([1159], 4)[0].astype(float)
        # Hephaestus with its lava and the statue's fan light the water round them on
        # purpose, so it is read low down between the two. The sign is brass, so
        # the sky is read beyond the tower, and clear of the halo of the tail that burns there: up to column 130
        # it had that in it, and the fire is as bright as fire now.
        sky, city = frame[10:60, :110], frame[186:204, 200:232]
        red, green, blue = sky.mean(axis=(0, 1))
        self.assertTrue(red < .8*green and green < .95*blue and blue < 140, (red, green, blue))
        self.assertGreater(city[..., 1].mean(), 1.2*city[..., 2].mean())
        self.assertGreater(city[..., 1].mean(), 1.5*city[..., 0].mean())

    def test_opening_words_and_sign(self):
        # All three films have the owner's red words over the wreck, where he comes up. The brass sign over them comes only when it is asked for.
        # It is read beside the fin of the tail, whose yellow edge shines in the fire.
        brass = lambda f: ((f[20:49, 204:310, 0] > 95) & (f[20:49, 204:310, 0] > f[20:49, 204:310, 2]+15)).mean()
        red = lambda f, box: ((f[box][..., 0] > 85) & (f[box][..., 1] < 60)).mean()
        # Alone they stand in two lines and one, with the lighthouse between them. Under the sign, side by side.
        places = {"words": (np.s_[26:66, 224:302], np.s_[72:112, 256:314], np.s_[50:100, 360:436]), "sign": (np.s_[50:80, 160:292],)}
        for title, boxes in places.items():
            with self.subTest(title), mock.patch.dict(os.environ, SECOND_SEA_TITLE=title):
                for pov in ("wide", "jack", "follow"):
                    sky, middle, last = render_raw([152, 216, 248], 3, pov=pov).astype(float)
                    self.assertLess(max(brass(sky), *(red(sky, b) for b in boxes)), .01)
                    for b in boxes:
                        self.assertGreater(red(last, b), .05)
                    if title == "sign":
                        self.assertGreater(brass(middle), .15)
                        self.assertAlmostEqual(brass(middle), brass(last), delta=.06)
                    else:
                        self.assertLess(red(last, np.s_[60:125, 318:352]), .01)          # nothing is written over the tower
                        self.assertLess(((middle[20:49, 146:310, 0] > 95) & (middle[20:49, 146:310, 1] > 80)).mean(), .02)
        with mock.patch.dict(os.environ, SECOND_SEA_TITLE="SIGN"), self.assertRaises(sp.CalledProcessError):
            render_raw([152], 1)

    def test_title_is_heard_when_it_is_seen(self):
        text = Path("src/title.h").read_text()
        value = lambda name: float(re.search(rf"\b{name}=(\d*\.?\d+)f", text)[1])
        self.assertEqual((value("STILL"), value("BRUSH")), (score.STILL, score.BRUSH))
        self.assertAlmostEqual(score.film_time(value("OPENS")+score.RISE), 6, places=4)
        events = json.loads((film.BUILD/"score.json").read_text())
        first = lambda name: min((e["start"] for e in events if e["source"] == name), default=None)
        sign = score.TITLE == "sign"
        begins, pace = (value("STILL")-value("OPENS"), value("BRUSH")) if sign else (value("BEGINS"), value("PACE"))
        self.assertAlmostEqual(first("Tagline"), 6+begins+.1/pace, delta=.1)
        self.assertLess(begins+2.46/pace, 4)                  # they stand a while before the cut
        # Without the sign nothing is hauled out of the water.
        for voice in ("Sign hauled up", "Water off the sign", "Sign dripping", "Title bell"):
            self.assertEqual(first(voice) is not None and first(voice) < 10.5, sign, voice)

    def test_the_way_down(self):
        # The city seen below the swimmer is there in full as soon as it is cut to (owner, 2026-12-31): green light in the water
        # and the lamps themselves, and so it stays all the way down.
        ids = [114, 522, 595, 680, 840, 1060]
        reveal, first, town_, lock, whale, all_ = render_raw(ids, 4).astype(float)
        green = lambda f, box: f[box][..., 1].mean()-f[box][..., 2].mean()
        # Sample submerged towers below the split, away from the orange signs.
        for patch in (reveal[120:142, 220:310], reveal[143:165, 315:405]):
            self.assertGreater(patch[..., 1].mean(), 1.02*patch[..., 0].mean())
        self.assertGreater(green(reveal, (slice(120, 142), slice(220, 310))), 10)
        town = (slice(120, 200), slice(200, 470))
        lamps = [(f[town][..., 0] > 110).mean() for f in (first, town_, lock, all_)]
        for f, lit in zip((first, town_, lock, all_), lamps):
            self.assertGreater(green(f, town), 5)
            self.assertGreater(lit, .01)
        # It comes up a little more behind her, when the names in it go on.
        self.assertGreater(all_[town].mean(), 1.1*lock[town].mean())
        self.assertGreater(lamps[3], lamps[2])

    def test_she_passes_behind_the_names(self):
        # The letters of FLEET HALL are as bright with her behind them as without her.
        with_, without = render_raw([948, 1150], 2, 960).astype(float)[:, 268:282, 766:852].max(axis=3)
        self.assertGreater(np.sort(without.ravel())[-120:].mean(), 150)
        self.assertGreater(np.sort(with_.ravel())[-120:].mean(), .9*np.sort(without.ravel())[-120:].mean())

    def test_cues_of_the_way_down(self):
        # What is heard starts when it is seen.
        events = json.loads((film.BUILD/"score.json").read_text())
        first = lambda name: min(e["start"] for e in events if e["source"] == name and e["start"] > 23)
        opens = 21+json.loads(Path("shots/arrival.json").read_text())["production"]["ride"]["boarding"]["gate"]
        self.assertAlmostEqual(first("Hydraulics"), opens, delta=.1)
        for name, at, by in (("Low strings count", 40.5, .1), ("Depth plate", 42.75, .05), ("Crabs", 45.4, .2), ("Arm on the window", score.aboard(json.loads(Path("shots/arrival.json").read_text())["production"]["ride"]["squid"]["time"]+1.7), .1),
                             ("Neon", 47.9, .1), ("Violins", 52.5, .1), ("Arches", 55.5, .05), ("Station", score.aboard(63.2), .1)):
            self.assertAlmostEqual(first(name), score.film_time(at), delta=by, msg=name)
        self.assertEqual(sum(e["source"] == "Depth plate" for e in events), 2)
        self.assertFalse([e for e in events if "rail" in e["source"].lower()])           # it runs free
        with wave.open(str(film.BUILD/"score.wav"), "rb") as wav:
            data = np.frombuffer(wav.readframes(wav.getnframes()), "<i2").reshape(-1, 2)/32768
        # The recording of Welcome to Rapture is synced to the picture: it is at its greatest as the city
        # opens before the window. Then little more than the water at the station.
        level = lambda a, b: score.loudness(data[int(a*48000):int(b*48000)].T)
        before, opens, after, back = level(82, 92), level(93.5, 104), level(118, 130), level(168, 174)
        self.assertGreater(before, -23)
        self.assertGreater(opens, max(before, after)+3)
        self.assertGreater(opens, back+6)
        self.assertGreater(back, -30)

    def test_one_storm(self):
        # The picture and the sound keep the same list of strikes, and light comes first.
        seen = re.findall(r"\{([\d.]+)f?,([\d.]+)f?\}", Path("src/storm.h").read_text().split("STORM[]=")[1].split(";")[0])
        self.assertEqual([(float(a), float(b)) for a, b in seen], [strike[:2] for strike in score.STRIKES])
        for name, file in (("WILD", "src/storm.h"), ("FORKS", "src/crash.h")):         # and so have the bolts of the painting
            table = Path(file).read_text().split(name+"[]=")[1].split(";")[0]
            seen = {}                                          # bolts that come down together make one clap, that of the brightest
            for at, power in re.findall(r"\{([\d.]+)f?,([\d.]+)f?,\{", table):
                seen[float(at)] = max(float(power), seen.get(float(at), 0))
            self.assertEqual(list(seen.items()), [tuple(map(float, x)) for x in getattr(score, name)])
        for light, _, thunder in score.STRIKES:
            self.assertLess(score.film_time(score.passing(light)), score.film_time(score.passing(thunder)))

    def test_pixel_shape_expands_the_vertical_field(self):
        # The Pixel canvas is taller than the 1920:816 cinema frame; it adds
        # vertical field instead of cropping or stretching the existing image.
        width = 160
        height = round(width * 1080 / 2424)
        for frame in (60, 1187):
            raw = sp.check_output([str(film.RENDERER), str(film.CACHE), str(width),
                                   "--shape", "pixel", str(frame)], stderr=sp.DEVNULL)
            self.assertEqual(len(raw), width * height * 3)
            image = np.frombuffer(raw, np.uint8).reshape(height, width, 3)
            self.assertGreater(image.std(), 5)
            if frame == 60:
                self.assertGreater(image[0].max(), 0)
                self.assertGreater(image[-1].max(), 0)

    def test_a_taller_picture_is_the_same_picture(self):
        # The wallpapers in the README look higher and lower than the film. What both show stands in the same place in both.
        cinema = render_raw([222], 1, 320, pov="jack")[0].astype(float)
        for shape, height, left, width in (("desktop", 180, 0, 320), ("phone", 374, 136, 166)):
            with self.subTest(shape):
                raw = sp.check_output([str(film.RENDERER), str(film.CACHE), "320", "--crash-pov", "jack", "--shape", shape, "222"], stderr=sp.DEVNULL)
                tall = np.frombuffer(raw, np.uint8).reshape(height, width, 3).astype(float)
                top = (height-136)//2
                off = [np.abs(tall[top+d:top+d+136]-cinema[:, left:left+width]).mean() for d in (-2, -1, 0, 1, 2)]
                self.assertLess(1.4*off[2], min(off[:2]+off[3:]), off)
                self.assertGreater(tall[:top].std(), 3)
                self.assertGreater(tall[top+136:].std(), 3)

    def test_pixel_internal_widths_are_simd_aligned(self):
        for quality in ("pixel24", "pixel60"):
            self.assertEqual(deliver.PRESETS[quality][1] % 8, 0)
        self.assertEqual(deliver.PRESETS["pixel60"][1], 3640)

    def test_a_part_is_cut_from_the_whole(self):
        # Three times as close: what is drawn is the same place in a picture three times as wide, with the light that comes from outside it.
        def draw(frame, width, *more):
            raw = sp.check_output([str(film.RENDERER), str(film.CACHE), str(width), "--crash-pov", "jack", *more, str(frame)], stderr=sp.DEVNULL)
            return np.frombuffer(raw, np.uint8).reshape(-1, width, 3).astype(float)
        # Water and tower; the tail, the fire and the sky, and no sea; the cabin he leaves; the city under him; the city from the water line.
        places = (222, 1280, 620), (222, 720, 420), (60, 900, 400), (120, 900, 500), (700, 1100, 560)
        with ThreadPoolExecutor(4) as pool:
            whole = {f: pool.submit(draw, f, 480) for f in {p[0] for p in places}}
            parts = [pool.submit(draw, f, 160, "--part", f"{x}:{y}:3") for f, x, y in places]
            for (frame, x, y), part in zip(places, parts):
                part, left, top = part.result(), x//4-80, y//4-34
                same = whole[frame].result()[top:top+68, left:left+160]
                with self.subTest(frame=frame, x=x):
                    self.assertLess(np.abs(part-same).mean(), 6); self.assertLess(np.abs((part-same).mean((0, 1))).max(), 3)
                    alike = lambda a, b: np.corrcoef(a.ravel(), b.ravel())[0, 1]
                    halves = [a.reshape(34, 2, 80, 2, 3).mean((1, 3)) for a in (part, same)]
                    self.assertGreater(alike(*halves), .98)
                    # The wide city has four looks a pixel, and each picture its own grain of them.
                    if frame != 700: self.assertGreater(alike(part, same), .97)

    def test_renderer_options(self):
        # An option that is misspelt or has no value draws nothing.
        for wrong in (("--shape", "square"), ("--rate", "25"), ("--grade", "cinema"), ("--shutter", "0"), ("--rate", "24junk"), ("--shutter", "1x"), ("--part", "960:408"), ("--part", "960:408:1"), ("--part", "960:408:4:4"), ("--part", "960:408:65"), ("--rate",)):
            done = sp.run([str(film.RENDERER), str(film.CACHE), "160", *wrong, "0"], capture_output=True)
            self.assertEqual((done.returncode, done.stdout), (2, b""), wrong)
        # Only Jack sees with Jack's eyes.
        done = sp.run([str(film.RENDERER), str(film.CACHE), "160", "--crash-pov", "follow", "0"], capture_output=True, env=os.environ | {"SECOND_SEA_CAMERA": "eye"})
        self.assertEqual((done.returncode, done.stdout), (2, b""))
        # No part yet of his swim, which is one wide picture turned as he looks.
        done = sp.run([str(film.RENDERER), str(film.CACHE), "160", "--crash-pov", "jack", "--part", "960:408:4", "300"], capture_output=True)
        self.assertEqual((done.returncode, done.stdout), (2, b""))

    def test_timeline(self):
        states = [json.loads(row) for row in sp.check_output(
            [film.RENDERER, "--timeline"], text=True).splitlines()]
        self.assertEqual([s["frame"] for s in states], list(range(film.FRAMES)))
        self.assertEqual(sum(s["local"] == 0 for s in states), 4)
        self.assertEqual((film.FRAMES, len({s["shot"] for s in states})), (1188, 4))
        # The film takes the same pieces of the clock in picture and in sound. The sound has the wait,
        # the ride and the lift besides, and is as long as the film.
        self.assertEqual([tuple(x*film.FPS for x in piece) for piece in score.EDIT[:3]], list(film.EDIT[:3]))
        journey = deliver.CUT
        self.assertEqual((journey.frames, journey.departs), (4279, 2208))
        self.assertEqual(score.film_time(40.5)*film.FPS, journey.departs)
        self.assertEqual((score.N, round(score.LANDS*film.FPS)), (journey.frames*2000, journey.departs+journey.ride))
        self.assertEqual((score.WAIT, score.LIFT*film.FPS), (film.HELD, journey.ascent))
        # While the lens waits, the sound follows the picture.
        waits = (0, .5, 2, 10, 35, 60, 71)
        told = sp.check_output(["build/director", journey.shot, "session"], text=True,
                               input="".join(json.dumps({"op": "sample", "time": w-71})+"\n" for w in waits))
        for waited, line in zip(waits, told.splitlines()):
            self.assertAlmostEqual(json.loads(line)["sourceFrame"]/film.FPS+15, float(score.story(21+waited)), delta=.01, msg=waited)
        # On the ride too, second for second, until the sign is hauled up by the time that passes.
        rides = [2.5*k for k in range(26)]
        told = sp.check_output(["build/director", journey.shot, "session"], text=True,
                               input="".join(json.dumps({"op": "sample", "time": t})+"\n" for t in rides))
        for t, line in zip(rides, told.splitlines()):
            self.assertAlmostEqual(json.loads(line)["sourceFrame"]/film.FPS+15, score.aboard(t), delta=.03, msg=t)
        begin = 0
        for (start, length), shot in zip(score.EDIT, ("City below", "Undertow", "The call", "The second sea")):
            self.assertEqual((score.film_time(start), float(score.on_clock(begin+1))), (begin, start+1))
            state = states[int(begin*film.FPS)]
            self.assertEqual((state["shot"], state["local"]), (shot, 0))
            begin += length
        with self.assertRaises(ValueError):
            score.film_time(18)

    def test_plate_moves(self):
        first, second = render_raw([420, 428], 2).astype(float)
        self.assertGreater(np.abs(first-second).mean(), 2)

    def test_parts_cover_the_film_evenly(self):
        self.assertEqual((deliver.plan("proofs"), deliver.plan("reel")), (["stills"], ["reel"]))
        for quality in ("draft", "fast", "master", "uhd", "all", "pixel24", "pixel60"):
            cost = deliver.work(quality)
            self.assertEqual(len(cost), deliver.FRAMES)
            parts = deliver.plan(quality)
            self.assertNotIn("stills", parts)
            spans = [tuple(map(int, p.split("-"))) for p in parts]
            self.assertLessEqual(len(spans), 250)
            self.assertEqual([a for a, _ in spans]+[deliver.FRAMES], [0]+[b for _, b in spans])
            work = [sum(cost[a:b]) for a, b in spans]
            if len(spans) <= deliver.MACHINES:
                self.assertLess(max(work), 1.1*min(work))
            else:                                            # many small ones in a queue: only the largest counts
                self.assertLess(max(work), 1.25*sum(work)/len(work))

    def test_a_machine_that_draws_needs_no_numpy(self):
        """In render.yml only the bake and the package have it."""
        with tempfile.TemporaryDirectory() as tmp:
            for name in ("numpy", "scipy"):
                (Path(tmp)/f"{name}.py").write_text("raise ImportError")
            done = sp.run(["python3", "deliver.py", "fast", "--part", "5-5"], env={**os.environ, "PYTHONPATH": tmp}, capture_output=True, text=True)
        self.assertEqual(done.stderr.strip(), "Choose a part inside the film, such as 0-91")

    def test_directors_take_turns(self):
        """Several of them draw a part together, and it is what one of them draws alone."""
        command, size = deliver.CUT.raw(300, 306, 160), 160*68*3
        together = list(deliver.drawn(command, size))
        alone = sp.check_output([str(v) for v in command])
        self.assertEqual(len(together), 6)
        self.assertEqual(b"".join(together), alone)
        with self.assertRaises(RuntimeError):
            list(deliver.drawn(["sh", "-c", "head -c 100 /dev/zero; exit 1"], size))

    def test_the_plan_goes_by_the_clock(self):
        """A dear stretch is cut into more parts, and every part has three times as long as it should need."""
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(deliver, "TIMES", Path(tmp)/"times.json"):
            even = deliver.plan("fast")
            seconds = [30 if 250 <= i < 600 else 3 for i in range(0, deliver.FRAMES, deliver.EVERY)]
            deliver.TIMES.write_text(json.dumps({"width": 640, "seconds": seconds}))
            for quality in ("fast", "master", "uhd", "pixel60"):
                spans, cost = [tuple(map(int, p.split("-"))) for p in deliver.plan(quality)], deliver.work(quality)
                longest = max(sum(cost[a:b]) for a, b in spans)/60
                self.assertGreater(sum(250 <= a < 600 for a, _ in spans), 4 if quality == "fast" else 30)
                if sum(cost) < 250*1200:                     # twenty minutes, and what one picture more or less makes
                    self.assertLess(longest, 20+2*max(cost)/60)
                self.assertGreaterEqual(deliver.limit(quality), min(300, 3*longest))
            self.assertLess(len(even), len(deliver.plan("fast")))

    def test_a_frame_alone_is_the_frame_of_the_film(self):
        run = render_raw(range(1184, 1188), 2)
        for k in (0, 2, 3):
            self.assertTrue((render_raw([1184+k], 2)[0] == run[k]).all())

    def test_rgb_manifests(self):
        self.assertEqual(list(review.intervals([0, 1, 2, 10, 12, 13])), ["0–2", "10", "12–13"])
        ref = Path("review/reference.frames")
        if ref.exists():
            hashes = film.frame_hashes(ref)
            self.assertEqual(list(hashes), list(range(film.FRAMES)))
            self.assertFalse(hashes[0] == hashes[film.FRAMES-1])
            self.assertGreater(len(set(hashes.values())), film.FRAMES-15)


class Solvers(unittest.TestCase):
    def test_bullet_buoy_and_clapper(self):
        states = np.fromfile(film.CACHE/"buoy.bin", "<f4").reshape(252, 4)
        self.assertTrue(np.isfinite(states).all())
        self.assertGreater(np.ptp(states[:, 2]), .08)
        self.assertLess(abs(states[:, 2]).max(), .55)
        self.assertGreater(np.ptp(states[:, 3]-states[:, 2]), .18)

    def test_ocean_and_particles(self):
        waves = [np.fromfile(film.CACHE / f"sea{n:04d}.bin", "<f4").reshape(256,256,3) for n in (773,774)]
        self.assertTrue(np.isfinite(waves).all())
        self.assertGreater(waves[0][:,:,2].std(), .04)
        self.assertGreater(np.mean(np.abs(waves[1]-waves[0])), .0001)
        drops = np.fromfile(film.CACHE/"rain048.bin", "<f4").reshape(-1, 7)
        self.assertLess(drops[:,5].mean(), -4)

    def test_score_and_bell(self):
        with wave.open(str(film.BUILD/"score.wav"), "rb") as wav:
            self.assertEqual(wav.getnchannels(), 2)
            self.assertEqual(wav.getframerate(), 48000)
            self.assertEqual(wav.getnframes(), score.N)
            data = np.frombuffer(wav.readframes(wav.getnframes()), "<i2").reshape(-1,2)/32768
        self.assertLess(np.max(np.abs(data)), .96)
        self.assertGreater(np.std(data[:,0]-data[:,1]), .009)
        self.assertAlmostEqual(score.loudness(data.T), score.LOUDNESS, delta=.5)
        self.assertTrue(np.max(np.abs(data[-100:])) < .005)
        events = json.loads((film.BUILD/"score.json").read_text())
        cue, = [e for e in events if e["source"] == "Welcome to Rapture"]
        self.assertAlmostEqual(cue["start"] + 33.877625, 92, delta=1 / score.SR)
        self.assertAlmostEqual(cue["end"] - cue["start"], 110)
        self.assertTrue(any(e["source"] == "Buoy bell" for e in events))
        self.assertTrue(any(e["source"] == "Bathysphere pressure motor" for e in events))
        for voice in ("Mother sings the signal", "Calf", "Tagline", "Mother outside"):
            self.assertTrue(any(e["source"] == voice for e in events), voice)
        self.assertGreaterEqual(sum(e["source"] == "Pressure lock and cradle" for e in events), 4)

    def test_surround(self):
        rate, six = wavfile.read(film.BUILD/"surround.wav")
        six = six.T/2**31
        two = wavfile.read(film.BUILD/"score.wav")[1].T/2**15
        self.assertEqual((rate, six.shape), (48000, (6, score.N)))
        self.assertLess(np.abs(six).max(), .96)
        self.assertAlmostEqual(score.loudness(score.around(six)), score.LOUDNESS, delta=.5)
        self.assertLess(np.abs(six[:, -100:]).max(), .005)
        # Folded down to two speakers it is the stereo mix again, second for second.
        down = score.folded(six)
        self.assertLess(np.abs(down).max(), 1)
        self.assertAlmostEqual(score.loudness(down), score.loudness(two), delta=1.2)
        level = lambda x: 20*np.log10(x[:, :48000*int(score.DURATION)].reshape(-1, int(score.DURATION), 48000).std((0, 2))+1e-6)
        self.assertLess(np.abs(level(down)-level(two)).max(), 2.5)
        # The subwoofer has nothing but the deepest, and it is not left silent.
        power = np.abs(np.fft.rfft(six[3]))**2
        self.assertGreater(power[:round(120*score.DURATION)].sum(), .98*power.sum())
        self.assertGreater(np.abs(six[3]).max(), .05)
        # The sea is behind the listener all the way.
        behind = lambda a, b: np.std(six[4:, a*48000:b*48000])/np.std(six[:2, a*48000:b*48000])
        self.assertGreater(behind(26, 32), .65)
        self.assertGreater(behind(166, 176), .4)

    def test_the_sound_as_it_goes_out(self):
        # As long as the picture, and at its level.
        journey = deliver.CUT
        with tempfile.TemporaryDirectory() as temp, mock.patch.object(journey, "audio", Path(temp)):
            journey.conform(speakers_only=True)
            rate, two = wavfile.read(Path(temp)/"score.wav")
            two = two.T/2**31
        self.assertEqual((rate, two.shape), (48000, (2, journey.frames*2000)))
        self.assertLess(score.loudness(two), score.LOUDNESS+.3)
        self.assertLess(np.abs(two).max(), .85)
        jump = np.abs(np.diff(two)).max(0)
        for n in (journey.opening, journey.departs, journey.departs+journey.ride):
            k = n*2000
            self.assertLess(jump[k-100:k+2600].max(), 1.5*jump[k-24000:k+24000].max()+1e-3, n)

    def test_a_film_for_the_home_cinema(self):
        # The same pictures, and 5.1 in both codecs, heard back and held against the source.
        with tempfile.TemporaryDirectory() as temp:
            out = Path(temp)/"clip.mp4"
            film.render(0, 4, 480, 480, out)
            with mock.patch.object(deliver, "AUDIO", Path(temp)):
                rate, six = wavfile.read("build/surround.wav")
                wavfile.write(Path(temp)/"surround.wav", rate, six[107*rate:111*rate])
                self.assertEqual(deliver.theatre(out).name, "clip.mkv")
                dolby, dts = deliver.validate_theatre(out)
        self.assertGreater(dolby, 25)
        self.assertGreater(dts, 45)

    def test_the_viewer_chooses_the_sound(self):
        # One file, stereo on and 5.1 beside it, which is also what Google asks of a film for Pixel Buds.
        with tempfile.TemporaryDirectory() as temp:
            out = Path(temp)/"clip.mp4"
            film.render(0, 24, 160, 160, out)                  # a whole second: the encoder needs a moment to settle
            before = deliver.sound(out)
            with mock.patch.object(deliver, "AUDIO", Path(temp)):
                rate, six = wavfile.read("build/surround.wav")
                wavfile.write(Path(temp)/"surround.wav", rate, six[107*rate:108*rate])
                deliver.choice(out)
                self.assertGreater(deliver.validate_choice(out), 24)
                np.testing.assert_array_equal(deliver.sound(out), before)
                self.assertFalse(list(Path(temp).glob("*-both*")))
                # The other way round, a player without a menu would have the wrong one.
                film.run("ffmpeg", "-v", "error", "-y", "-i", out, "-map", "0:v", "-map", "0:a:1", "-map", "0:a:0", "-c", "copy", Path(temp)/"turned.mp4")
                with self.assertRaises(RuntimeError):
                    deliver.validate_choice(Path(temp)/"turned.mp4")

    def test_h264_aac_clip(self):
        with tempfile.TemporaryDirectory() as temp:
            out = Path(temp)/"clip.mp4"
            film.render(411, 423, 480, 640, out)
            info = json.loads(sp.check_output(["ffprobe", "-v", "error", "-show_streams", "-show_format", "-of", "json", out]))
            self.assertIn(film.DISCLAIMER, info["format"]["tags"]["comment"])
            self.assertIn(film.CREDIT, info["format"]["tags"]["comment"])
            picture, sound = info["streams"]
            self.assertEqual((picture["codec_name"], sound["codec_name"]), ("h264", "aac"))
            self.assertEqual(int(picture["nb_frames"]), 12)
            self.assertAlmostEqual(float(picture["duration"]), .5)
            self.assertAlmostEqual(float(sound["duration"]), .5, places=3)
            self.assertEqual(len(film.frame_hashes(out.with_suffix(".frames"))), 12)
