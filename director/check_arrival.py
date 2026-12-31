"""The ride as the film has it and as a passenger sees it. Requires make director bake."""
from pathlib import Path
import json
import os
import subprocess as sp
import numpy as np
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import film

shot = Path("shots/arrival.json")
config = json.loads(shot.read_text())
start, count = film.ride_edit(config)
resume = start + count
lead = config["production"]["ride"]["boarding"]["duration"] * film.FPS
assert (start, count, resume, lead+count) == (612, 1735, 2347, 3439)

from trailer import trailer
observer = trailer()

def raw(a, b, camera=shot):
    return sp.check_output(["build/director", camera, "raw", str(a), str(b), "160"])

stride = 160 * 68 * 3
for camera in (shot, observer):
    assert len(raw(start-lead, start-lead+1, camera)) == stride
    assert len(raw(start-1, start+1, camera)) == 2*stride
    assert len(raw(resume-1, resume, camera)) == stride
# The canvas hangs still over the change from the slides to the city, and the ride goes out in the dark.
canvas = [np.frombuffer(raw(i, i+1), np.uint8).astype(int) for i in (start-1, start)]
assert max(canvas[0].max(), canvas[1].max()) < 70 and abs(canvas[0]-canvas[1]).mean() < 2
assert max(raw(resume-1, resume)) < 50

tail = config["production"]["ride"]["ascent"]["seconds"] * film.FPS
assert tail == 336
times = [i / 24 for i in range(-lead, count+tail)]
reqs = "".join(json.dumps(dict(op="sample", time=t))+"\n" for t in times)
lines = sp.check_output(["build/director", shot, "session"], text=True, input=reqs)
poses = [json.loads(line) for line in lines.splitlines()]
assert len(poses) == lead+count+tail
heights = [p["vehicle"]["position"][1] for p in poses[-tail:]]
assert heights == sorted(heights)
assert abs(heights[-1]-heights[0]-config["production"]["ride"]["ascent"]["height"]) < .001
clock = [p["sourceFrame"] for p in poses]
assert clock[lead] == start and max(clock) <= 1187 and clock == sorted(clock)
assert poses[lead+56*24]["sourceFrame"] == 971
assert poses[lead+3*24]["shutter"] < 1 and poses[lead+40*24]["shutter"] == 1
assert poses[lead+68*24]["position"] != poses[lead+66*24]["position"]
print("Arrival camera and native splices passed")

observed = sp.check_output(["build/director", observer, "session"], text=True, input=reqs)
views = [json.loads(line) for line in observed.splitlines()]
assert len(views) == len(poses)
# Both end on the tail of DF-0301. Once he has docked, Jack sees it strike from within the tunnel. He sees its last place through the glass of the next one.
strike, rest = config["production"]["ride"]["flight"]["views"]
joins = strike["from"]
# It is at the Welcome Center before anybody sees the tunnel, and the tail strikes after that (owner, 2026-12-31).
lift = config["production"]["ride"]["ascent"]
docks = next(i for i, y in enumerate(p["vehicle"]["position"][1] for p in poses) if i > lead+count and abs(y-poses[-1]["vehicle"]["position"][1]) < .01)
assert (docks-lead)/film.FPS <= joins and config["production"]["ride"]["flight"]["strikes"] >= (docks-lead)/film.FPS+2, "the tail strikes before the bathysphere is there"
for i, (port, wide) in enumerate(zip(poses, views)):
    outside = (i-lead)/film.FPS >= joins
    assert port["view"] == ("exterior" if outside else "passenger") and wide["view"] == ("film" if i < lead+count else "exterior")
    assert port["vehicle"] == wide["vehicle"]
    assert port["world"] == wide["world"]
    if outside:
        eyes = np.array((rest if (i-lead)/film.FPS >= rest["from"] else strike)["jack"]["eye"])
        # The lens is on the bone of his head (owner, 2026-12-29): it goes where he bends, at most 20 cm from where he stands.
        assert (eyes.min(0)-2 <= port["position"]).all() and (port["position"] <= eyes.max(0)+2).all()
        assert wide["position"] != port["position"]
    else:
        assert port["position"] == port["vehicle"]["position"]
        assert port["target"] == port["vehicle"]["target"]
        assert wide["position"] != port["position"]
    assert wide["sourceFrame"] == port["sourceFrame"]
assert sp.check_output(["build/director", observer, "raw", "924", "925", "160"]) != raw(924,925)
struck = np.array([p["position"] for i, p in enumerate(poses) if joins <= (i-lead)/film.FPS < rest["from"]])
assert (np.ptp(struck, axis=0) > .3).all(), "his head does not move when the tail strikes"
print("Original film camera and passenger POV share the story and the lift")

# Things go on off camera. Were the film longer, the tail would lie where it came to rest and nowhere else (owner, 2026-12-31).
longer = json.loads(observer.read_text())
longer["production"]["ride"]["ascent"]["seconds"] = 60
longer["render"].update(width=320, height=136)
place = Path("build/longer.json")
place.write_text(json.dumps(longer))
over = dict(position=[352, 150, -616], target=[352, 20, -700], fov=40)                   # down on its last place, and on the bay it broke
above = dict(position=[60, 190, -480], target=[20, 60, -579], fov=40)
def seen(camera, *times):
    asks = "".join(json.dumps(dict(op="raw", time=time, camera=camera))+"\n" for time in times)
    env = dict(os.environ, SECOND_SEA_PREVIEW="draft")
    told, w, h, frames = sp.check_output(["build/director", place, "session"], input=asks.encode(), env=env), 320, 136, []
    for _ in times:                                                                     # a picture, and a line about it
        frames.append(np.frombuffer(told, np.uint8, w*h*3).reshape(h//8, 8, w//8, 8, 3).mean((1, 3)))
        told = told[told.index(b"\n", w*h*3)+1:]
    return frames
off = lambda a, b: np.percentile(abs(a-b).max(-1), 90)
before, lies, *after = seen(over, 70, 89, 100, 130)
assert off(before, lies) > 25, "that is not where it lies"
assert max(off(lies, one) for one in after) < 8, "the tail does not stay where it came to rest"
struck, *after = seen(above, 80.5, 89, 130)
assert min(off(struck, one) for one in after) > 25 and off(*after) < 8, "the tail is on the tunnel again"
place.unlink()
print("In a film 46 seconds longer the tail stays where it came to rest")

# The bathysphere is the same for every camera: it makes haste over the open water, takes its time over the city,
# looks where it is going, and clears every tower by more than its hull.
way = config["production"]["ride"]["film"]
place, ahead = (np.array([w["vehicle"][k] for w in views[:lead+count]]) for k in ("position", "target"))
t = np.arange(-lead, count) / film.FPS
step = np.diff(place, axis=0) * film.FPS
speed = np.linalg.norm(step, axis=1)
under_way = (t[:-1] > way["leaves"]+3) & (t[:-1] < way["arrives"]-3)
eases, settles, slower = way["slows"]
for one in (under_way & (t[:-1] < eases), under_way & (t[:-1] > settles)):
    assert speed[one].min() > .9*np.median(speed[one]) and speed[one].max() < 1.1*np.median(speed[one])
assert np.diff(speed[(t[:-1] > eases) & (t[:-1] < settles)])[::6].max() < .5             # it slows and never leaps ahead
bow = (ahead - place)[:-1]
bow /= np.linalg.norm(bow, axis=1)[:, None]
flat = lambda v: v[:, [0, 2]] / np.maximum(np.linalg.norm(v[:, [0, 2]], axis=1), 1e-6)[:, None]
off = np.degrees(np.arccos(np.clip((flat(bow) * flat(step)).sum(1), -1, 1)))
assert off[under_way].max() < 25, off[under_way].max()
camera = dict(position=[-200, 900, 900], target=[0, 300, 0], fov=60)
near = place[(t > way["leaves"]) & (t < way["arrives"]-6)][::6]
told = sp.check_output(["build/director", observer, "session"], text=True, input=json.dumps(
    dict(op="pick", x=100, y=50, time=-70, camera=camera, around=near.tolist()))+"\n")
room = np.linalg.norm(np.array(json.loads(told)["room"]), axis=1).min()
assert room > 28, room
print(f"In the film it goes at {np.median(speed)/10:.1f} m/s, looks within {off[under_way].max():.0f} degrees of its way and keeps {room/10:.1f} m of water round its middle")
