"""The storm as it is heard. Needs the baked score."""
import json
import unittest

import numpy as np
from scipy.io import wavfile

import film
import score


def band(sound, low, high):
    """Power of a stereo sound between two pitches, in hertz."""
    pitch = np.fft.rfftfreq(sound.shape[1], 1/score.SR)
    return (np.abs(np.fft.rfft(sound))[:, (pitch >= low) & (pitch < high)]**2).sum()/sound.shape[1]**2


class Thunder(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.events = json.loads((film.BUILD/"score.json").read_text())
        cls.two = wavfile.read(film.BUILD/"score.wav")[1].T/2**15
        cls.six = wavfile.read(film.BUILD/"surround.wav")[1].T/2**31
        storm = np.random.default_rng(1752)
        cls.rolls = [(far, level*score.thunder(storm, score.passing(at), length, far))
                     for (_, _, at), (far, length, level, _) in zip(score.STRIKES[1:], score.ROLLS)]

    def cut(self, a, b):
        return self.two[:, int(a*score.SR):int(b*score.SR)]

    def test_every_strike_is_heard_and_nothing_else(self):
        heard = {e["start"] for e in self.events if "thunder" in e["source"].lower()}
        # The strikes of the clock, and the bolts behind the tower: light first, thunder 1.1 s after it.
        due = {score.film_time(score.passing(at)) for _, _, at in score.STRIKES}
        due |= {score.film_time(float(score.on_clock(at-15+1.1))) for at, _ in score.WILD}
        self.assertEqual(heard, due)
        self.assertEqual(len(score.ROLLS), len(score.STRIKES)-1)

    def test_the_lighthouse_is_silent(self):
        gone = {"Signal", "Signal overtone", "Signal echo", "Optic detent", "Optic drive", "Shutter relay", "Music box"}
        self.assertFalse(gone & ({e["source"] for e in self.events} | set(score.ROOM) | set(score.FLOOR)))

    def test_near_is_sharp_and_far_is_dull(self):
        # Above 1 kHz the one overhead has by far the most, the next nearest far more than any of the others.
        sharp = [band(x, 1000, 20000) for _, x in sorted(self.rolls, key=lambda r: r[0])]
        self.assertGreater(sharp[0], 30*sharp[1])
        self.assertGreater(sharp[1], 10*max(sharp[2:]))
        # In the film as well: the strike on the statue tears through the rain, the far one before it does not.
        before, dull, torn = (band(self.cut(a, a+.35), 1000, 20000) for a in (11.45, 11.87, 13.54))
        self.assertLess(dull, 1.6*before)
        self.assertGreater(torn, 5*before)

    def test_weight_without_booming(self):
        # Small speakers play little under 80 Hz. There has to be thunder left on them.
        for far, x in self.rolls:
            self.assertGreater(band(x, 80, 300), .35*band(x, 0, 24000), far)
            self.assertGreater(band(x, 80, 300), band(x, 0, 60), far)

    def test_the_roll_carries_the_cut(self):
        # From the lamp to the open sea, 15 s into the film: it goes on in the same air.
        _, x = self.rolls[2]
        cut = round((10.5-score.STRIKES[3][2])*score.SR)
        before, after = x[:, cut-14400:cut-480], x[:, cut+480:cut+14400]
        self.assertGreater(band(after, 300, 20000), .1*band(before, 300, 20000))
        self.assertGreater(np.std(x[:, cut+score.SR:cut+2*score.SR]), .002)

    def test_no_hole_where_the_horns_were(self):
        for a, b, least in ((11, 11.85, -25), (11.85, 15, -17), (22.5, 23.4, -27), (23.4, 26.5, -22)):
            self.assertGreater(score.loudness(self.cut(a, b)), least, a)

    def test_the_wait_is_never_silent_and_never_loud(self):
        # A minute with hardly a change in the picture: the sea, a few chords, and the thunder going away.
        for a in range(24, 90, 6):
            level = score.loudness(self.cut(a, a+6))
            self.assertGreater(level, -31, a)
            # From 0:58 on it is the recording of Welcome to Rapture that plays, with its own rise and fall.
            self.assertLess(level, -17 if a < 54 else -13, a)

    def test_it_ends_at_the_station(self):
        end = score.loudness(self.cut(score.DURATION-8, score.DURATION-2))
        # Little more than the water. The recording leaves the whole film more room between loud and quiet,
        # so at the same loudness overall this stands 1.5 dB higher than it did under the orchestra.
        self.assertLess(end, -16)
        self.assertGreater(end, -32)
        self.assertLess(np.abs(self.two[:, -200:]).max(), .003)

    def test_peaks_are_safe(self):
        for mix in (self.two, self.six):
            strike = mix[:, int(13.5*score.SR):int(14.5*score.SR)]
            self.assertLess(np.abs(mix).max(), .96)
            self.assertGreater(np.abs(strike).max(), .4)
            # The limiter has hardly anything to hold back: no flat tops.
            self.assertLess(np.mean(np.abs(strike).max(axis=0) > .8), .002)
        self.assertLess(max(np.abs(x).max() for _, x in self.rolls), .5)


if __name__ == "__main__":
    unittest.main()
