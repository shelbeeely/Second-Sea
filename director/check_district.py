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
bays = max(4, math.floor((end-x)/(19 if district.get("reveal") else 32)+.5))
step = (end-x)/bays
arcade = [[(x-3,end+3),(y-15,y+26),(z-13,z+13)]]
for i in range(bays+1):
    if (i%4 == 0 or i == bays) and abs(i-bays/2)>2:
        mid = x+i*step
        arcade.append([(mid-step-3,mid+step+3),(y-49,y-9),(z-3,z+3)])
if district.get("reveal"):
    center=(x+end)/2
    for side in (-1,1):
        for k in range(20):
            t0, t1 = k/20, (k+1)/20
            left, right = sorted(center+side*(52+88*t) for t in (t0,t1))
            arcade.append([(left-4,right+4),(y-15-64*t1*t1,y-6),(z-13,z+13)])

clearance("Arcade", arcade)
towers = []
for t in district["towers"]:
    x,y,z = t["base"]
    radius = 1.2*t["halfWidth"]
    towers.append([(x-radius,x+radius),(y,y+t["height"]+radius),(z-radius,z+radius)])
clearance("Towers", towers)
if district.get("reveal"):
    clearance("Rock", [[(7,239),(418,664),(451,646)]])
    clearance("Approach fascia", [[(-190,-132),(392,428),(-307,-291)]])
    # Project the rolled panel and include the two steel stays to the backing.
    yaw = math.radians(district.get("collectionYaw", 48))
    c, s = math.cos(yaw), math.sin(yaw)
    corners = [(-315+c*u+s*w, -283-s*u+c*w) for u in (-28,28) for w in (-5,1)]
    def extent(values):
        return min(values), max(values)
    clearance("Fine art", [[extent([x for x,_ in corners]), (336,384),
                             extent([z for _,z in corners])],
                            [(-342,-264),(353,367),(-352,-263)]])
    clearance("Theater", [[(-246,-93),(-70,325),(-318,-300)],
                          [(-166,-93),(324,485),(-335,-303)],
                          [(-314,-244),(-70,412),(-359,-343)]])

# Project the hull into each span's local coordinates. The bounding prisms
# include the under-deck braces or the full sag of a service tube.
nodes = district["towers"]
neighbors = [set() for _ in nodes]
closest = math.inf
for link in district["links"]:
    i, j = link["from"], link["to"]
    assert 0 <= i < len(nodes) and 0 <= j < len(nodes) and i != j
    assert j not in neighbors[i], "duplicate connection"
    neighbors[i].add(j)
    neighbors[j].add(i)
    ax, _, az = nodes[i]["base"]
    bx, _, bz = nodes[j]["base"]
    span = math.hypot(bx-ax, bz-az)
    ux, uz = (bx-ax)/span, (bz-az)/span
    y = link["elevation"]
    low = -span*.035-10 if link["service"] else -49
    for frame, (px, py, pz) in enumerate(points):
        along = (px-ax)*ux + (pz-az)*uz
        across = (px-ax)*uz - (pz-az)*ux
        gap = math.hypot(max(0, -4-along, along-span-4),
                         max(0, low+y-py, py-y-18), max(0, abs(across)-14)) - hull
        if gap < closest:
            closest, pair, at = gap, (i, j), frame
assert closest > 0, (pair, at, closest)
seen = {0}
pending = [0]
while pending:
    new = neighbors[pending.pop()] - seen
    pending.extend(new)
    seen.update(new)
assert len(seen) == len(nodes), "unreachable district tower"
print(f"{len(seen)} connected towers, {len(district['links'])} links, minimum hull gap "
      f"{closest/10:.2f} m at {at/config['fps']:.3f} s on {pair}")

# Rounded out from Sights::neon mesh bounds. Keep legacy leg depths for unmounted shots.
bounds = [(35, 131, 374), (106, 63, 345), (86, 97, 250), (128, 75, 392)]
if ride.get("theater"):
    bounds[1] = (55, 137, 345)
    bounds[3] = (79, 46, 392)
for name, origin, yaw, (width, top, legs) in zip(
        ("Finley", "Bella Mia's", "Sir Prize", "Fleet Hall"),
        ride["signs"], ride.get("signYaw", [0]*4), bounds):
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    bottom = ride.get("signBaseY", origin[1]-legs-5) - origin[1]
    rear = -36 if ride.get("theater") and name == "Bella Mia's" else -25
    left = -129 if ride.get("theater") and name == "Fleet Hall" else -width
    def sign_gap(point):
        x, y, z = (v-o for v, o in zip(point, origin))
        u, w = c*x-s*z, s*x+c*z
        return math.hypot(max(0, left-u, u-width), max(0, y-top, bottom-y),
                          max(0, rear-w, w-4))-hull
    gap = min(map(sign_gap, points))
    print(f"{name} sign envelope gap {gap/10:.2f} m")
    assert gap > 0, name
