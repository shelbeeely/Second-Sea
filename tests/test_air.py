"""Rain that catches the light, in the finished picture. tests/air.cpp has the rest."""
import subprocess as sp
import unittest

import numpy as np
from scipy.ndimage import uniform_filter

import film


def streaks(frame, rows, columns):
    # Rain is what is left of a dark patch of sky when everything wide is taken away.
    raw = sp.check_output([str(film.RENDERER), str(film.CACHE), "960", str(frame)], stderr=sp.DEVNULL)
    tone = np.frombuffer(raw, np.uint8).reshape(408, 960, 3).astype(float) @ [.22, .69, .09]
    fine = np.abs(tone-uniform_filter(tone, 7))
    return [fine[slice(*r), slice(*columns)].mean() for r in rows]


class Air(unittest.TestCase):
    def test_lightning_lights_the_rain(self):
        # Before the drops caught the light, this corner of frame 88 measured 1.60.
        self.assertGreater(streaks(88, [(0, 110)], (720, 960))[0], 1.6*1.6)

    def test_rain_shines_in_the_beam(self):
        # The beam used to measure 1.96. The sky under it has not changed.
        beam, below = streaks(120, [(85, 125), (150, 190)], (680, 900))
        self.assertGreater(beam, 1.5*1.96)
        self.assertLess(below, 1.8)
