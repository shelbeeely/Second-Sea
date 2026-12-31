import json
import unittest
from pathlib import Path
from unittest.mock import patch
import numpy as np
import score
from director.delivery import Cut


class Eyes(unittest.TestCase):
    """The director may change whose eyes these are at any point: director/check_pov.py looks at the pictures."""

    def test_a_cut_with_several(self):
        cut = Cut("jack gown@0:40.5, wide@62")
        self.assertEqual(cut.eyes, [(0, "jack"), (40.5, "gown"), (62, "extended")])
        self.assertEqual([cut.who(t) for t in (0, 40.4, 40.5, 61.9, 62, 178)], ["jack", "jack", "gown", "gown", "extended", "extended"])
        povs = json.loads(cut.shot.read_text())["production"]["ride"]["povs"]
        self.assertEqual([(round((p["time"]+92)*24), p["pov"]) for p in povs], [(0, "jack"), (972, "gown"), (1488, "extended")])
        self.assertEqual((cut.frames, cut.offset, cut.departs), (4279, -1596, 2208))         # one film with one length

    def test_one_of_them_alone(self):
        self.assertEqual(Cut("jack").shot, Path("shots/arrival.json"))
        self.assertNotIn("povs", json.loads(Cut("extended").shot.read_text())["production"]["ride"])
        self.assertEqual(json.loads(Cut("suit").shot.read_text())["production"]["ride"]["povs"], [dict(time=-92, pov="suit")])

    def test_what_is_no_cut(self):
        for wrong in ("", "nobody", "jack@3", "jack gown@9 suit@9", "jack gown@9 suit@4"):
            with self.assertRaises(ValueError, msg=wrong):
                Cut(wrong)

    def test_the_page_has_the_same_people(self):
        page = Path("director/desk.html").read_text()
        order = [page.index(f'["{who}",') for who in (*Cut.VIEWS, *Cut.PASSENGERS)]
        self.assertEqual(order, sorted(order))                                              # as they stand on the sheet

    def test_the_ear_goes_along(self):
        with patch("acoustics.depths", lambda times, origin: np.interp(times, [0, 52], [2, 116])):
            ears = {cut: score.Ear(cut) for cut in ("extended", "gown", "extended gown@30 extended@60")}
        at = np.array([15., 29.9, 45, 59.9, 60.1, 100])
        wide, gown, both = (np.array(ear(at)[:2]) for ear in ears.values())
        np.testing.assert_array_equal(both[:, [0, 1, 4, 5]], wide[:, [0, 1, 4, 5]])
        np.testing.assert_array_equal(both[:, [2, 3]], gown[:, [2, 3]])
        self.assertLess(ears["gown"].storm(45.)[0], .001)                                   # no rain a hundred metres down


if __name__ == "__main__":
    unittest.main()
