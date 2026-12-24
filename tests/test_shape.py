"""The phone's taller frame: its sizes, that its middle is the film's own picture, and that
the strips above and below are as much picture as the rest."""
import subprocess as sp
import unittest

import numpy as np

import film
from tests.test_film import render_raw

FRAMES = [40, 180, 216, 300, 420, 560, 840, 1060, 1174, 1300]          # every shot, the bottle last
WIDTH, MORE = 480, 5                    # at this width the phone's rows lie on the film's, five more at either end


def render(ids, width, *options):
    return sp.run([str(film.RENDERER), str(film.CACHE), str(width), *options, *map(str, ids)],
                  stdout=sp.PIPE, stderr=sp.DEVNULL)


def tall(ids, width):
    out = render(ids, width, "--shape", "pixel")
    out.check_returncode()
    return np.frombuffer(out.stdout, np.uint8).reshape(len(ids), -1, width, 3)


class Shape(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.film = render_raw(FRAMES, 4, WIDTH).astype(float)
        cls.phone = tall(FRAMES, WIDTH).astype(float)

    def test_sizes(self):
        for width, height in ((404, 180), (808, 360), (480, 214)):
            self.assertEqual(tall([0], width).shape, (1, height, width, 3))
        for width, options in ((406, ("--shape", "pixel")), (404, ()), (100, ("--shape", "pixel"))):
            out = render([0], width, *options)
            self.assertEqual((out.returncode, out.stdout), (2, b""), width)

    def test_the_middle_is_the_film(self):
        # Grain falls differently on another grid, so patches of four by four are compared. What
        # shines in the new strips glows into the picture next to them, the fires at 560 most of
        # all, so single patches are compared away from the edges.
        self.assertEqual(self.phone.shape[1], self.film.shape[1]+2*MORE)
        patch = lambda x: x.reshape(x.shape[0]//4, 4, WIDTH//4, 4, 3).mean(axis=(1, 3))
        for n, a, b in zip(FRAMES, self.film, self.phone):
            off = [np.abs(patch(b[MORE+k:MORE+k+len(a)])-patch(a)) for k in (-1, 0, 1)]
            self.assertLess(off[1].mean(), 1.4, n)
            self.assertLess(np.percentile(off[1][4:-8], 99), 10, n)
            self.assertLess(off[1].mean(), .75*min(off[0].mean(), off[2].mean()), n)

    def test_the_strips_go_on_with_the_picture(self):
        for n, x in zip(FRAMES, self.phone):
            step = np.abs(np.diff(x, axis=0)).mean(axis=(1, 2))         # from each row to the next
            for edge, near in ((MORE-1, step[:MORE+8]), (len(step)-MORE, step[-MORE-8:])):
                self.assertLess(step[edge], 1.35*np.median(near)+.6, n)            # no seam where the film ends
            for strip, inside in ((step[:MORE], step[MORE:MORE+8]), (step[-MORE:], step[-MORE-8:-MORE])):
                self.assertGreater(strip.min(), .4*inside.min(), n)                 # no row twice
                self.assertLess(strip.max(), 1.6*inside.max()+.6, n)
            for strip, inside in ((x[:MORE], x[MORE:2*MORE]), (x[-MORE:], x[-2*MORE:-MORE])):
                self.assertLess(abs(strip.mean()-inside.mean()), 5, n)              # nothing left dark or unlit


if __name__ == "__main__":
    unittest.main()
