"""The crash replaces the whale belly. Check the fire and the city behind Jack."""
import unittest
from pathlib import Path
import subprocess
import tempfile

import numpy as np

from tests.test_film import render_raw
from film import RENDERER


class Glow(unittest.TestCase):
    def test_fuel_and_reflections(self):
        # The limits are for the lens that is with him. The outside film looks from farther back, 78 m from the tower
        # and not 73 (`Storm::BACK`), and there the same fire is as much smaller.
        for pov, fire in (("follow", .05), ("wide", .05 * (730 / 782) ** 2)):
            surface, later = render_raw([204, 247], 2, pov=pov).astype(float)
            for frame in (surface, later):
                red, green, blue = frame.transpose(2, 0, 1)
                # The horizon is 50 rows lower since the shot follows the owner's painting.
                # The line of fire and the broken reflections below it.
                self.assertGreater((red[110:150] > 215).mean(), fire)
                self.assertGreater((red[168:200] - blue[168:200] > 60).mean(), .035)
                self.assertGreater(green[110:150].mean(), green[:25].mean() + 25)
            self.assertGreater(np.abs(surface - later).mean(), 10)

    def test_slick_can_be_rendered_in_parts(self):
        ids = [144, 175, 204, 205, 206, 207, 251]
        frames = render_raw(ids, 1, 320)
        np.testing.assert_array_equal(frames, render_raw(ids[::-1], 4, 320)[::-1])
        # Smoke moves above the fuel while local flicker stays local.
        smoke = frames[1:, :36].astype(float)
        self.assertGreater(np.abs(smoke[0] - smoke[-1]).mean(), 3)
        self.assertLess(np.abs(np.diff(frames[2:6].mean(axis=(1, 2, 3)))).max(), 1.5)

    def test_required_jack_asset(self):
        # A clean worker without the required packet must not emit a frame.
        with tempfile.TemporaryDirectory() as empty:
            result = subprocess.run([str(Path(RENDERER).resolve()), "unused-cache", "160", "47"],
                                    cwd=empty, capture_output=True)
        self.assertEqual(result.returncode, 3)
        self.assertEqual(result.stdout, b"")
        self.assertIn(b"Missing or invalid Jack rig", result.stderr)

    def test_split_level_recovery(self):
        wide = render_raw([47], 1)[0].astype(float)
        # Beacon above the wave, lit facades below it, swimmer isolated on the right.
        self.assertGreater(wide[12:31, 137:165, 0].max(), 200)
        self.assertGreater(wide[110:200, 100:410, 1].std(), 15)
        # Body visibility and identical geometry between view masks are tested
        # by check-jack; this render always uses the required asset.

    def test_the_cabin_the_fire_and_the_city(self):
        """The beginning after the trailer: he is dark before the burning water, in the cabin and out of it, then over the city.
        From frame 63 on the engine comes by between him and the fire."""
        cabin, fire, city = render_raw([30, 60, 130], 2, pov="follow").astype(float)
        burning = lambda f: (f[..., 0] > 150) & (f[..., 0] > 1.25 * f[..., 1]) & (f[..., 1] > 1.2 * f[..., 2])
        self.assertGreater(burning(cabin).mean(), .06)
        self.assertGreater(burning(fire).mean(), .10)
        self.assertLess(burning(city).mean(), .02)
        # In the cabin it burns in the open end and is dark round it, with the seats to either side of him.
        self.assertLess(cabin[:, :40].mean(), 25)
        back, sky = cabin[140:155, 215:260].mean(), cabin[70:120, 150:330].mean()
        self.assertGreater(sky, 3 * back)
        self.assertGreater(cabin[165:200, 60:180, 1].std(), 5)
        # Over the city, away from Hephaestus, the light is green and comes in points.
        streets = city[70:190, 250:400]
        self.assertGreater(streets[..., 1].mean(), 1.15 * streets[..., 0].mean())
        self.assertGreater(streets[..., 1].std(), 12)

if __name__ == "__main__":
    unittest.main()
