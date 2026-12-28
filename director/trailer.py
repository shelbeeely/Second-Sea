"""Bind the outside cameras to the same ride used by the passenger preview: `film` from afar, `follow` close behind."""
import json
import os
from pathlib import Path

def trailer(source=Path("shots/arrival.json"), output=None, view="film"):
    output = output or Path("build") / {"film": "trailer.json", "follow": "follow.json"}[view]
    shot = json.loads(source.read_text())
    production = shot["production"]
    production["ride"]["view"] = view
    production["intoCityObj"] = os.path.relpath(source.parent / production["intoCityObj"], output.parent)
    output.parent.mkdir(parents=True, exist_ok=True)
    text = json.dumps(shot, indent=2) + "\n"
    if not output.exists() or output.read_text() != text:       # leave its date alone
        output.write_text(text)
    return output

if __name__ == "__main__":
    trailer()
    trailer(view="follow")
