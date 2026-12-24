"""Light in skin, water and leaves (docs/ROADMAP.md, goal 8), which is drawn only when it is asked for."""
import subprocess as sp
import unittest

import numpy as np

from tests.test_film import render_raw

COMMAND = ["build/renderer", "build/cache", "480"]


def scattered(*frames):
    raw = sp.run([*COMMAND, "--new", "scatter", *map(str, frames)], stdout=sp.PIPE, stderr=sp.DEVNULL, check=True).stdout
    return np.frombuffer(raw, np.uint8).reshape(len(frames), -1, 480, 3)


class Scattering(unittest.TestCase):
    def test_nothing_unknown_is_taken(self):
        self.assertNotEqual(sp.run([*COMMAND, "--new", "nonsense", "100"], stdout=sp.DEVNULL, stderr=sp.DEVNULL).returncode, 0)

    def test_what_it_does_and_what_it_leaves_alone(self):
        frames = [380, 160, 900]
        old, new = (np.asarray(x).astype(float) for x in (render_raw(frames, 3), scattered(*frames)))
        change = new - old
        # The sky over the sea, and the whale's skin as a whole, are as they were.
        self.assertLessEqual(abs(change[0, :110]).max(), 1)
        self.assertLess(abs(change[1].mean()), .6)
        self.assertLess(np.percentile(abs(change[1]), 99), 5)
        # Beaten water at the foot of the tower is turquoise: green and blue gain, red the least.
        red, green, blue = change[0, 136:150, 280:400].reshape(-1, 3).mean(0)
        self.assertGreater(green, 1.5)
        self.assertGreater(blue, 1.5)
        self.assertGreater(green, 1.5 * red)
        # The stand of weed beside Arcadia has light in its leaves, and more gold than blue in it.
        red, green, blue = change[2, 172:204, 345:365].reshape(-1, 3).mean(0)
        self.assertGreater(green, 2)
        self.assertGreater(red, 2 * max(blue, .1))

    def test_the_same_frame_is_always_the_same_picture(self):
        self.assertTrue(np.array_equal(scattered(160), scattered(160)))
