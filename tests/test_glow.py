"""The light of the city on the whale, before the city is seen."""
import unittest

from tests.test_film import render_raw


def green(frame, y0, y1, x0, x1):
    # How far green stands above blue there, in levels of 255.
    box = frame[y0:y1, x0:x1].astype(float)
    return box[..., 1].mean()-box[..., 2].mean()


class Glow(unittest.TestCase):
    def test_her_belly_and_the_low_water_turn_green(self):
        first, late = render_raw([258, 330], 2)
        # Under her chin as she comes in, and low on her belly when she has turned up.
        self.assertGreater(green(late, 180, 200, 250, 320), green(first, 172, 198, 80, 145)+4)
        self.assertGreater(green(late, 180, 200, 250, 320), 3)
        # The same corner of open water both times. It is lit, and still dark.
        self.assertGreater(green(late, 150, 200, 425, 475), green(first, 150, 200, 425, 475)+2)
        self.assertLess(late[150:200, 425:475].mean(), 45)

    def test_the_light_holds_over_the_cut_to_her_eye(self):
        # Low on her belly in both: no greener light may be lost, and none may flash up.
        under, eye, later = render_raw([359, 360, 400], 3)
        a, b, c = green(under, 150, 198, 340, 400), green(eye, 130, 175, 330, 460), green(later, 130, 175, 330, 460)
        self.assertGreater(b, a)
        self.assertLess(b, a+6)
        level = [box[..., 1].mean() for box in (under[150:198, 340:400], eye[130:175, 330:460])]
        self.assertAlmostEqual(level[1]/level[0], 1, delta=.06)     # as bright a green on both sides
        self.assertGreater(c, b)                    # and it goes on growing with the city


if __name__ == "__main__":
    unittest.main()
