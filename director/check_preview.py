"""Run after make director bake. Compare isolated preview settings with a delivery tick."""
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

director = ["build/director", "shots/arrival.json"]
normal = os.environ.copy()
for key in ("SECOND_SEA_PREVIEW", "SECOND_SEA_HIDE_SIGNS"):
    normal.pop(key, None)
preview = dict(normal, SECOND_SEA_PREVIEW="geometry", SECOND_SEA_HIDE_SIGNS="1")
with TemporaryDirectory() as folder:
    def frame(env, width, height):
        path = Path(folder)/"image.ppm"
        path.unlink(missing_ok=True)
        request = json.dumps(dict(op="preview", time=54, output=str(path)))
        result = subprocess.check_output([*director, "session"], env=env, input=request+"\n", text=True)
        expected = "geometry" if env["SECOND_SEA_PREVIEW"] == "geometry" else "production"
        assert json.loads(result)["renderer"] == expected
        magic, size, peak, data = path.read_bytes().split(b"\n", 3)
        assert (magic, size, peak) == (b"P6", f"{width} {height}".encode(), b"255")
        assert len(data) == width*height*3 and len(set(data)) > 32
        return data

    hidden = frame(preview, 160, 68)
    assert hidden != frame(dict(preview, SECOND_SEA_HIDE_SIGNS="0"), 160, 68)
    frame(dict(preview, SECOND_SEA_PREVIEW="draft"), 320, 136)
    raw = [*director, "raw", "1908", "1909", "160"]
    source = subprocess.check_output(raw, env=normal)
    assert len(source) == 160*68*3 and source == subprocess.check_output(raw, env=preview)
print("Preview modes, sign visibility and delivery isolation passed")
