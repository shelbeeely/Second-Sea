"""Check the cabin round the window and its temporary session override after make director bake."""
import json
from pathlib import Path
import subprocess
import numpy as np
from tempfile import TemporaryDirectory

source = Path("shots/arrival.json")
config = json.loads(source.read_text())
prod = config["production"]
assert prod["ride"]["port"] is True
prod["intoCityObj"] = str((source.parent / prod["intoCityObj"]).resolve())
prod.update(citySamples=1, reflectionSamples=0)
config["render"].update(width=320, height=136)
with TemporaryDirectory() as folder:
    scene = Path(folder) / "scene.json"
    scene.write_text(json.dumps(config))
    outputs = [Path(folder) / f"{i}.ppm" for i in range(3)]
    requests = [dict(op="preview", time=47, output=str(p)) for p in outputs]
    requests[0]["port"] = requests[2]["port"] = False
    subprocess.run(["build/director", scene, "session"], check=True, stdout=subprocess.PIPE,
                   input="".join(json.dumps(r)+"\n" for r in requests), text=True)
    full, rim, again = [p.read_bytes().split(b"\n", 3)[3] for p in outputs]
    assert len(full) == len(rim) == 320*136*3 and full == again
    def strip(frame, start, end, rows=range(136)):
        return b"".join(frame[(y*320+start)*3:(y*320+end)*3] for y in rows)
    # Through the glass the same view, graded. The cabin must not cover any of it.
    a, b = (np.frombuffer(strip(f, 136, 184, range(20, 110)), np.uint8).astype(float) for f in (full, rim))
    assert np.corrcoef(a, b)[0, 1] > .97, np.corrcoef(a, b)[0, 1]
    for x in (0, 288):
        assert sum(strip(full, x, x+32)) > sum(strip(rim, x, x+32))
print("Full passenger frame restored, the view clear in the middle and the cabin dark on both sides")
