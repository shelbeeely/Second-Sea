"""Sample the keyed hull against conservative bounds on the new district geometry."""
import json
import math
from pathlib import Path
import subprocess

shot = Path("shots/arrival.json")
config = json.loads(shot.read_text())
ride = config["production"]["ride"]
district = ride["district"]
count = math.ceil(config["keys"][-1]["time"] * config["fps"])
requests = "".join(json.dumps({"op": "sample", "time": i/config["fps"]})+"\n" for i in range(count))
poses = subprocess.check_output(["build/director", shot, "session"], input=requests, text=True)
points = [json.loads(line)["vehicle"]["position"] for line in poses.splitlines()]
assert len(points) == count
a, b = ride["walkway"]
assert a[1:] == b[1:] and a[0] < b[0]
hull = 24  # World::HULL, ten units per metre

def clearance(label, boxes):
    def distance(p, box):
        return math.sqrt(sum(max(lo-v, 0, v-hi)**2 for v, (lo, hi) in zip(p, box)))
    gap, index = min((distance(p, box)-hull, i) for i,p in enumerate(points) for box in boxes)
    print(f"{label} minimum hull gap {gap/10:.2f} m at {index/config['fps']:.3f} s")
    assert gap > 0, label

x,y,z = a
end = b[0]
bays = max(4, math.floor((end-x)/32+.5))
step = (end-x)/bays
arcade = [[(x-3,end+3),(y-15,y+16),(z-13,z+13)]]
for i in range(bays+1):
    if (i%4 == 0 or i == bays) and abs(i-bays/2)>2:
        mid = x+i*step
        arcade.append([(mid-step-3,mid+step+3),(y-49,y-9),(z-3,z+3)])
clearance("Arcade", arcade)
towers = []
for t in district["towers"]:
    x,y,z = t["base"]
    radius = 1.2*t["halfWidth"]
    towers.append([(x-radius,x+radius),(y,y+t["height"]+radius),(z-radius,z+radius)])
clearance("Towers", towers)
