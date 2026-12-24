"""The picture for bright screens, read back from what the renderer writes. The arithmetic and
every target are in tests/grade.cpp; `make targets` prints them."""
import json
import os
from pathlib import Path
import re
import subprocess as sp
import tempfile
import unittest

import numpy as np

import film

PEAK = {"tv": 300, "pixel": 2000, "archive": 4000}
SIGNAL = np.power(np.arange(65536)/65535, 32/2523)
NITS = 1e4*np.power(np.maximum(SIGNAL-3424/4096, 0)/(2413/128-2392/128*SIGNAL), 16384/2610)      # ST 2084


def draw(screen, ids, width, jobs=3):
    """Codes, and the figures that --light gives for them."""
    with tempfile.TemporaryDirectory() as room:
        light = Path(room)/"light"
        out = sp.check_output([str(film.RENDERER), str(film.CACHE), str(width), "--grade", screen, "--light", str(light),
                               *map(str, ids)], env={**os.environ, "OMP_NUM_THREADS": str(jobs)}, stderr=sp.DEVNULL)
        lines = [json.loads(line) for line in light.read_text().splitlines()]
    return np.frombuffer(out, "<u2").reshape(len(ids), -1, width, 3), lines


class Grade(unittest.TestCase):
    def test_begins_and_ends_in_black(self):
        for screen in PEAK:
            codes, lines = draw(screen, [0, 6, 20, film.FRAMES-1], 160)
            self.assertFalse(codes[[0, 3]].any())
            self.assertEqual([lines[0]["max"], lines[3]["max"]], [0, 0])
            # On the way in it is light that grows, and black stays black.
            self.assertLess(lines[1]["mean"], .1*lines[2]["mean"])

    def test_figures_are_those_of_the_picture(self):
        ids = [610, 88, 330, 1060, 200]                                     # in the order asked for, not that of the film
        for screen, peak in PEAK.items():
            codes, lines = draw(screen, ids, 320)
            self.assertEqual([a["frame"] for a in lines], ids)
            self.assertEqual([a["scene"] for a in lines], ["Down to the lock", "Open water", "Undertow", "The city", "The call"])
            for x, a in zip(NITS[codes], lines):
                top = x.max(axis=2)
                self.assertLessEqual(top.max(), peak)
                np.testing.assert_allclose(a["maxscl"], x.max(axis=(0, 1)), rtol=1e-4)
                np.testing.assert_allclose([a["max"], a["mean"], a["average"]], [top.max(), top.mean(), top.mean()], rtol=1e-4)
                self.assertEqual(list(a["percentiles"]), "1 5 10 25 50 75 90 95 99 99.98".split())
                np.testing.assert_allclose(list(a["percentiles"].values()),
                                           np.percentile(top, [float(p) for p in a["percentiles"]], method="inverted_cdf"), rtol=1e-4)

    def test_targets_in_the_written_picture(self):
        # tests/grade.cpp measures them all before the last step. These few are read from the file.
        goals = re.findall(r'\{"([^"]+)",(\d+),([^{}]+),Goal::(\w+),([\d.]+)f?,([\d.]+)f?\}', Path("src/grade.h").read_text())
        self.assertEqual(len(goals), 9)
        goals = [g for g in goals if int(g[1]) < 400]
        for k, screen in enumerate(("tv", "pixel")):
            codes, _ = draw(screen, [g[1] for g in goals], 960)
            for (name, _, box, how, *targets), x in zip(goals, NITS[codes].max(axis=3)):
                x0, y0, x1, y1, share = (float(v.strip("f").replace("ALL", "1e4")) for v in box.split(","))
                x = x[int(max(0, y0/2)):int(y1/2)+1, int(max(0, x0/2)):int(x1/2)+1]
                have, want = x.mean() if share < 0 else np.percentile(x, share), float(targets[k])
                self.assertGreater(have, .85*want, (screen, name))
                self.assertLess(have, want*(1.15 if how == "MEET" else 1), (screen, name))

    def test_grade_glides_where_the_camera_runs_on(self):
        for screen in ("tv", "pixel"):
            for middle in (588, 720, 1188):
                _, lines = draw(screen, range(middle-13, middle+14, 2), 160)
                middle_tone = np.log([a["percentiles"]["75"] for a in lines])
                self.assertLess(np.abs(np.diff(middle_tone)).max(), .09, (screen, middle))

    def test_scenes_have_the_times_of_the_film(self):
        # Seconds of the film, from the plan of the grade. The scenes of a cut begin on it.
        ids = [round(24*t) for t in (0, 6, 10.5, 15, 21, 24.5, 30, 49.5)]
        after, before = (draw("tv", [n+d for n in ids[d < 0:]], 160)[1] for d in (0, -1))
        names = [a["scene"] for a in after]
        self.assertEqual(names, ["Open water", "The call", "Undertow", "Her eye", "The night sea", "Down to the lock", "The city", "The bottle"])
        self.assertEqual([a["scene"] for a in before], names[:-1])

    def test_light_needs_a_grade(self):
        for wrong in (("--light", "/dev/null"), ("--grade", "tv", "--light", "/nowhere/light")):
            done = sp.run([str(film.RENDERER), str(film.CACHE), "160", *wrong, "0"], capture_output=True)
            self.assertNotEqual(done.returncode, 0)
            self.assertEqual(done.stdout, b"")

    @unittest.skipUnless(os.environ.get("BEFORE"), "Set BEFORE to a renderer that had no --grade and drew the same scenes")
    def test_eight_bits_are_as_before(self):
        args = [str(film.CACHE), "480", "20", "88", "216", "330", "450", "610", "1060", "1240", "1478", "1505"]
        new, old = (sp.check_output([name, *args], stderr=sp.DEVNULL) for name in (str(film.RENDERER), os.environ["BEFORE"]))
        self.assertEqual(new, old)


if __name__ == "__main__":
    unittest.main()
