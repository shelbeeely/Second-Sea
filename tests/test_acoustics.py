import unittest
from unittest.mock import patch
import numpy as np
import score
from acoustics import response, spatialize, RATE, HZ


def pose(x=0, z=100, walls=(), echoes=(), detour=0):
    return dict(position=[0,0,0], target=[0,0,1], view="exterior",
                sound=dict(source=[x,0,z], walls=walls, echoes=echoes, detour=detour))


class Acoustics(unittest.TestCase):
    def test_distance_and_material(self):
        close = response(pose())[0][0]
        far = response(pose(z=500))[0][0]
        glass = response(pose(walls=["glass"]))[0][0]
        stone = response(pose(walls=["stone"]))[0][0]
        self.assertLess(far[1], close[1])
        self.assertLess(stone[2], glass[2])
        self.assertLess(glass[2]/close[2], glass[1]/close[1])
        self.assertLess(close[0], response(pose(), "air")[0][0,0])
        self.assertAlmostEqual(close[0], 10/1480)

    def test_direction(self):
        left = response(pose(100))[0][0]
        right = response(pose(-100))[0][0]
        self.assertGreater(left[3], left[4])
        self.assertAlmostEqual(left[3], right[4])
        self.assertGreater(response(pose(z=-100))[0][0,-1], left[-1])

    def test_echo_and_edge(self):
        sample = pose(walls=["metal"], echoes=[[3, 5, 14, "stone", True]], detour=12)
        taps, room = response(sample)
        self.assertGreater(room, 0)
        self.assertGreater(taps[2,0], taps[0,0])
        self.assertGreater(taps[2,1], 0)
        self.assertGreater(taps[3,1], taps[3,2])
        impulse = np.zeros(1000)
        impulse[5] = 1
        wet = spatialize(impulse, [sample]*2)
        self.assertTrue(np.any(wet[:,2000:]))
        self.assertTrue(np.array_equal(wet, spatialize(impulse, [sample]*2)))

    def test_surface_and_walls(self):
        def heard(ear, dry=True, **sound):
            p = pose()
            p["sound"].update(dry=dry, **sound)
            return response(dict(p, ear=ear))[0][0]
        deck, tower, under, deep = (heard(e) for e in ((0,0,0), (0,1,0), (1,0,2), (1,0,60)))
        self.assertAlmostEqual(deck[0], 10/343)                      # through the air, so it is late
        self.assertAlmostEqual(under[0], 10/1480)
        self.assertLess(tower[2]/tower[1], .3*deck[2]/deck[1])       # dull through stone
        self.assertLess(under[2], .05*deck[2])                       # and hardly at all through the surface
        self.assertLess(deep[1], .1*under[1])
        self.assertLess(heard((0,0,0), dry=False)[2], .1*heard((1,0,2), dry=False)[2])
        self.assertGreater(heard((1,0,9), dry=False, walls=["stone"]*6, bends=True)[1],
                           10*heard((1,0,9), dry=False, walls=["stone"]*6)[1])

    def test_one_storm_three_places(self):
        # The storm does not end. What is heard of it depends on where the lens of the film is.
        ears = {}
        for cut, floor in (("extended", 0), ("jack", 45), ("follow", 45)):
            with patch("acoustics.depths", lambda times, origin: np.interp(times, [26, 60, 160], [0, 15, floor])):
                ears[cut] = score.Ear(cut)
        storm = lambda cut, at: [float(x) for x in ears[cut].storm(at)]
        for cut in ears:
            self.assertEqual(storm(cut, 3)[0] > .2, cut == "extended")  # under water with him at first, or at the water line
            self.assertEqual(storm(cut, 8), storm("extended", 8), cut)
            self.assertAlmostEqual(storm(cut, 15)[0], 1, msg=cut)    # and out in it on the swim
        for at in (24.5, 40, 80, 120, 160):
            self.assertLess(storm("jack", at)[0], .001, at)          # no rain in the cabin
            self.assertGreater(storm("extended", at)[0], .09, at)    # and always some on the open sea
            self.assertGreater(sum(storm("extended", at)), 1.4*sum(storm("jack", at)), at)
        self.assertGreater(storm("jack", 24.5)[1], 3*storm("jack", 80)[1])
        self.assertLess(sum(storm("jack", 160)), .06)

    def test_moving_source(self):
        tone = np.sin(np.arange(RATE)*2*np.pi*1000/RATE)
        moving = [pose(z=1000-148*i/HZ) for i in range(HZ+1)]
        out = spatialize(tone, moving)[0, RATE//5:RATE*4//5]
        peak = np.argmax(abs(np.fft.rfft(out))) * RATE / len(out)
        self.assertAlmostEqual(peak, 1010, delta=2)
