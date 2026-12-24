"""She shuts her eye on the city, and what opens is the night sea: film frames 486 to 530."""
import json
import subprocess as sp
import unittest

import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt

import film
import score

FIRST, LAST, CUT = 480, 536, 504


class Picture(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        ids = range(FIRST, LAST)
        out = sp.check_output([str(film.RENDERER), str(film.CACHE), "480", *map(str, ids)], stderr=sp.DEVNULL)
        cls.film = np.frombuffer(out, np.uint8).reshape(len(ids), 204, 480, 3)
        cls.mean = cls.film.mean(axis=(1, 2, 3))

    def at(self, first, last=None):
        return self.mean[first-FIRST] if last is None else self.mean[first-FIRST:last-FIRST]

    def test_no_cut_to_be_seen(self):
        # It was one step of 36 levels between two frames. Down, up and settling, none is a third of that.
        self.assertLess(np.abs(np.diff(self.mean)).max(), 12)
        # And only once: down to the cut, up to the dazzle, and gently back.
        top = FIRST+int(self.mean.argmax())
        self.assertTrue(516 < top < 527, top)
        self.assertLess(np.diff(self.at(488, CUT+1)).max(), .1)
        self.assertGreater(np.diff(self.at(CUT, top+1)).min(), 0)
        self.assertLess(np.diff(self.at(top, LAST)).max(), .1)

    def test_dark_but_not_dead(self):
        self.assertLess(self.at(501, 508).max(), .1*self.at(486))
        self.assertLess(self.at(503, 507).max(), 2)
        self.assertLessEqual(sum(not f.any() for f in self.film), 2)
        # `deliver.validate` wants the pictures of the film to differ.
        self.assertGreaterEqual(len({f.tobytes() for f in self.film}), len(self.film)-1)

    def test_the_lid_is_shut_before_it_is_dark(self):
        # Her eye is brighter than the skin round it, for as long as any of it is open.
        eye, skin = self.film[:, 88:112, 190:250].max(axis=(1, 2, 3)).astype(float), self.film[:, 125:150, 150:250].mean(axis=(1, 2, 3))
        ratio = eye/np.maximum(skin, 1)
        self.assertGreater(ratio[486-FIRST], 4)
        self.assertGreater(ratio[494-FIRST], 2.5)
        self.assertLess(ratio[498-FIRST], 2.5)
        self.assertGreater(skin[498-FIRST], .1*skin[486-FIRST])

    def test_the_gaze_opens_from_the_horizon(self):
        row = lambda n: self.film[n-FIRST].mean(axis=2)
        horizon = film.describe(508)["horizon"]/4
        first = row(508)
        self.assertLess(abs(first.mean(axis=1).argmax()-horizon), 12)
        self.assertEqual(first[:100].max(), 0)                                      # the sky is still behind the lid
        self.assertLess(first[:, :40].mean(), .3*first[:, 200:280].mean())          # and the corners are shut
        lit = [int((row(n).max(axis=1) > 12).sum()) for n in range(507, 524)]
        self.assertEqual(lit, sorted(lit))
        self.assertGreater(lit[-1], 200)

    def test_dazzled_at_first(self):
        # Too bright by a little, and settled before the lamp turns to us at 540.
        settled = self.at(531, LAST)
        self.assertTrue(1.1 < self.mean.max()/settled.mean() < 1.4)
        self.assertLess(np.ptp(settled), 2.5)


class Sound(unittest.TestCase):
    def test_her_heart_and_then_the_surf(self):
        shut, cut = score.film_time(28.25), score.film_time(score.GAPS[1])
        beats = [e["start"] for e in json.loads((film.BUILD/"score.json").read_text()) if e["source"] == "Heartbeat"]
        self.assertLess(abs(beats[-2]-shut), .08)                                   # the last one, as the lid is down
        self.assertLess(beats[-1], cut)
        for name in ("score.wav", "surround.wav"):
            rate, x = wavfile.read(film.BUILD/name)
            x = x.T/float(np.iinfo(x.dtype).max+1)
            x = x if len(x) == 2 else x[[0, 1, 2, 4, 5]]

            def level(low, first, last, step=.1):
                y = sosfilt(butter(4, low, btype="highpass", fs=rate, output="sos"), x)
                n = round((last-first)/step)
                return np.array([10*np.log10(np.mean(y[:, int((first+k*step)*rate):int((first+(k+1)*step)*rate)]**2)+1e-12) for k in range(n)])
            # Next to nothing between the two worlds, but for her heart.
            before, dark, after = level(200, 20, 20.4).mean(), level(200, 20.8, 21.1).mean(), level(200, 21.8, 22.2).mean()
            self.assertLess(dark, before-14, name)
            self.assertLess(dark, after-8, name)
            # Wind and surf come up with the picture. They used to be switched on: 20 dB in a tenth of a second.
            surf = level(3000, 20.9, 22)
            self.assertLess(np.diff(surf).max(), 12, name)
            self.assertGreater(surf[-1], surf[:3].max()+15, name)
            self.assertLess(np.diff(level(200, 20.9, 22)).max(), 6, name)


if __name__ == "__main__":
    unittest.main()
