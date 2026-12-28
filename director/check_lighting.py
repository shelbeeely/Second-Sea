"""Render the same vehicle poses under independent light cues. Requires make director bake."""
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

source = Path("shots/arrival.json")
config = json.loads(source.read_text())
config["render"].update(width=240, height=102)
prod = config["production"]
prod.update(citySamples=1, reflectionSamples=0)
prod["intoCityObj"] = str((source.parent / prod["intoCityObj"]).resolve())
lights = prod["ride"]["district"]
times = [22.7, 34, 53, 60.4, 65]

def render(folder, start, end, statue):
    lights.update(stationStart=start, stationFull=end, statueLight=statue)
    scene = folder / "shot.json"
    scene.write_text(json.dumps(config))
    paths = [folder / f"cue{i}.ppm" for i in range(len(times))]
    for path in paths:
        path.unlink(missing_ok=True)
    requests = "".join(json.dumps(dict(op="preview", time=t, output=str(path)))+"\n"
                       for t,path in zip(times,paths))
    output = subprocess.check_output(["build/director", scene, "session"], text=True, input=requests)
    assert all(json.loads(row).get("renderer") == "production" for row in output.splitlines())
    frames = [p.read_bytes().split(b"\n", 3)[3] for p in paths]
    assert all(len(frame) == 240*102*3 for frame in frames)
    return frames

with TemporaryDirectory() as tmp:
    folder = Path(tmp)
    key = lights["statueLight"]
    normal = render(folder, 51, 55, key)
    on = render(folder, 0, 1, key)
    off = render(folder, 69, 70, key)
    assert normal[1] == off[1] != on[1], "arcade spill"
    assert normal[2] != off[2] and normal[2] != on[2], "missing ramp"
    assert normal[3] == on[3] != off[3], "station not fully lit"
    assert normal[0] != render(folder, 51, 55, 0)[0], "statue light had no effect"
    gallery = lights["galleryLight"]
    lights["galleryLight"] = 0
    assert sum(render(folder, 51, 55, key)[1]) < sum(normal[1]), "gallery light had no effect"
    lights["galleryLight"] = gallery
    lights["dockLight"] = 0
    dim = render(folder, 51, 55, key)
    assert dim[0] == normal[0] and sum(dim[4]) < sum(normal[4]), "dock pool"
    print("Dock pool, statue lighting and station off, ramp and fully lit comparisons passed")
