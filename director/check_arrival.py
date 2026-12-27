"""Verify the long edit including both splices. Requires make director bake."""
from pathlib import Path
import json
import subprocess as sp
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
assert max(raw(start, start+1)) < 50 and max(raw(resume-1, resume)) < 50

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
graph = film.score_graph(resume-2, resume+2, (start, count)).replace("[1:a]", "[0:a]")
sound = sp.check_output(["ffmpeg", "-v", "error", "-i", "build/score.wav",
                         "-filter_complex", graph, "-map", "[a]", "-f", "s16le", "-"])
assert len(sound) == 4 * 2000 * 2 * 2
print("Arrival camera, native splices and stereo sample count passed")

observed = sp.check_output(["build/director", observer, "session"], text=True, input=reqs)
views = [json.loads(line) for line in observed.splitlines()]
assert len(views) == len(poses)
for i, (port, wide) in enumerate(zip(poses, views)):
    assert port["view"] == "passenger" and wide["view"] == ("film" if i < lead+count else "exterior")
    assert port["vehicle"] == wide["vehicle"]
    assert port["position"] == port["vehicle"]["position"]
    assert port["target"] == port["vehicle"]["target"]
    assert wide["position"] != port["position"]
    assert wide["sourceFrame"] == port["sourceFrame"]
assert sp.check_output(["build/director", observer, "raw", "924", "925", "160"]) != raw(924,925)
print("Original film camera and passenger POV share all 3775 vehicle poses")
