"""Check the optional piano slot without distributing a recording."""
import tempfile
import unittest
from pathlib import Path

import numpy as np
from scipy.io import wavfile

import score


class ScherzoTest(unittest.TestCase):
    def test_cabin(self):
        sr = score.SR
        t = np.arange(46*sr) / sr
        buses = [np.zeros((n, len(t)), dtype="f4") for n in (2, 2, 5, 5, 2, 2)]
        buses[0][:] = .05 * np.sin(2*np.pi*220*t)
        sub = np.ones(len(t))
        events = []
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "tone.wav"
            wavfile.write(source, sr, (.1*np.sin(2*np.pi*440*t[:18*sr])).astype("f4"))
            with self.assertRaises(ValueError):
                score.scherzo(source, 2, buses, sub, events)
            score.scherzo(source, 1, buses, sub, events)
        self.assertEqual([(e["start"], e["end"]) for e in events], [(27.7, 44.5)])
        self.assertTrue(np.array_equal(buses[1], buses[3][:2]))
        self.assertGreater(np.max(np.abs(buses[1][:, 30*sr:40*sr])), .01)
        self.assertFalse(buses[1][:, (t < 27.7) | (t >= 44.5)].any())
        self.assertEqual(sub[35*sr], 0)
        self.assertEqual(sub[45*sr], 1)
