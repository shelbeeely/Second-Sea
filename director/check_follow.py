"""The lens that follows the bathysphere, from behind and never from anywhere else: it moves smoothly, touches nothing and never loses sight of the craft.
Run with python3 director/check_follow.py after make director."""
import json
import subprocess as sp
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from director.trailer import trailer

FPS, HULL = 24, 24
shot = trailer(view="follow")
follow = json.loads(shot.read_text())["production"]["ride"]["follow"]


def ask(*requests):
    out = sp.check_output(["build/director", shot, "session"], text=True, input="".join(json.dumps(r)+"\n" for r in requests))
    return [json.loads(line) for line in out.splitlines()]


times = np.arange(round(follow["from"]*FPS), round(follow["to"]*FPS)) / FPS
poses = ask(*(dict(op="sample", time=t) for t in times))
before, after = ask(dict(op="sample", time=times[0]-1/FPS), dict(op="sample", time=times[-1]+1/FPS))
# Before that it is behind the craft in the shaft. Afterwards it stays before the ring, and then behind Jack: never the wide view.
assert {p["view"] for p in poses} == {"exterior"} and (before["view"], after["view"]) == ("shaft", "exterior")
whole = ask(*(dict(op="sample", time=t) for t in np.arange(-71, 86.25, .25)))
assert {p["view"] for p in whole} == {"shaft", "exterior"}
eye, aim = (np.array([p[k] for p in poses]) for k in ("position", "target"))
craft = np.array([p["vehicle"]["position"] for p in poses])
away = np.linalg.norm(eye-craft, axis=1)
look = (aim-eye)/np.linalg.norm(aim-eye, axis=1)[:, None]
turn = np.degrees(np.arccos(np.clip((look[1:]*look[:-1]).sum(1), -1, 1)))*FPS
pace = np.linalg.norm(np.diff(eye, axis=0), axis=1)*FPS/10
to = (craft-eye)/away[:, None]
aside = np.degrees(np.arccos(np.clip((look*to).sum(1), -1, 1)))
camera = dict(position=[-200, 900, 900], target=[0, 300, 0], fov=60)
some = slice(None, None, 6)
told, = ask(dict(op="pick", x=100, y=50, time=-70, camera=camera, around=eye[some].tolist(), toward=craft[some].tolist()))
room = np.linalg.norm(np.array(told["room"]), axis=1)
hidden = times[some][np.array(told["sight"]) < away[some]-1.3*HULL]
# At the ring it lets the craft go in alone. From there on only its own way counts.
near = times < follow["rests"]+.5
print(f"{away[near].min()/10:.1f} to {away[near].max()/10:.1f} m behind it, at most {pace.max():.1f} m/s and {turn.max():.0f} degrees a second, "
      f"{aside[near].max():.0f} degrees off the middle, {room.min()/10:.1f} m of water round the lens at {times[some][room.argmin()]:.1f} s, "
      f"out of sight for {len(hidden)/4:.1f} s {hidden.round(1).tolist()}")
if "-v" in sys.argv:
    print("near:", [(round(float(t), 1), round(float(r), 1)) for t, r in zip(times[some], room) if r < 14])
    print("aside:", [(round(float(t), 1), round(float(r))) for t, r in zip(times[::12], aside[::12]) if r > 16])
    print("turns:", [(round(float(t), 1), round(float(r))) for t, r in zip(times[::12], turn[::12]) if r > 25])
assert away[near].min() > 3*HULL and away[near].max() < 9*HULL
assert pace.max() < 8 and turn.max() < 40 and aside[near].max() < 20
assert abs(np.diff(eye[times > follow["rests"]+4], axis=0)).max() < 1
assert room.min() > 7
assert len(hidden) == 0, hidden

# On 2026-12-28 two frames had a black square: a facet of the squid, seen exactly head-on, was not a number,
# and the glow spread it. In a frame in the middle of the ride nothing is quite black.
for scene, frame in ((shot, 1222), ("shots/arrival.json", 894)):
    raw = sp.check_output(["build/director", scene, "raw", str(frame), str(frame+1), "1280"], stderr=sp.DEVNULL)
    dark = (np.frombuffer(raw, np.uint8).reshape(-1, 1280, 3).max(axis=2) == 0).mean()
    assert dark < .01, (scene, frame, dark)
