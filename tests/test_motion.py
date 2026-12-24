"""Sounds that move with the picture, water and glass that muffle, and struck iron."""
import json
import math
import unittest

import numpy as np
from scipy.signal import butter, find_peaks, hilbert, sosfiltfilt

import film
import score

SR = score.SR
CLANKS = [score.film_time(at) for at in (39.22, 39.80, 40.42, 41.3)]


def plain(buses, name, start, signal, gain, pan=0, room=.23, sea=0, near=0.):
    """How a sound was given its place before any of them could move, word for word."""
    mix, over, hall, deep, five, beside, sub = buses
    k = int(round(score.film_time(start) * SR))
    begin, end = max(0, -k), min(len(signal), score.N - k)
    if end <= begin:
        return
    clip = signal[begin:end] * gain
    dest = slice(k + begin, k + end)
    behind, middle = score.ROOM.get(name, (.08, .35))
    sides = np.sqrt(.5 - pan * .5), np.sqrt(.5 + pan * .5)
    centre = middle * np.sqrt(2) * min(sides)
    for ch, part in enumerate((*((g - centre / np.sqrt(2)) * (1 - behind / np.sqrt(2)) for g in sides),
                               centre * (1 - behind / np.sqrt(2)), *(g * behind for g in sides))):
        five[ch, dest] += clip * part * (1 - near)
        beside[ch, dest] += clip * part * near
    if name in score.FLOOR:
        sub[dest] += score.low(clip, 90, 4) * score.FLOOR[name]
    for ch, side in enumerate((-1, 1)):
        part = clip * np.sqrt(.5 + side * pan * .5)
        mix[ch, dest] += part * (1 - near)
        over[ch, dest] += part * near
        hall[ch, dest] += part * room
        deep[ch, dest] += part * sea


def buses(desk):
    return desk.mix, desk.over, desk.hall, desk.deep, desk.five, desk.beside, desk.sub


def highs(x, f=2000):
    """How much of the strength of a sound lies above `f`."""
    power = np.abs(np.fft.rfft(x * np.hanning(x.shape[-1]))) ** 2
    return power[..., np.fft.rfftfreq(x.shape[-1], 1 / SR) > f].sum() / power.sum()


class Desk(unittest.TestCase):
    def setUp(self):
        self.noise = np.random.default_rng(1).normal(size=2 * SR)

    def test_what_stands_still_is_as_it_was(self):
        desk, before = score.Desk(), [np.zeros((n, score.N)) for n in (2, 2, 2, 2, 5, 5)] + [np.zeros(score.N)]
        calls = [("Mother", 11, self.noise, .3, -.25, .2, .75, 0.), ("Thunder", 40, self.noise, .05, 0, .55, 0, 0.),
                 ("Swell", -.7, self.noise, 1, 0, .35, .1, .3), ("Neon", 77, self.noise, .2, .7, .3, 0, .85),
                 ("Violins", 40, self.noise[:300], .1, np.float64(-.95), .5, .3, .6), ("Bubbles", 79, self.noise, .1, .5, .1, .5, 0.)]
        for name, start, signal, gain, pan, room, sea, near in calls:
            desk.place(name, start, signal, gain, pan, room, None, sea, near)
            plain(before, name, start, signal, gain, pan, room, sea, near)
        for now, then in zip(buses(desk), before):
            np.testing.assert_array_equal(now, then)
        self.assertEqual([(e["source"], e["start"]) for e in desk.events], [(c[0], score.film_time(c[1])) for c in calls[:-1]])
        self.assertEqual(desk.events[0]["end"], 13)
        self.assertEqual(desk.events[3]["end"], score.DURATION)            # and what is longer than the film ends with it

    def test_far_off_is_weak_and_dull(self):
        def heard(**where):
            desk = score.Desk()
            desk.place("Station", 3, self.noise, .1, **where)
            return desk.mix[:, 3 * SR:5 * SR], desk.hall[:, 3 * SR:5 * SR]
        (here, echo), (there, far_echo), (behind, _) = heard(), heard(far=40), heard(hid=1)
        self.assertLess(highs(there), .5 * highs(here))
        self.assertLess(highs(behind), .1 * highs(here))
        self.assertLess(there.std(), .3 * here.std())
        # The further off, the more of it is the room.
        self.assertGreater(far_echo.std() / there.std(), 1.8 * echo.std() / here.std())
        # And while it goes there, it changes on the way.
        going, _ = heard(far=[(3, 10), (5, 60)])
        self.assertLess(highs(going[:, -SR // 2:]), .3 * highs(going[:, :SR // 2]))

    def test_a_blow_stays_where_it_is(self):
        click = np.zeros(SR // 10)
        click[1000] = 1
        desk = score.Desk()
        desk.place("Station", 3, click, 1, far=60, hid=.5)
        self.assertEqual(np.abs(desk.mix[0]).argmax(), 3 * SR + 1000)

    def test_two_speakers_and_five_agree_on_the_way(self):
        desk = score.Desk()
        desk.place("Mother", 3, self.noise, .1, [(3, -.9), (4, .2), (5, .9)], near=.3, far=[(3, 30), (5, 12)])
        for two, five in ((desk.mix, desk.five), (desk.over, desk.beside)):
            np.testing.assert_allclose(five[:2] + np.sqrt(.5) * (five[2] + five[3:]), two, atol=1e-12)
        self.assertGreater(desk.mix[0, 3 * SR:3 * SR + 9000].std(), 2 * desk.mix[1, 3 * SR:3 * SR + 9000].std())


class Motion(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.alone = score.render(film.CACHE, None, keep=("Mother", "Calf", "Mother sings the signal", "Mother outside", "Bathysphere pressure motor",
                                                         "Pressure lock and cradle", "Station", "Arches"))

    def part(self, name, a, b):
        return self.alone[name][:, round(a * SR):round(b * SR)]

    def side(self, name, at):
        left, right = (self.part(name, at - .1, at + .1) ** 2).sum(1)
        return (right - left) / (right + left)

    def test_she_is_heard_where_she_is_seen(self):
        for name, which, times in (("Mother", 0, (11.5, 12.25, 13, 13.75, 14.4)), ("Mother", 0, (34.5, 35.25, 36, 36.75, 37.5)),
                                   ("Mother", 0, (39.7, 40.2)), ("Calf", 1, (36.6, 37.4, 38.2, 49.2))):
            heard = [self.side(name, at) for at in times]
            for at, side in zip(times, heard):
                whale = film.describe(round(at * film.FPS))["whales"][which]
                throat = whale["nose"][0] - .15 * whale["length"] * math.cos(whale["pitch"])
                self.assertAlmostEqual(side, np.clip((throat - 960) / 960, -.92, .92), delta=.07, msg=f"{name} at {at}")
            self.assertEqual(heard, sorted(heard))
            self.assertGreater(heard[-1] - heard[0], .1)
        # By her last call she is out of the picture, past its right edge.
        self.assertGreater(film.describe(round(47.6 * film.FPS))["whales"][0]["nose"][0], 1920)
        self.assertGreater(self.side("Mother", 47.6), .85)

    def test_the_rock_between(self):
        # Her head is behind the rock from 35.4 to 36.2 s.
        before, behind, after = (highs(self.part("Mother", a, a + .5), 1000) for a in (34.7, 35.6, 36.9))
        self.assertLess(behind, .1 * min(before, after))

    def test_none_in_the_bottle(self):
        # Whales are heard over the city for the last time, and fade. What is left is out at sea, and very faint.
        events = json.loads((film.BUILD / "score.json").read_text())
        self.assertLess(max(e["start"] for e in events if e["source"] in ("Mother", "Calf")), 49)
        first, last = self.part("Mother", 47.5, 48.1), self.part("Mother", 49.6, 50.2)
        self.assertLess(last.std(), .6 * first.std())
        self.assertLess(highs(last, 1000), .3 * highs(first, 1000))
        self.assertLess(self.part("Mother outside", 60.8, 62.2).std(), .5 * first.std())
        self.assertLess(highs(self.part("Mother outside", 60.8, 62.2)), 1e-4)

    def test_the_shift_is_slight(self):
        for way, a, b in ((score.RISES, 11, 14.9), (score.CROSSES, 48.7, 53.1), (score.CROSSES, 54.2, 57.4), (score.CROSSES, 61.9, 65.5),
                          (score.FOLLOWS, 51.3, 53.6), (score.FOLLOWS, 63.75, 65.45)):
            cents = 1200 * np.log2(score.bend(way["far"], a + score.clock(b - a)))
            self.assertLess(np.abs(cents).max(), 30)
            self.assertLess(np.abs(np.diff(cents)).max() * SR, 60)          # a slope, never a step
        came, went = (1200 * np.log2(score.bend(score.CROSSES["far"], t + score.clock(1)).mean()) for t in (49, 55))
        self.assertGreater(came, 8)
        self.assertLess(went, -8)

    def test_her_three_notes_are_in_tune(self):
        # They meet the picture and the light, so nothing bends them. Read over whole turns of her vibrato.
        voice = self.alone["Mother sings the signal"].sum(0)
        for (at, key), wait, turns in zip(score.REPLY, (.1, .15, .15), (2, 4, 4)):
            f, k = score.hz(key), round((score.film_time(at) + wait) * SR)
            line = sosfiltfilt(butter(3, [f * .85, f * 1.15], btype="bandpass", fs=SR, output="sos"), voice[k - SR // 2:k + 2 * SR])
            phase, n = np.unwrap(np.angle(hilbert(line))), round(turns / 4.3 * SR)
            sung = (phase[SR // 2 + n] - phase[SR // 2]) / n * SR / (2 * np.pi)
            self.assertLess(abs(1200 * np.log2(sung / f)), 5, key)

    def test_struck_iron(self):
        def partials(name, at):
            """What stands still in it, in two looks one after the other."""
            looks = []
            for late in (.04, .16):
                x = self.part(name, at + late, at + late + .3).sum(0)
                power = np.abs(np.fft.rfft(x * np.hanning(len(x)), 1 << 17))
                looks.append(find_peaks(power, height=.03 * power.max(), distance=30)[0] * SR / (1 << 17))
            return [f for f in looks[0] if np.abs(looks[1] - f).min() < 1.5]
        for at in CLANKS:
            found = partials("Pressure lock and cradle", at)
            self.assertGreaterEqual(len(found), 4, at)
            ratio = np.array(found[1:]) / found[0]
            self.assertGreaterEqual((np.abs(ratio - np.round(ratio)) > .04).sum(), 3, (at, found))
        # The berth has the hum of its hall round it, so there the iron is looked for by name.
        found = partials("Station", score.film_time(61.35))
        self.assertGreaterEqual(sum(np.abs(np.array(found) - f).min() < 2 for f, _, _ in score.HULL + score.RING), 5)

    def test_iron_is_heavy_and_not_a_bell(self):
        bell = self.part("Arches", 40.55, 41.2)
        for at in CLANKS:
            clank = self.part("Pressure lock and cradle", at, at + .5)
            self.assertLess(highs(clank, 1000), .02)
            self.assertLess(self.part("Pressure lock and cradle", at + .4, at + .5).std(), .5 * self.part("Pressure lock and cradle", at, at + .1).std())
        self.assertGreater(highs(bell, 800), .9)

    def test_the_bathysphere_draws_away(self):
        motor = lambda a: self.part("Bathysphere pressure motor", a, a + .7)
        self.assertLess(self.side("Bathysphere pressure motor", 33.2), -.45)
        self.assertGreater(self.side("Bathysphere pressure motor", 37.7), -.1)
        left, arches, inside = motor(26), motor(41), motor(45)
        self.assertGreater(left.std(), 2.5 * arches.std())
        self.assertGreater(arches.std(), 1.5 * inside.std())
        self.assertLess(highs(arches), .5 * highs(left))
        self.assertLess(highs(inside), .01 * highs(arches))


if __name__ == "__main__":
    unittest.main()
