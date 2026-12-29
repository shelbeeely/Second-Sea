"""The crash replaces the whale belly. Check the fire and the city behind Jack."""
import os
import unittest
from unittest.mock import patch
from pathlib import Path

import numpy as np

from tests.test_film import render_raw


class Glow(unittest.TestCase):
    def test_fuel_and_reflections(self):
        surface, later = render_raw([60, 103], 2).astype(float)
        for frame in (surface, later):
            red, green, blue = frame.transpose(2, 0, 1)
            # The horizon is 50 rows lower since the shot follows the owner's painting.
            # The line of fire and the broken reflections below it.
            self.assertGreater((red[110:150] > 215).mean(), .05)
            self.assertGreater((red[168:200] - blue[168:200] > 60).mean(), .035)
            self.assertGreater(green[110:150].mean(), green[:25].mean() + 25)
        self.assertGreater(np.abs(surface - later).mean(), 10)

    def test_slick_can_be_rendered_in_parts(self):
        ids = [0, 31, 60, 61, 62, 63, 107]
        frames = render_raw(ids, 1, 320)
        np.testing.assert_array_equal(frames, render_raw(ids[::-1], 4, 320)[::-1])
        # Smoke moves above the fuel while local flicker stays local.
        smoke = frames[1:, :36].astype(float)
        self.assertGreater(np.abs(smoke[0] - smoke[-1]).mean(), 3)
        self.assertLess(np.abs(np.diff(frames[2:6].mean(axis=(1, 2, 3)))).max(), 1.5)

    @unittest.skipUnless(Path("local-assets/swimmer.bin").is_file(), "run assets/unpack.py")
    def test_split_level_recovery(self):
        with patch.dict(os.environ, SECOND_SEA_SWIMMER="local-assets/swimmer.bin"):
            wide = render_raw([155], 1)[0].astype(float)
        with patch.dict(os.environ, SECOND_SEA_SWIMMER=""):
            empty = render_raw([155], 1)[0].astype(float)
        # Beacon above the wave, lit facades below it, swimmer isolated on the right.
        self.assertGreater(wide[12:31, 137:165, 0].max(), 200)
        self.assertGreater(wide[110:200, 100:410, 1].std(), 15)
        delta = np.abs(wide-empty).max(axis=2)
        self.assertGreater((delta[115:177, 265:355] > 12).sum(), 500)
        self.assertEqual(delta[:80].max(), 0)

    def test_jack_over_the_city(self):
        early, broadside = render_raw([116, 155], 2, pov="follow").astype(float)
        # He is dark before the fire of Hephaestus on one side and the green water of the streets on the other.
        # The city must still resolve as pools of light beyond the right shoulder.
        chest = broadside[80:100, 241:274, 1]
        fire, water = broadside[120:160, 180:210], broadside[100:140, 330:420]
        for light, main, other in ((fire, 0, 1), (water, 1, 0)):
            self.assertGreater(light[..., main].mean(), light[..., other].mean() + 20)
            self.assertGreater(light[..., 1].mean(), chest.mean() + 15)
        self.assertGreater(broadside[:, 370:450, 1].std(), 12)
        self.assertGreater(np.abs(early - broadside).mean(), 10)


if __name__ == "__main__":
    unittest.main()
