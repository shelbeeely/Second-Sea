"""Exercise print loading, fallback and repeatable bubbles after make director bake."""
from pathlib import Path
import json
import subprocess
from tempfile import TemporaryDirectory

shot = json.loads(Path("shots/arrival.json").read_text())
shot["render"].update(width=240, height=102)
prod = shot["production"]
prod.update(citySamples=1, reflectionSamples=0, facadeScale=0)
prod.pop("intoCityObj", None)
with TemporaryDirectory() as tmp:
    root = Path(tmp)
    spec = root/"shot.json"
    art = root/"test.rgb"
    prod["dockPoster"] = str(art)
    def frames(power, kind):
        prod["ride"]["district"]["dockBubbles"] = power
        spec.write_text(json.dumps(shot))
        requests = [dict(op="preview", time=t, output=str(root/f"{i}.ppm"))
                    for i,t in enumerate((60, 68, 68))]
        rows = subprocess.check_output(["build/director", spec, "session"], text=True,
            input="".join(json.dumps(r)+"\n" for r in requests)).splitlines()
        assert len(rows)==3 and all(json.loads(r)["dockPoster"]==kind for r in rows)
        early, late, repeat = [Path(r["output"]).read_bytes() for r in requests]
        assert late == repeat
        return early, late

    fallback = frames(0, "procedural")
    art.write_bytes(bytes([180, 25, 5])*768*1024)
    plain = frames(0, "local")
    bubbles = frames(1, "local")
    assert plain[1] != fallback[1]
    assert plain[0] == bubbles[0] and plain[1] != bubbles[1]
    art.write_bytes(b"short")
    bad = subprocess.run(["build/director",spec,"sample","68"], capture_output=True)
    assert bad.returncode and b"RGB24" in bad.stderr
print("Dock artwork, missing and malformed files, and repeatable bubble timing passed")
