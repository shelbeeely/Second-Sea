"""A part of a picture of the ride, drawn closely, shows the same place as the whole of it."""
import subprocess as sp
from concurrent.futures import ThreadPoolExecutor

import numpy as np

SCENE = "build/trailer.json"


def draw(frame, width, *part):
    raw = sp.check_output(["build/director", SCENE, "raw", str(frame), str(frame+1), str(width), *part], stderr=sp.DEVNULL)
    return np.frombuffer(raw, np.uint8).reshape(-1, width, 3).astype(float)


# The split picture with the mother whale across it, and the walls by the tunnel.
SHOTS = (1900, 1280, 560), (2640, 560, 560)
with ThreadPoolExecutor(2) as pool:
    wholes = [pool.submit(draw, f, 480) for f, _, _ in SHOTS]
    parts = [pool.submit(draw, f, 160, f"{x}:{y}:3") for f, x, y in SHOTS]
    for (frame, x, y), whole, part in zip(SHOTS, wholes, parts):
        part, left, top = part.result(), x//4-80, y//4-34
        same = whole.result()[top:top+68, left:left+160]
        apart, light = np.abs(part-same).mean(), np.abs((part-same).mean((0, 1))).max()
        alike = np.corrcoef(part.ravel(), same.ravel())[0, 1]
        print(f"{frame}: apart {apart:.2f}, light {light:.2f}, alike {alike:.3f}")
        assert apart < 6 and light < 3 and alike > .95, frame
for wrong in ("960:408", "960:408:1", "960:408:65", "960:408:4x"):
    done = sp.run(["build/director", SCENE, "raw", "1900", "1901", "160", wrong], capture_output=True)
    assert done.returncode and not done.stdout, wrong
print("A part of the ride is cut from the whole.")
