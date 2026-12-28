"""Sample the approach at 120 Hz against the procedural station triangles."""
import json
import math
from pathlib import Path
import subprocess

shot = Path("shots/arrival.json")
config = json.loads(shot.read_text())
end = (math.ceil(config["keys"][-1]["time"] * 24) + config["production"]["ride"]["ascent"]["seconds"] * 24) * 5
ticks = range(51*120, end)
requests = "".join(json.dumps(dict(op="sample", time=i/120))+"\n" for i in ticks)
rows = subprocess.check_output(["build/director", shot, "session"], text=True, input=requests)
points = [json.loads(line)["vehicle"]["position"] for line in rows.splitlines()]
assert len(points) == len(ticks) > 0
subprocess.run(["build/descent", "station"], check=True, text=True,
               input="".join(" ".join(map(str, p))+"\n" for p in points))

# The gameplay still looks through the collar at 64 s and enters by 66 s.
# Entrance::RIM + Dive::CITY and the unnormalized Entrance::ahead() axis.
rim = (-178, 287, -643)
axis = (-259, 525, 2468)
depth = [sum((v-c)*d for v,c,d in zip(p,rim,axis)) for p in points]
approach = depth[ticks.index(60*120):ticks.index(68*120)+1]
assert all(a > b for a,b in zip(approach, approach[1:])), "reversal during docking"
crossing = next(t for t,d in zip(ticks,depth) if d <= 0)/120
assert 64 < crossing < 66, f"collar crossing outside gameplay interval at {crossing:.3f}s"
print(f"Collar crossing at {crossing:.3f}s")
