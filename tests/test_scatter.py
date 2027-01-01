"""Light in skin, water and leaves (docs/ROADMAP.md, goal 8), against the same frames without it."""
import subprocess as sp
import unittest

import numpy as np

COMMAND = ["build/renderer", "build/cache", "480"]


def drawn(way, *frames, pov="wide"):
    raw = sp.run([*COMMAND, "--crash-pov", pov, way, "scatter", *map(str, frames)], stdout=sp.PIPE, stderr=sp.DEVNULL, check=True).stdout
    return np.frombuffer(raw, np.uint8).reshape(len(frames), -1, 480, 3)


class Scattering(unittest.TestCase):
    def test_nothing_unknown_is_taken(self):
        self.assertNotEqual(sp.run([*COMMAND, "--plain", "nonsense", "100"], stdout=sp.DEVNULL, stderr=sp.DEVNULL).returncode, 0)

    def test_what_it_does_and_what_it_leaves_alone(self):
        frames = [420, 900]
        old, new = (np.asarray(x).astype(float) for x in (drawn("--plain", *frames), drawn("--new", *frames)))
        change = new - old
        # The sky over the sea, and the whale's skin as a whole, are as they were.
        self.assertLessEqual(abs(change[0, :95]).max(), 1)
        whale = change[1, 126:146, 85:168]
        self.assertLess(abs(whale.mean()), .6)
        self.assertLess(np.percentile(abs(whale), 99), 5)
        # Beaten water beside the steps is turquoise: green and blue gain, red the least.
        red, green, blue = change[0, 150:168, 300:390].reshape(-1, 3).mean(0)
        self.assertGreater(green, 1.5)
        self.assertGreater(blue, 1.5)
        self.assertGreater(green, 1.5 * red)
        # The stand of weed beside Arcadia has light in its leaves, and more gold than blue in it.
        red, green, blue = change[1, 172:204, 345:365].reshape(-1, 3).mean(0)
        self.assertGreater(green, 2)
        self.assertGreater(red, 2 * max(blue, .1))

    def test_fire_and_lightning_shine_through(self):
        # At the wreck: his hand between us and the fire. It hangs on his own arm since 2026-12-29, higher and more to the left.
        old, new = drawn("--plain", 219, pov="jack")[0].astype(float), drawn("--new", 219, pov="jack")[0].astype(float)
        change = (new - old)[60:125, 70:180].reshape(-1, 3)
        self.assertGreater(np.percentile(change[:, 0], 98), 6)
        self.assertGreater(change[:, 0].mean(), 1.5 * change[:, 2].mean())
        self.assertLess(abs((new - old)[:60, 260:300]).max(), 2)          # not the sky

    def test_the_same_frame_is_always_the_same_picture(self):
        self.assertTrue(np.array_equal(drawn("--new", 52), drawn("--new", 52)))
