"""Bind the original film camera to the same ride used by the passenger preview."""
import json
import os
from pathlib import Path

def trailer(source=Path("shots/arrival.json"), output=Path("build/trailer.json")):
    shot = json.loads(source.read_text())
    production = shot["production"]
    production["ride"]["view"] = "film"
    production["intoCityObj"] = os.path.relpath(source.parent / production["intoCityObj"], output.parent)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(shot, indent=2) + "\n")
    return output

if __name__ == "__main__":
    trailer()
