"""The crash replaces the whale belly. Check the fire and the city behind Jack."""
import unittest

import numpy as np

from tests.test_film import render_raw


class Glow(unittest.TestCase):
    def test_fuel_and_reflections(self):
        surface, later = render_raw([60, 103], 2).astype(float)
        for frame in (surface, later):
            red, green, blue = frame.transpose(2, 0, 1)
            # The horizon is 50 rows lower since the shot follows the owner's painting.
            # The line of fire and the broken reflections below it.
            self.assertGreater((red[120:160] > 215).mean(), .05)
            self.assertGreater((red[168:200] - blue[168:200] > 60).mean(), .035)
            self.assertGreater(green[120:160].mean(), green[:25].mean() + 25)
        self.assertGreater(np.abs(surface - later).mean(), 10)

    def test_slick_can_be_rendered_in_parts(self):
        ids = [0, 31, 60, 61, 62, 63, 107]
        frames = render_raw(ids, 1, 320)
        np.testing.assert_array_equal(frames, render_raw(ids[::-1], 4, 320)[::-1])
        # Smoke moves above the fuel while local flicker stays local.
        smoke = frames[1:, :36].astype(float)
        self.assertGreater(np.abs(smoke[0] - smoke[-1]).mean(), 3)
        self.assertLess(np.abs(np.diff(frames[2:6].mean(axis=(1, 2, 3)))).max(), 1.5)

    def test_jack_over_the_city(self):
        early, broadside = render_raw([149, 185], 2).astype(float)
        # Green water on both sides of the silhouetted torso. The city
        # must still resolve as pools of light beyond the right shoulder.
        chest = broadside[95:117, 255:289, 1]
        for water in (broadside[45:70, 225:295], broadside[151:180, 218:293]):
            self.assertGreater(water[..., 1].mean(), water[..., 0].mean() + 20)
            self.assertGreater(water[..., 1].mean(), chest.mean() + 15)
        self.assertGreater(broadside[:, 370:450, 1].std(), 12)
        self.assertGreater(np.abs(early - broadside).mean(), 10)


if __name__ == "__main__":
    unittest.main()
