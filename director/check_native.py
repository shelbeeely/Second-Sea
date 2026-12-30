"""Smoke-test the production clock after make director bake and director/trailer.py."""
import json
import tempfile
import subprocess as sp
from pathlib import Path

stride = 160 * 68 * 3

def render(shot, first, count, mode="raw60"):
    data = sp.check_output(["build/director", shot, mode, str(first), str(first+count), "160"])
    assert len(data) == count * stride
    return [data[i:i+stride] for i in range(0, len(data), stride)]

wide = Path("build/trailer.json")
for shot, tick in [(wide, 120), (wide, 1000), (wide, 4050), (wide, -3600), ("shots/arrival.json", 4050), (wide, -2400)]:
    frames = render(shot, tick, 5)
    assert len(set(frames)) == 5, (shot, tick, "held pictures")
    assert frames[2:] == render(shot, tick+2, 3), (shot, tick, "part boundary")
    print(shot, tick, "five distinct renders, split matches", flush=True)
assert render(wide, 120, 1) == render(wide, 48, 1, "raw")
for tick in (1530, 5868, 6708):
    render(wide, tick-2, 2 if tick==6708 else 4)
print("Native clock, both splices and last frame passed")

# Passenger boarding starts 71 seconds before the first city frame.
passenger = "shots/arrival.json"
for first in (-2730, -2400, -1200):
    frames = render(passenger, first, 5)
    assert len(set(frames)) == 5
    assert frames[2:] == render(passenger, first+2, 3)
# The exterior opens on a held dark frame. Verify both sides by timestamp.
join = render(passenger, 1528, 5)
assert join[:2] == render(passenger, 1528, 2)
assert join[2:] == render(passenger, 1530, 3)
assert join[1] != join[2]
vfr = sp.check_output(["build/director", passenger, "rawvfr", "3055", "3065", "160", "[3055,3060]"])
assert len(vfr)==2*stride and vfr[:stride] == render(passenger, 611, 1, "raw")[0]
print("Passenger boarding, closed shaft, projection and city splice passed")

# One swim, seen by each camera from its own place. The cabin clock starts at boarding.
follow = "build/follow.json"
assert render(passenger, -1596, 1, "raw") == render(wide, -1596, 1, "raw")
# In the burning water the wide view is behind him too, so two of them share it. Before that, up to frame 144, it shows both worlds at once.
for first, views in ((-1546, 3), (-1402, 2), (-1300, 3), (-1093, 3)):
    assert len({render(shot, first, 1, "raw")[0] for shot in (wide, passenger, follow)}) == views, first
with tempfile.TemporaryDirectory() as tmp:
    config = json.loads(Path(passenger).read_text())
    config["render"].update(width=160, height=68)
    spec = Path(tmp)/"test.json"
    spec.write_text(json.dumps(config))
    still = Path(tmp)/"boarding.ppm"
    sp.check_call(["build/director", spec, "preview", still, "-71"], stdout=sp.DEVNULL)
    assert render(passenger, -1092, 1, "raw")[0] == still.read_bytes()[-stride:]
assert render(passenger, 2682, 1, "raw") == render(passenger, -1596, 1, "raw")
print("Passenger opening, cabin clock and end fade passed")

# Directors that share a part draw what one alone would: the first and the third frame, and the second.
for shot, first in ((wide, -1300), (passenger, 611), (follow, 900)):
    whole = b"".join(render(shot, first, 3, "raw"))
    shares = [sp.check_output(["build/director", shot, "raw", str(first), str(first+3), "160", str(turn), "2"]) for turn in (0, 1)]
    assert whole == shares[0][:stride]+shares[1]+shares[0][stride:] and len(shares[1]) == stride, first
assert vfr[stride:] == sp.check_output(["build/director", passenger, "rawvfr", "3055", "3065", "160", "[3055,3060]", "1", "2"])
print("Shared frames are the frames of the film")
