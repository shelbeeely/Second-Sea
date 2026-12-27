"""Sample the approach at 120 Hz against the procedural station triangles."""
import json
from pathlib import Path
import subprocess

shot = Path("shots/arrival.json")
config = json.loads(shot.read_text())
ticks = range(51*120, int(config["keys"][-1]["time"]*120)+1)
requests = "".join(json.dumps(dict(op="sample", time=i/120))+"\n" for i in ticks)
rows = subprocess.check_output(["build/director", shot, "session"], text=True, input=requests)
points = [json.loads(line)["vehicle"]["position"] for line in rows.splitlines()]
assert len(points) == len(ticks) > 0
subprocess.run(["build/descent", "station"], check=True, text=True,
               input="".join(" ".join(map(str, p))+"\n" for p in points))
