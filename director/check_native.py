"""Smoke-test the production clock after make director bake and director/trailer.py."""
import subprocess as sp
from pathlib import Path

stride = 160 * 68 * 3

def render(shot, first, count, mode="raw60"):
    data = sp.check_output(["build/director", shot, mode, str(first), str(first+count), "160"])
    assert len(data) == count * stride
    return [data[i:i+stride] for i in range(0, len(data), stride)]

wide = Path("build/trailer.json")
for shot, tick in [(wide, 120), (wide, 1000), (wide, 4050), ("shots/arrival.json", 4050), (wide, 6240)]:
    frames = render(shot, tick, 5)
    assert len(set(frames)) == 5, (shot, tick, "held pictures")
    assert frames[2:] == render(shot, tick+2, 3), (shot, tick, "part boundary")
    print(shot, tick, "five distinct renders, split matches", flush=True)
assert render(wide, 120, 1) == render(wide, 48, 1, "raw")
for tick in (1530, 5868, 6678):
    render(wide, tick-2, 2 if tick==6678 else 4)
print("Native clock, both splices and last frame passed")
