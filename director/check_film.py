"""Integration checks on the same physical bake. Run make test-director-film."""
import json
from pathlib import Path
import subprocess as sp
from tempfile import TemporaryDirectory

frames = [50, 198, 324, 400, 924, 1400]
pixels = 320 * 136 * 3
reference = sp.check_output(["build/renderer", "build/cache", "320", *map(str, frames)])
with TemporaryDirectory() as folder:
    root = Path(folder)
    shot = root / "shot.json"
    film = json.loads(Path("shots/film.json").read_text())
    film["render"].update(width=320, height=136)
    shot.write_text(json.dumps(film))
    def session(requests):
        lines = "".join(json.dumps(r)+"\n" for r in requests)
        response = sp.check_output(["build/director", shot, "session"], input=lines, text=True)
        return [json.loads(line) for line in response.splitlines()]

    requests = [dict(op="preview", output=str(root / str(f)), time=f/24) for f in frames]
    results = session(requests)
    for i, f in enumerate(frames):
        assert results[i]["frame"] == f
        assert (root / str(f)).read_bytes() == b"P6\n320 136\n255\n" + reference[i*pixels:(i+1)*pixels], f
    film["keys"][0].update(zoom=1.25, panX=.05)
    shot.write_text(json.dumps(film))
    changed = sp.check_output(["build/director", shot, "raw", "324", "325", "320"])
    assert len(changed) == pixels and changed != reference[2*pixels:3*pixels]

    city = json.loads(Path("shots/rapture.json").read_text())
    city["render"].update(width=320, height=136)
    shot.write_text(json.dumps(city))
    first = dict(op="preview", output=str(root/"a"), time=0)
    other = dict(first, output=str(root/"b"), camera=city["keys"][1])
    a, b, bad = session([first, other, dict(first, time=20)])
    assert a["frame"] == b["frame"] == 864 and "error" in bad
    assert (root/"a").read_bytes() != (root/"b").read_bytes()
    city["production"]["composite"] = False
    shot.write_text(json.dumps(city))
    pick, isolated = session([dict(op="pick", x=160, y=68), dict(first, output=str(root/"c"))])
    assert pick is None or "point" in pick
    assert isolated["frame"] == 864
    assert (root/"c").read_bytes() != (root/"a").read_bytes()
    print("Native film frames match", frames, "and both framing and freecam respond to JSON")
