"""The director may look through anybody's eyes at any moment, and that is all it does.

One session goes from one pair of eyes to the next. The world stays the same to the last bit, a free lens that stands by
sees the same picture, whoever was chosen, and a cut with several of them has in each of its frames what those eyes see."""
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import subprocess
import tempfile

from trailer import trailer

TIMES = -91, -88, -84, -79, -60, -40, -20, 3, 30, 75, 84                   # director's time: 1 s of the film to 176 s
BESIDE = {"position": [-118, 14, 898], "target": [-128, 9, 960], "fov": 60}      # a lens before the cabin on the sand
os.environ.setdefault("SECOND_SEA_LIGHTHOUSE", "local-assets/coast.tri")
wide = trailer()


def small(path, width=160):
    shot = json.loads(Path(path).read_text())
    shot["render"].update(width=width, height=width*408//960)
    out = Path("build")/f"pov-{Path(path).stem}.json"
    out.write_text(json.dumps(shot))
    return out


def session(shot, requests):
    lines = subprocess.run(["build/director", shot, "session"], input="".join(json.dumps(r)+"\n" for r in requests),
                           text=True, capture_output=True, check=True).stdout.splitlines()
    rows = [json.loads(line) for line in lines]
    assert len(rows) == len(requests) and not any(isinstance(r, dict) and "error" in r for r in rows), rows
    return rows


shot = small(wide)
everyone = session(shot, [{"op": "povs"}])[0]["povs"]
assert len(everyone) == 13 and everyone[:3] == ["wide", "jack", "follow"]

asks = [{"op": "sample", "time": t, "pov": who} for t in TIMES for who in everyone]
rows = iter(session(shot, asks))
for t in TIMES:
    seen = [next(rows) for _ in everyone]
    for key in ("vehicle", "world"):
        assert len({json.dumps(s[key]) for s in seen if key in s}) <= 1, (t, key)
    lenses = {json.dumps([s["position"], s["target"]]) for s in seen[3:]}
    assert len(lenses) == 10, (t, "every passenger has a place of their own")

with tempfile.TemporaryDirectory() as folder:
    def picture(k):
        return Path(folder)/f"{k}.ppm"
    # The free lens after each change of the eyes, with a picture through those eyes in between.
    asks = []
    for k, who in enumerate(everyone):
        asks += [{"op": "pov", "pov": who}, {"op": "preview", "time": -20, "output": str(picture(who))},
                 {"op": "preview", "time": -20, "camera": BESIDE, "output": str(picture(f"beside-{k}"))}]
    session(shot, asks)
    assert len({picture(f"beside-{k}").read_bytes() for k in range(len(everyone))}) == 1, "the world changed with the eyes"
    assert len({picture(who).read_bytes() for who in everyone}) == len(everyone), "two of them see the same"

    # And the same as a cut: from frame to frame the eyes of the one who is next.
    cues = [(0, "jack"), (2, "capri"), (30, "gown"), (72, "shirtwaist"), (95, "follow"), (97, "suit")]
    cut = small(trailer(povs=cues))
    frames = (0, "jack"), (47, "jack"), (48, "capri"), (720, "gown"), (72*24, "shirtwaist"), (95*24+12, "follow"), (97*24, "suit")
    def drawn(frame):
        return subprocess.run(["build/director", cut, "raw", str(frame-1596), str(frame-1595), "160"], capture_output=True, check=True,
                              env=dict(os.environ, OMP_NUM_THREADS="1")).stdout
    with ThreadPoolExecutor(4) as pool:
        cuts = list(pool.map(drawn, [frame for frame, _ in frames]))
    session(shot, [{"op": "preview", "time": (frame-2208)/24, "pov": who, "output": str(picture(frame))} for frame, who in frames])
    for (frame, who), raw in zip(frames, cuts):
        assert picture(frame).read_bytes().split(b"255\n", 1)[1] == raw, (frame, who)

print(f"{len(everyone)} pairs of eyes at {len(TIMES)} moments: one world, one free picture, and a cut that goes from one to the next")
