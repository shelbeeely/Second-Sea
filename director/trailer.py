"""Bind the outside cameras to the same ride used by the passenger preview: `film` from afar, `follow` close behind.
Or all of them: `povs` says whose eyes these are and from which second of the film on."""
import hashlib
import json
import os
from pathlib import Path

def trailer(source=Path("shots/arrival.json"), output=None, view="film", povs=None):
    name = "cut-" + hashlib.sha256(repr(povs).encode()).hexdigest()[:10] + ".json"
    output = output or Path("build") / (name if povs else {"film": "trailer.json", "follow": "follow.json"}[view])
    shot = json.loads(source.read_text())
    production = shot["production"]
    production["ride"]["view"] = view
    if povs:
        boarding = production["ride"]["boarding"]
        begins = boarding["wideStart"]/24 + boarding["duration"]                   # the director's time is 0 there
        production["ride"]["povs"] = [dict(time=round(at-begins, 6), pov=who) for at, who in povs]
    production["intoCityObj"] = os.path.relpath(source.parent / production["intoCityObj"], output.parent)
    output.parent.mkdir(parents=True, exist_ok=True)
    text = json.dumps(shot, indent=2) + "\n"
    if not output.exists() or output.read_text() != text:       # leave its date alone
        output.write_text(text)
    return output

if __name__ == "__main__":
    trailer()
    trailer(view="follow")
