import unittest
import numpy as np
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

    def test_moving_source(self):
        tone = np.sin(np.arange(RATE)*2*np.pi*1000/RATE)
        moving = [pose(z=1000-148*i/HZ) for i in range(HZ+1)]
        out = spatialize(tone, moving)[0, RATE//5:RATE*4//5]
        peak = np.argmax(abs(np.fft.rfft(out))) * RATE / len(out)
        self.assertAlmostEqual(peak, 1010, delta=2)
