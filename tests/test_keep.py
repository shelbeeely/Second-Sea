"""What has not changed is taken from an earlier film, and only that."""
import json
from pathlib import Path
import tempfile
import unittest
from unittest import mock

import deliver
import keep

HEAD = "#format: frame checksums\n"


def frames(first, end, mark="whole"):
    return HEAD+"".join(f"0, {i}, {i}, 1, 9, {mark}{first+i}\n" for i in range(end-first))


class Keep(unittest.TestCase):
    parts = ((0, 40), (40, 90), (90, 200), (200, 260))

    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.old, self.new = Path(temp.name)/"old", Path(temp.name)/"new"
        self.old.mkdir()
        for first, end in self.parts:
            stem = self.old/f"{first:04d}"
            stem.with_suffix(".mkv").write_text("pictures")
            stem.with_suffix(".frames").write_text(frames(first, end))
            stem.with_suffix(".small").write_text(json.dumps({"cut": deliver.CUT.name, "quality": "fast", "first": first, "end": end,
                                                              "small": [f"small{i}" for i in range(first, end)]}))

    def keep(self, changed=(), whole="whole", quality="fast"):
        def draw(first, end, folder):
            (folder/f"{first:04d}.frames").write_text(frames(first, end, whole))
        with mock.patch.object(keep, "small", lambda cut, a, b: (f"small{i}"+"!"*(i in changed) for i in range(a, b))):
            return keep.keep(deliver.CUT, quality, self.old, self.new, draw)

    def test_one_changed_frame_gives_up_its_part_alone(self):
        self.assertEqual(self.keep(changed=(89,)), [(0, 40), (90, 200), (200, 260)])
        self.assertEqual(sorted(p.name for p in self.new.glob("*.mkv")), ["0000.mkv", "0090.mkv", "0200.mkv"])
        self.assertEqual(len([*self.new.iterdir()]), 9)

    def test_a_whole_frame_that_differs_gives_up_all(self):
        self.assertEqual(self.keep(whole="another"), [])
        self.assertFalse(self.new.exists())

    def test_another_size_or_a_part_without_small_frames_is_not_taken(self):
        self.assertEqual(self.keep(quality="master"), [])
        (self.old/"0040.small").unlink()
        self.assertEqual(self.keep(), [(0, 40), (90, 200), (200, 260)])

    def test_the_plan_draws_the_rest_and_nothing_twice(self):
        end = deliver.FRAMES
        for kept in ([], [(0, 144), (504, end)], [(100, 101), (101, 300), (4000, 4200)], [(0, end-1)]):
            for quality in keep.QUALITIES:
                parts = [tuple(map(int, p.split("-"))) for p in deliver.plan(quality, kept)]
                self.assertEqual([i for a, b in sorted(parts+kept) for i in range(a, b)], [*range(end)])
        self.assertEqual(deliver.plan("fast", [(0, 2000), (2000, end)]), [])


if __name__ == "__main__":
    unittest.main()
