"""One Rapture: the three cameras are three places in one world. See docs/ONE_RAPTURE.md.
Run with python3 director/check_world.py after make director."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import json
import os
import subprocess as sp
import sys
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import film
from trailer import trailer

wide = trailer()
films = {"jack": Path("shots/arrival.json"), "wide": wide, "follow": wide.with_name("follow.json")}
specs = {name: json.loads(path.read_text()) for name, path in films.items()}
for spec in specs.values():
    spec["production"]["ride"].pop("view", None)
    for key in ("render", "production"):                       # paths are written from where the file lies
        spec[key] = {k: v for k, v in spec[key].items() if not isinstance(v, str)}
assert specs["jack"]["production"]["ride"] == specs["wide"]["production"]["ride"] == specs["follow"]["production"]["ride"]


def session(path, asks, env=None):
    return sp.run(["build/director", path, "session"], input="".join(json.dumps(a)+"\n" for a in asks).encode(),
                  stdout=sp.PIPE, stderr=sp.PIPE, check=True, env=env).stdout


# The craft is one craft, on one way, at one time.
times = [i/4 for i in range(-4*71, 4*86)]
poses = {name: [json.loads(line) for line in session(path, [dict(op="sample", time=t) for t in times]).splitlines()]
         for name, path in films.items()}
for t, jack, *others in zip(times, *poses.values()):
    for other in others:
        assert (jack["vehicle"], jack["sourceFrame"]) == (other["vehicle"], other["sourceFrame"]), t

# And so is all the rest: a free lens put in one place sees the very same picture in each of the films. By the
# shaft, before the squid, over the streets with the whales, at the arches, the port, the tunnel as it is struck, and at the end.
look = lambda t, eye, aim, fov=60: dict(op="raw", time=t, camera=dict(position=eye, target=aim, fov=fov))
places = [look(-62, [-900, 700, -500], [-590, 600, -690]), look(-20, [-60, 640, 330], [-168, 590, 97]),
          look(12.8, [330, 470, 330], [212, 428, 178]), look(30, [300, 460, 300], [0, 350, -300]),
          look(46, [-40, 420, 60], [-184, 319, -144]), look(58.5, [-120, 380, -250], [-190, 320, -600]),
          look(70, [-215, 277, -408], [-178, 284, -643]), look(79.2, [240, 110, -400], [230, 50, -520]),
          look(77, [203, 123, -496], [230, 50, -520]), look(85, [203, 123, -496], [309, 44, -690])]


# A small picture tells as much, for not one value may differ.
draft = dict(os.environ, SECOND_SEA_PREVIEW="draft")


def views(path):
    return [np.frombuffer(session(path, [place], draft), np.uint8) for place in places]


with ThreadPoolExecutor(3) as pool:
    seen = dict(zip(films, pool.map(views, films.values())))
for place, jack, *others in zip(places, *seen.values()):
    assert jack.size > 1000 and jack.max() > 20, place["time"]
    for name, other in zip(list(films)[1:], others):
        assert (jack == other).all(), (place["time"], name, float(abs(jack.astype(int)-other).mean()))
print(f"One Rapture: one way for the craft at {len(times)} times, and {len(places)} free views the same to the last bit in all three films")
