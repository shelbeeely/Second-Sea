"""The lightning, in the finished pictures: where it stands, how it burns, and that it
never flashes more often than eyes should bear."""
import json
from pathlib import Path
import subprocess as sp
import unittest

import numpy as np

import film
import score
from tests.test_film import render_raw

STRIKES = [round(score.film_time(at)*film.FPS) for at, *_ in score.STRIKES]
BEFORE = Path("build/renderer-before")          # the renderer without bolts, where somebody has kept one


def luminance(frames):
    """Relative luminance, 0 to 1, of eight-bit pictures."""
    x = np.asarray(frames, np.float32)/255
    x = np.where(x <= .04045, x/12.92, ((x+.055)/1.055)**2.4)
    return x@np.array([.2126, .7152, .0722], np.float32)


def flashes(y):
    """How many flashes each second holds that begins at a frame of `y`. A flash is a
    pair of opposite changes of a tenth of full white, over a quarter of the picture."""
    low, high, way = y[0].copy(), y[0].copy(), np.zeros(y[0].shape, np.int8)
    turns = np.zeros(y.shape, np.uint8)
    for n, now in enumerate(y):
        low, high = np.minimum(low, now), np.maximum(high, now)
        rise, fall = (now-low >= .1) & (way != 1), (high-now >= .1) & (way != -1)
        turns[n] = rise | fall
        way = np.where(rise, 1, np.where(fall, -1, way))
        low, high = np.where(rise | fall, now, low), np.where(rise | fall, now, high)
    count = [turns[n:n+film.FPS+1].sum(axis=0)//2 for n in range(max(1, len(y)-film.FPS))]
    return [max(k for k in range(16) if (c >= k).mean() >= .25) for c in count]


def line(picture, left, right, top, bottom):
    """In each row of a box, where it is brightest and by how much it stands out there from
    what is a little to either side. In units of 1920 x 816."""
    s = picture.shape[1]/1920
    box = luminance(picture)[round(top*s):round(bottom*s), round(left*s):round(right*s)]
    at, side = box.argmax(axis=1), round(40*s)
    rows, w = np.arange(len(box)), box.shape[1]
    beside = np.maximum(box[rows, np.maximum(at-side, 0)], box[rows, np.minimum(at+side, w-1)])
    return left+(at+.5)/s, box[rows, at]-beside


class Bolts(unittest.TestCase):
    # The box each stands in, and the share of its rows that must show a thin bright line.
    # The second is out of focus, the seventh stays in the cloud, the eighth is a flicker. The
    # big one has forks side by side, and lights the sky next to it nearly white.
    BOXES = {88: ((400, 800, 80, 480), .85), 162: ((60, 380, 60, 640), 0), 180: ((1430, 1900, 20, 780), .85),
             216: ((330, 760, 20, 290), .6), 540: ((930, 1140, 340, 510), .8), 558: ((210, 400, 280, 400), .7),
             594: ((1000, 1300, 100, 270), 0), 1008: ((1000, 1160, 215, 280), .5)}

    def test_every_strike_is_seen(self):
        self.assertEqual(STRIKES, list(self.BOXES))
        width = 960
        s = width/1920
        frames = render_raw([n for f in self.BOXES for n in (f-6, f)], 4, width)
        for k, (f, ((a, b, c, d), share)) in enumerate(self.BOXES.items()):
            before, now = frames[2*k], frames[2*k+1]
            box = (slice(round(c*s), round(d*s)), slice(round(a*s), round(b*s)))
            self.assertGreater(luminance(now[box]).mean(), 1.08*luminance(before[box]).mean(), f)
            if share:
                self.assertGreater((line(now, a, b, c, d)[1] > .12).mean(), share, f)
                self.assertLess((line(before, a, b, c, d)[1] > .12).mean(), .1, f)

    def test_sea_and_stone_answer(self):
        # The first lies in the water under itself. The big one lights the wing it strikes.
        frames = luminance(render_raw([82, 88, 210, 216], 4, 480))
        path, beside = (slice(132, 180), slice(105, 160)), (slice(132, 180), slice(20, 60))
        gain = lambda box: frames[1][box].mean()/frames[0][box].mean()
        self.assertGreater(gain(path), 1.5)
        self.assertGreater(gain(path), 1.15*gain(beside))
        self.assertGreater(frames[3][110:180, 185:215].mean(), 1.6*frames[2][110:180, 185:215].mean())

    def test_flicker_on_the_same_path(self):
        # Where the trunk stands alone after the second flash, the first one burned too, and a
        # little to the side of it the sky was darker. The clouds drift, and the first strike with
        # them; the big one holds on to the statue, which grows smaller as the lens draws back.
        width = 960
        s = width/1920
        for f, later, box in ((88, 94, self.BOXES[88][0]), (216, 222, (400, 770, 20, 270))):
            first, second = render_raw([f, later], 2, width)
            x, _ = line(second, *box)
            y = box[2]+(np.arange(len(x))+.5)/s
            if f == 88:
                x = x+13.67*(later-f)/24
            else:
                (a, b), k = film.describe(later)["lamp_xy"], film.describe(later)["tower_scale"]
                (u, v), n = film.describe(f)["lamp_xy"], film.describe(f)["tower_scale"]
                x, y = u+(x-a)*n/k, v+(y-b)*n/k
            on = (y > 6) & (x > 6)
            i, j = (x[on]*s).astype(int), (y[on]*s).astype(int)
            bright = luminance(first)
            near = np.max([bright[j, i+d] for d in range(-2, 3)], axis=0)
            self.assertGreater((near > .85).mean(), .9, f)
            self.assertLess((bright > .85).mean(), .12, f)            # and that is not so everywhere

    def test_no_more_than_three_flashes_in_a_second(self):
        # The count itself first: four flashes are four, a shiver is none, a corner is nothing.
        beat = np.array([.2, .6, .6, .2, .2, .2]*4+[.2])
        wave = np.tile(beat[:, None, None], (1, 8, 8))
        self.assertEqual(flashes(wave), [4])
        self.assertEqual(flashes(.2+.2*(wave-.2)), [0])
        wave[:, 3:] = wave[:, :, 3:] = .2
        self.assertEqual(flashes(wave), [0])
        # Then the storm, with the flashes of the lamp in it.
        for first, end in ((0, 264), (528, 624)):
            seen = flashes(luminance(render_raw(range(first, end), 4, 160)))
            self.assertLessEqual(max(seen), 3, (first, seen))
            if not first:
                self.assertGreaterEqual(max(seen), 1)

    def test_the_faint_ones_flicker_faintly(self):
        # Where strikes stand close together, the light only dies away after the flash.
        for f in (162, 180, 540, 558, 594):
            y = luminance(render_raw(range(f, f+10), 4, 160))
            after = np.maximum.accumulate(y[::-1])[::-1][1:]          # the brightest still to come
            again = (after-np.minimum.accumulate(y)[:-1]).max(axis=0)
            self.assertLess((again >= .1).mean(), .25, f)

    def test_calm_between_strikes(self):
        states = [json.loads(row) for row in sp.check_output([film.RENDERER, "--timeline"], text=True).splitlines()]
        storm = np.array([s["storm"] for s in states])
        for k, f in enumerate(STRIKES):
            power = score.STRIKES[k][1]
            self.assertGreater(storm[f], .75*power, f)
            # The first is heralded by a glow, and its light is slow to go.
            self.assertLess(max(storm[f-6], storm[f+11]) if k else storm[f+30], .1*power, f)
        near = np.zeros(len(storm), bool)
        for f in STRIKES[1:]:
            near[f-1:f+11] = True
        self.assertFalse(storm[144:][~near[144:]].any())

    @unittest.skipUnless(BEFORE.exists(), "no older renderer to compare with")
    def test_calm_frames_are_as_they_were(self):
        ids = [40, 130, 330, 700, 1300]
        now = render_raw(ids, 4).astype(int)
        old = np.frombuffer(sp.check_output([str(BEFORE), str(film.CACHE), "480", *map(str, ids)], stderr=sp.DEVNULL), np.uint8).reshape(now.shape)
        for n, a, b in zip(ids, now, old):
            # The strike that is gone from 9.98 s left a trace in every sky: a few ten-thousandths
            # in the first shot, a hundred-thousandth in the farewell and in the sea outside the window.
            self.assertLessEqual(np.abs(a-b).max(), 1, n)
            self.assertLessEqual((a != b).mean(), {40: .02, 130: .02, 700: .001, 1300: .0001}.get(n, 0), n)


if __name__ == "__main__":
    unittest.main()
