"""Tests run after the solver bake. No network services or GPU required."""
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


def render_raw(ids, jobs, width=480):
    out = sp.check_output([str(film.RENDERER), str(film.CACHE), str(width), *map(str, ids)],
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
    def test_five_shots(self):
        for n, name in zip((0, 108, 252, 360, 1188),
                           ("Undertow", "Iris", "The call", "The second sea", "The bottle")):
            state = film.describe(n)
            self.assertEqual(state["shot"], name)
            self.assertEqual(state["local"], 0)
            self.assertEqual(state["audio_samples"], [n*2000, (n+1)*2000])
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
        self.assertFalse(render_raw([0, film.FRAMES-1], 2).any())
        for n in (-1, film.FRAMES):
            bad = sp.run([film.RENDERER, "--inspect", str(n)], stdout=sp.DEVNULL)
            self.assertNotEqual(bad.returncode, 0)

    def test_out_of_order_and_thread_count(self):
        ids = [62, 163, 243, 291, 401, 740, 850, 924, 1030, 1232, 1360]
        chronological = render_raw(ids, 1)
        np.testing.assert_array_equal(chronological, render_raw(ids[::-1], 3)[::-1])
        for frame in chronological:
            self.assertGreater(np.std(frame), 9)
            self.assertGreater(np.max(frame), 98)
            self.assertLess(np.mean(frame), 204)

    def test_every_shot_at_any_size(self):
        # A small proof has to be the same picture as a large one, glow included.
        ids = [60, 170, 250, 330, 460, 770, 924, 1040, 1174, 1232, 1478]
        self.assertGreater(render_raw(ids, 4, 160).std(), 9)
        small, large = render_raw(ids, 4, 320).astype(float), render_raw(ids, 4, 960).astype(float)
        large = large.reshape(len(ids), 136, 3, 320, 3, 3).mean(axis=(2, 4))
        for n, a, b in zip(ids, small, large):
            self.assertLess(np.abs(a.mean(axis=(0, 1))-b.mean(axis=(0, 1))).max(), 5, n)

    def test_no_pixel_goes_missing(self):
        """Looking straight at the ball of the lamp, one point of it came out as no number at all,
        and the glow made a black square of it (296 at 960 pixels)."""
        raw = sp.run(["build/renderer", "build/cache", "960", "295", "296", "297"], stdout=sp.PIPE, stderr=sp.DEVNULL, check=True).stdout
        ball = np.frombuffer(raw, np.uint8).reshape(3, 408, 960, 3)[:, 130:260, 460:560].astype(float)
        self.assertGreater(ball.mean(axis=(1, 2, 3)).min(), 60)

    def test_exposure_is_continuous(self):
        # Away from cuts, notes and lightning, no shot may flicker. The turn from
        # her eye to the lamp has a test of its own: see test_joins. The lens of the
        # lamp faces us at 306 and 324, and close up that shows. The last
        # shot begins at 1188, and nothing may show there: no cut, no flash.
        for first in (60, 160, 308, 380, 420, 480, 502, 532, 618, 700, 840, 912, 930, 970, 1020, 1122, 1154, 1184, 1186, 1224, 1272, 1468):
            frames = render_raw(range(first, first+4), 4).astype(float)
            self.assertLess(abs(np.diff(frames.mean(axis=(1,2,3)))).max(), 1.5, first)

    def test_split_level(self):
        # Two seas, two colours: the silver grey of a winter sky above the line, green below it.
        frame = render_raw([1159], 4)[0].astype(float)
        # Hephaestus with its lava and the statue's fan light the water round them on
        # purpose, so it is read low down between the two. The sign is brass, so
        # the sky is read beyond the tower.
        sky, city = frame[10:60, :130], frame[186:204, 200:232]
        red, green, blue = sky.mean(axis=(0, 1))
        self.assertTrue(red < green*1.02 and green < blue*1.02 and blue < 1.25*red, (red, green, blue))
        self.assertGreater(city[..., 1].mean(), 1.2*city[..., 2].mean())
        self.assertGreater(city[..., 1].mean(), 1.5*city[..., 0].mean())

    def test_title_is_revealed_and_held(self):
        # Brass in the sky; nothing else in the box is warm.
        # The lamp crosses the letters at 1152-1158, so the hold is measured after it.
        ids = [1084, 1164, 1184]
        frames = render_raw(ids, 3).astype(float)
        box = frames[:, 33:68, 190:446]
        ink = ((box[..., 0] > 95) & (box[..., 0] > box[..., 2]+15)).mean(axis=(1, 2))
        self.assertLess(ink[0], .01)
        self.assertGreater(ink[1], .15)
        self.assertAlmostEqual(ink[1], ink[2], delta=.03)

    def test_world_in_a_bottle(self):
        # The glass has closed, and everything is standing in it: a grey-blue sky with
        # a warm lamp, over a green city (read clear of its lava), with blue water beside it.
        # The sign has sunk: there is none in the bottle while the lens rests, and none on the desk.
        before, after, held, frame = render_raw([1187, 1188, 1340, 1478], 4).astype(float)
        self.assertLess(np.abs(after-before).mean(), 4)
        self.assertLess(after.max(axis=2).mean(), 1.02*before.max(axis=2).mean())
        night, city, water = frame[84:102, 184:198], frame[157:163, 184:198], frame[158:174, 201:207]
        self.assertGreater(night[..., 2].mean(), 1.15*night[..., 0].mean())
        self.assertGreater(city[..., 1].mean(), 1.1*city[..., 2].mean())
        self.assertGreater(city[..., 1].mean(), 1.35*city[..., 0].mean())
        self.assertGreater(water[..., 2].mean(), 1.08*water[..., 1].mean())
        lamp, sign, desk = frame[142:149, 177:183], held[68:80, 188:262], frame[150:200, 268:378]
        self.assertGreater(lamp[..., 0].mean(), 1.15*lamp[..., 2].mean())
        brass = lambda box: ((box[..., 0] > 80) & (box[..., 0] > box[..., 2]+12)).mean()
        self.assertLess(brass(sign), .02)
        self.assertLess(brass(desk), .03)

    def test_the_way_down(self):
        # The city that shines in her eye is there when the lens sinks
        # to the water: green light in the water under the lens, then the lamps themselves, all the way down.
        ids = [222, 522, 595, 680, 840, 1060]
        eye, first, town_, lock, whale, all_ = render_raw(ids, 4).astype(float)
        green = lambda f, box: f[box][..., 1].mean()-f[box][..., 2].mean()
        under, near = (slice(150, 200), slice(20, 460)), (slice(196, 204), slice(200, 340))
        # The real city is mirrored in her eye: many small lights, green on the whole, where the iris above is amber.
        city, iris = eye[102:124, 190:280], eye[40:75, 200:280]
        self.assertGreater(city[..., 1].mean(), 1.02*city[..., 0].mean())
        self.assertGreater(iris[..., 0].mean(), 1.2*iris[..., 1].mean())
        self.assertGreater(green(eye, (slice(102, 124), slice(190, 280))), 10)
        self.assertGreater(green(first, near), green(first, (slice(166, 172), slice(200, 340)))+3)
        town = (slice(120, 200), slice(200, 470))
        lamps = [(f[town][..., 0] > 110).mean() for f in (town_, lock, all_)]
        for f, lit in zip((town_, lock, all_), lamps):
            self.assertGreater(green(f, town), 5)
            self.assertGreater(lit, .01)
        # It comes up a little more behind her, when the names in it go on.
        self.assertGreater(all_[town].mean(), 1.1*lock[town].mean())
        self.assertGreater(lamps[2], lamps[1])

    def test_she_passes_behind_the_names(self):
        # The letters of FLEET HALL are as bright with her behind them as without her.
        with_, without = render_raw([948, 1150], 2, 960).astype(float)[:, 268:282, 766:852].max(axis=3)
        self.assertGreater(np.sort(without.ravel())[-120:].mean(), 150)
        self.assertGreater(np.sort(with_.ravel())[-120:].mean(), .9*np.sort(without.ravel())[-120:].mean())

    def test_cues_of_the_way_down(self):
        # What is heard starts when it is seen.
        events = json.loads((film.BUILD/"score.json").read_text())
        first = lambda name: min(e["start"] for e in events if e["source"] == name and e["start"] > 23)
        for name, at, by in (("Hydraulics", 39.2, .1), ("Low strings count", 40.5, .1), ("Depth plate", 42.75, .05), ("Crabs", 45.4, .2), ("Arm on the window", 45.75, .1),
                             ("Neon", 47.9, .1), ("Violins", 52.5, .1), ("Arches", 55.5, .05), ("Station", 57.6, .1)):
            self.assertAlmostEqual(first(name), score.film_time(at), delta=by, msg=name)
        self.assertEqual(sum(e["source"] == "Depth plate" for e in events), 2)
        self.assertFalse([e for e in events if "rail" in e["source"].lower()])           # it runs free
        with wave.open(str(film.BUILD/"score.wav"), "rb") as wav:
            data = np.frombuffer(wav.readframes(wav.getnframes()), "<i2").reshape(-1, 2)/32768
        # Quiet while the violin is alone, but never lost; one great wave as the city
        # lights up; then almost nothing while the lens draws back.
        level = lambda a, b: score.loudness(data[int(a*48000):int(b*48000)].T)
        alone, wave_, back = level(27, 33), level(43, 48), level(51, 56)
        self.assertGreater(alone, -23)
        self.assertGreater(wave_, alone+6)
        self.assertGreater(alone, back+2)
        self.assertGreater(back, -30)

    def test_one_storm(self):
        # The picture and the sound keep the same list of strikes, and light comes first.
        seen = re.findall(r"\{([\d.]+)f?,([\d.]+)f?\}", Path("src/storm.h").read_text().split("STORM[]=")[1])
        self.assertEqual([(float(a), float(b)) for a, b in seen], [strike[:2] for strike in score.STRIKES])
        for light, _, thunder in score.STRIKES:
            self.assertLess(score.film_time(light), score.film_time(thunder))

    def test_pixel_shape_expands_the_vertical_field(self):
        # The Pixel canvas is taller than the 1920:816 cinema frame; it adds
        # vertical field instead of cropping or stretching the existing image.
        width = 160
        height = round(width * 1080 / 2424)
        for frame in (60, 1287):
            raw = sp.check_output([str(film.RENDERER), str(film.CACHE), str(width),
                                   "--shape", "pixel", str(frame)], stderr=sp.DEVNULL)
            self.assertEqual(len(raw), width * height * 3)
            image = np.frombuffer(raw, np.uint8).reshape(height, width, 3)
            self.assertGreater(image.std(), 5)
            if frame == 60:
                self.assertGreater(image[0].max(), 0)
                self.assertGreater(image[-1].max(), 0)

    def test_pixel_internal_widths_are_simd_aligned(self):
        for quality in ("pixel24", "pixel60"):
            self.assertEqual(deliver.PRESETS[quality][1] % 8, 0)
        self.assertEqual(deliver.PRESETS["pixel60"][1], 3640)

    def test_renderer_options(self):
        # An option that is misspelt or has no value draws nothing.
        for wrong in (("--shape", "square"), ("--rate", "25"), ("--grade", "cinema"), ("--shutter", "0"), ("--rate", "24junk"), ("--shutter", "1x"), ("--rate",)):
            done = sp.run([str(film.RENDERER), str(film.CACHE), "160", *wrong, "0"], capture_output=True)
            self.assertEqual((done.returncode, done.stdout), (2, b""), wrong)

    def test_the_last_flashes_are_silent(self):
        # The lamp in the bottle still flashes three times, and nothing is struck for it.
        for cue, _ in score.KEPT:
            onset = score.film_time(cue)
            state = film.describe(round(onset*film.FPS))
            self.assertGreater(state["call"], .6)
            self.assertFalse([e["source"] for e in state["active_events"] if e["start"] == onset])

    def test_timeline(self):
        states = [json.loads(row) for row in sp.check_output(
            [film.RENDERER, "--timeline"], text=True).splitlines()]
        self.assertEqual([s["frame"] for s in states], list(range(film.FRAMES)))
        self.assertEqual(sum(s["local"] == 0 for s in states), 5)
        # The film takes the same pieces of the clock in picture and in sound: 63 seconds.
        self.assertEqual((film.FRAMES, score.DURATION, len({s["shot"] for s in states})), (1512, 63, 5))
        self.assertEqual([tuple(x*film.FPS for x in piece) for piece in score.EDIT], list(film.EDIT))
        begin = 0
        for (start, length), shot in zip(score.EDIT, ("Undertow", "Iris", "The call", "The second sea")):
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
        cost = deliver.costs()
        self.assertEqual(len(cost), deliver.FRAMES)
        self.assertEqual(deliver.plan("proofs"), ["stills"])
        for quality in ("fast", "master", "uhd", "all", "pixel24", "pixel60"):
            parts = deliver.plan(quality)
            self.assertNotIn("stills", parts)
            spans = [tuple(map(int, p.split("-"))) for p in parts]
            self.assertLessEqual(len(spans), deliver.most(quality))
            self.assertEqual([a for a, _ in spans]+[deliver.FRAMES], [0]+[b for _, b in spans])
            work = [sum(cost[a:b]) for a, b in spans]
            if len(spans) <= deliver.MACHINES:
                self.assertLess(max(work), 1.1*min(work))
            else:                                            # many small ones in a queue: only the largest counts
                self.assertLess(max(work), 1.25*sum(work)/len(work))

    def test_large_pictures_wait_in_one_queue(self):
        """Eighteen machines take the next part as they get free. One of them is seven times slower than
        the rest, and what it does not finish in time is drawn again. Core-hours are those of the last full render."""
        cost = deliver.costs()
        if deliver.CUT:
            # Two hours are for the 63-second edit. The long cuts have over ten times the work. There every
            # part has to fit the limit by the measured times, with a fifth to spare and three minutes to set up.
            for quality, rate in (("pixel24", 1), ("pixel60", 2.5)):
                scale = rate*(deliver.PRESETS[quality][1]/960)**2/4/60
                longest = max(sum(cost[slice(*map(int, p.split("-")))])*scale for p in deliver.plan(quality))
                self.assertLess(3+1.2*longest, deliver.limit(quality), quality)
            return
        for quality, hours in (("pixel24", 12.2), ("pixel60", 8.)):
            work = [sum(cost[slice(*map(int, p.split("-")))])/sum(cost)*hours*60 for p in deliver.plan(quality)]
            free, again = [0.]*deliver.MACHINES, []
            for k, w in enumerate(work):
                m = free.index(min(free))
                took = 3+w*(7 if m == 5 else 1)
                if took > deliver.limit(quality):
                    again.append(w)
                free[m] += min(took, deliver.limit(quality))
            end = max(free)+max([3+1.5*w for w in again], default=0)
            self.assertLess(end+30, 120, quality)            # with the bake before it and the packing after

    def test_a_frame_alone_is_the_frame_of_the_film(self):
        run = render_raw(range(1186, 1190), 2)
        for k in (0, 2, 3):
            self.assertTrue((render_raw([1186+k], 2)[0] == run[k]).all())

    def test_rgb_manifests(self):
        self.assertEqual(list(review.intervals([0, 1, 2, 10, 12, 13])), ["0–2", "10", "12–13"])
        ref = Path("review/reference.frames")
        if ref.exists():
            hashes = film.frame_hashes(ref)
            self.assertEqual(list(hashes), list(range(film.FRAMES)))
            self.assertEqual(hashes[0], hashes[film.FRAMES-1])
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
            self.assertEqual(wav.getnframes(), film.FRAMES*2000)
            data = np.frombuffer(wav.readframes(wav.getnframes()), "<i2").reshape(-1,2)/32768
        self.assertLess(np.max(np.abs(data)), .96)
        self.assertGreater(np.std(data[:,0]-data[:,1]), .009)
        self.assertAlmostEqual(score.loudness(data.T), score.LOUDNESS, delta=.5)
        self.assertTrue(np.max(np.abs(data[-100:])) < .005)
        events = json.loads((film.BUILD/"score.json").read_text())
        self.assertTrue(any(e["source"] == "Buoy bell" for e in events))
        self.assertTrue(any(e["source"] == "Bathysphere pressure motor" for e in events))
        for voice in ("Mother sings the signal", "Calf", "Title bell", "Mother outside"):
            self.assertTrue(any(e["source"] == voice for e in events), voice)
        self.assertGreaterEqual(sum(e["source"] == "Pressure lock and cradle" for e in events), 4)

    def test_surround(self):
        rate, six = wavfile.read(film.BUILD/"surround.wav")
        six = six.T/2**31
        two = wavfile.read(film.BUILD/"score.wav")[1].T/2**15
        self.assertEqual((rate, six.shape), (48000, (6, film.FRAMES*2000)))
        self.assertLess(np.abs(six).max(), .96)
        self.assertAlmostEqual(score.loudness(score.around(six)), score.LOUDNESS, delta=.5)
        self.assertLess(np.abs(six[:, -100:]).max(), .005)
        # Folded down to two speakers it is the stereo mix again, second for second.
        down = score.folded(six)
        self.assertLess(np.abs(down).max(), 1)
        self.assertAlmostEqual(score.loudness(down), score.loudness(two), delta=1.2)
        level = lambda x: 20*np.log10(x.reshape(-1, film.FRAMES//24, 48000).std((0, 2))+1e-6)
        self.assertLess(np.abs(level(down)-level(two)).max(), 2.5)
        # The subwoofer has nothing but the deepest, and it is not left silent.
        power = np.abs(np.fft.rfft(six[3]))**2
        self.assertGreater(power[:120*film.FRAMES//24].sum(), .98*power.sum())
        self.assertGreater(np.abs(six[3]).max(), .05)
        # The sea is behind the listener until the glass closes, and hardly after it.
        behind = lambda a, b: np.std(six[4:, a*48000:b*48000])/np.std(six[:2, a*48000:b*48000])
        self.assertGreater(behind(26, 32), .65)
        self.assertLess(behind(54, 59), .75*behind(26, 32))

    def test_a_film_for_the_home_cinema(self):
        # The same pictures, and 5.1 in both codecs, heard back and held against the source.
        with tempfile.TemporaryDirectory() as temp:
            out = Path(temp)/"clip.mp4"
            film.render(0, 4, 480, 480, out)
            with mock.patch.object(deliver, "AUDIO", Path(temp)):
                rate, six = wavfile.read("build/surround.wav")
                wavfile.write(Path(temp)/"surround.wav", rate, six[40*rate:44*rate])
                self.assertEqual(deliver.theatre(out).name, "clip.mkv")
                dolby, dts = deliver.validate_theatre(out)
        self.assertGreater(dolby, 25)
        self.assertGreater(dts, 45)

    def test_the_viewer_chooses_the_sound(self):
        # One file, stereo on and 5.1 beside it, which is also what Google asks of a film for Pixel Buds.
        with tempfile.TemporaryDirectory() as temp:
            out = Path(temp)/"clip.mp4"
            film.render(0, 4, 480, 480, out)
            before = deliver.sound(out)
            with mock.patch.object(deliver, "AUDIO", Path(temp)):
                rate, six = wavfile.read("build/surround.wav")
                wavfile.write(Path(temp)/"surround.wav", rate, six[40*rate:40*rate+4*rate//film.FPS])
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
