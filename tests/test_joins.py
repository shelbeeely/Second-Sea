"""Where one scene goes over into the next: he comes up out of the water into the storm, and from the
wide storm it is a cut to the steps and one to the city. See `EDIT` in src/core.h and `STEPS` in src/cut.h."""
import subprocess as sp
import unittest

import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt

import deliver
import film
import score
from tests.test_film import render_raw

UP, CUT, STEPS = 144, 252, 344


def of_the_film(first, end, width=160):
    """Pictures as they are delivered: the story, and then the ride."""
    film.run("make", "-s", "director")
    raw = sp.check_output(list(map(str, deliver.CUT.raw(first, end, width))))
    return np.frombuffer(raw, np.uint8).reshape(end-first, -1, width, 3).astype(float)


class Picture(unittest.TestCase):
    def test_he_is_under_water_before_he_is_up(self):
        # The owner on 2026-12-29: his hand was over the water before he had been under it.
        self.assertEqual([film.describe(n)["shot"] for n in (0, UP-1, UP, CUT-1, CUT)], ["City below", "City below", "Undertow", "Undertow", "The call"])

    def test_city_to_wreck_to_wide_storm(self):
        for cut in (UP, CUT):
            frames = render_raw(range(cut-4, cut+4), 4, 320).astype(float)
            steps = np.abs(np.diff(frames, axis=0)).mean(axis=(1, 2, 3))
            self.assertGreater(steps[3], 2 * max(steps[:3].max(), steps[4:].max()))
        frames = render_raw(range(UP-4, UP), 4, 320).astype(float)
        # The lens stood in the water line: under it, away from Hephaestus, the city is green.
        green = lambda f: (f[:, 75:, 170:260, 1]-f[:, 75:, 170:260, 0]).mean()
        self.assertGreater(green(frames), 15)
        # Lamp and foot of the tower are both in the picture until the third bolt has struck.
        for n in (252, 270, 288, 324):
            shot = film.describe(n)
            self.assertGreater(shot["lamp_xy"][1], 100)
            self.assertLess(shot["lamp_xy"][1]+375*shot["tower_scale"], 816)
            self.assertTrue(800 < shot["lamp_xy"][0] < 1500, shot["lamp_xy"])        # left of the middle at first, for the tail in its fire is on the right

    def test_three_pictures_that_hold_still(self):
        # The owner on 2026-12-31: no pan by the lighthouse, no dead space, and the whole city at once. The storm, the steps and
        # the city are a cut apart, and between the cuts the lamp stands where it stood.
        for a, b in ((CUT, STEPS), (STEPS, deliver.CUT.opening)):
            lamps = np.array([film.describe(n)["lamp_xy"] for n in range(a, b, 6)])
            self.assertLess(np.ptp(lamps, axis=0).max(), 1, (a, b))
        for cut in (STEPS, deliver.CUT.opening):
            step = np.abs(np.diff(of_the_film(cut-3, cut+3, 160), axis=0)).mean(axis=(1, 2, 3))
            self.assertGreater(step[2], 2*max(step[:2].max(), step[3:].max()), (cut, step))
        first, last = (of_the_film(n, n+1)[0].astype(float) for n in (deliver.CUT.opening, deliver.CUT.departs))
        rows = first.shape[0]
        for picture in (first, last):                        # the line stands at 352 of 816, and what is under it is green
            low = picture[int(rows*.5):]
            self.assertGreater((low[..., 1]-low[..., 0]).mean(), 8)

    def test_the_wait_runs_on_into_the_way_down(self):
        # Nothing jumps there, and the waves go on as fast as they did.
        join = deliver.CUT.departs
        step = np.abs(np.diff(of_the_film(join-8, join+8), axis=0)).mean(axis=(1, 2, 3))
        self.assertLess(step.max(), 1.35*np.median(step), (join, step))
        self.assertGreater(step.min(), .6*np.median(step), (join, step))

    def test_the_sea_goes_round_without_a_seam(self):
        # The baked waves are used again after a while: frames 603+1000 of the clock and the 48 after it.
        journey = deliver.CUT
        for clock in (1603, 1651):
            at = clock-360                                   # `Cut::now` is the time of the film and 15 seconds
            step = np.abs(np.diff(of_the_film(at-6, at+6)[:, 40:], axis=0)).mean(axis=(1, 2, 3))
            self.assertLess(step.max(), 1.35*np.median(step), (clock, step))

    def test_it_opens_and_closes_on_black(self):
        end = np.concatenate([of_the_film(deliver.FRAMES-k, deliver.FRAMES-k+1) for k in (36, 24, 16, 8, 4, 1)]).mean(axis=(1, 2, 3))
        self.assertGreater(end[0], 9)
        self.assertTrue((np.diff(end[1:]) < 0).all(), end)
        self.assertEqual((end[-1], of_the_film(0, 1).max()), (0, 0))

    def test_the_storm_stays_and_the_moon_comes_through(self):
        # Until 2026-12-28 the storm moved off and the sun came out. The owner wants the storm of the painting to the end.
        self.assertGreater(film.describe(400)["rain"], .9)
        self.assertGreater(film.describe(500)["rain"], .9)
        # The moon stands in a thin place of the cloud now and then, and is gone in between.
        # It is small and white, to scale, and stands north-east (src/storm.h): in this shot some 1429 across.
        def moon(at):
            sky = of_the_film(at, at+1, 960)[0, :70, 694:734].mean(axis=2)
            return sky.max()/np.median(sky)
        shows, hidden = moon(2010), moon(1560)
        self.assertGreater(shows, 1.8)
        self.assertGreater(shows, 1.3*hidden)


class Sound(unittest.TestCase):
    def test_water_becomes_air(self):
        for name in ("score.wav", "surround.wav"):
            rate, x = wavfile.read(film.BUILD/name)
            x = x.T/float(np.iinfo(x.dtype).max+1)
            x = x if len(x) == 2 else x[[0, 1, 2, 4, 5]]

            def level(low, first, last, step=.1):
                y = sosfilt(butter(4, low, btype="highpass", fs=rate, output="sos"), x)
                n = round((last-first)/step)
                return np.array([10*np.log10(np.mean(y[:, int((first+k*step)*rate):int((first+(k+1)*step)*rate)]**2)+1e-12) for k in range(n)])
            # It begins quietly. Under water there are no high notes; at the surface the rain is there.
            self.assertLess(level(20, 0, .2).max(), level(20, 13.5, 14).max()-15, name)
            self.assertLess(level(3000, 1, 4).mean(), level(3000, 11, 13).mean()-10, name)
            # And it comes up while the pictures change, in no step that would be heard as a switch.
            self.assertLess(np.diff(level(3000, 4.9, 6.4)).max(), 12, name)
            self.assertLess(np.abs(np.diff(level(200, 14.7, 15.4))).max(), 6, name)


if __name__ == "__main__":
    unittest.main()
