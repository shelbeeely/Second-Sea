"""Where one scene goes over into the next: he comes up out of the water into the storm, and the storm sea
goes down to the city in one take. See `EDIT` in src/core.h."""
import subprocess as sp
import unittest

import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt

import deliver
import film
import score
from tests.test_film import render_raw

UP, CUT = 144, 252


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
            self.assertGreater(shot["lamp_xy"][0], 1200)

    def test_one_take_from_the_storm_to_the_city(self):
        # As the film has it: the way back from the steps goes by the time that passes.
        step = [np.abs(np.diff(of_the_film(a, b, 160), axis=0)).mean(axis=(1, 2, 3)).max() for a, b in ((362, 440), (463, 540))]
        self.assertLess(max(step), 8)

    def test_the_lens_comes_to_rest_without_a_cut(self):
        # The storm sea runs on into the long wait, and that into the way down. Nothing jumps
        # there, and the waves go on as fast as they did.
        journey = deliver.CUT
        for join in (journey.opening, journey.departs):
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
        def moon(at):
            frame = of_the_film(at, at+1, 480)[0].mean(axis=2)
            x, y = 1445/4, 76/4                                          # where src/cut.h has it once the lens is down
            row, column = np.mgrid[:frame.shape[0], :480]
            far = np.hypot(row-y, column-x)
            return frame[far < 5].mean()/frame[(far > 16) & (far < 26)].mean()
        shows, hidden = moon(2064), moon(1656)
        self.assertGreater(shows, 1.25)
        self.assertGreater(shows, 1.15*hidden)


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
