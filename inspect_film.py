"""Assemble a local, self-contained source inspector for the finished MP4."""
import json
from pathlib import Path
import subprocess

import film


def build(manifest=None):
    film.run("make", "-s", film.RENDERER)
    lines = subprocess.check_output([film.RENDERER, "--timeline"], text=True).splitlines()
    frames = [json.loads(row) for row in lines]
    assert len(frames) == film.FRAMES
    cues = film.BUILD / "score.json"
    if not cues.exists():
        film.bake()
    events = json.loads(cues.read_text())
    sources = {str(p): p.read_text() for p in sorted(Path("src").glob("*"))}
    for name in ["score.py", "physics.py", "buoy.py", "splash.py", "film.py"]:
        sources[name] = Path(name).read_text()
    baseline = manifest or Path("review/reference.frames")
    data = {"frames": frames, "events": events, "sources": sources,
            "hashes": film.frame_hashes(baseline) if baseline.exists() else {}}
    payload = json.dumps(data, ensure_ascii=True, separators=(",", ":")).replace("<", "\\u003c")
    html = Path("inspector.html.in").read_text()
    if manifest:
        html = html.replace("Reference RGB", "Rendered RGB")
    html = html.replace("/*BUNDLE*/null", payload)
    # The bold line of the disclaimer goes at the foot of the page.
    notice = Path("DISCLAIMER.md").read_text().split("**")[1]
    html = html.replace("</main>", f"</main><footer><p>{notice} Free, and not for sale or monetization.</p></footer>", 1)
    target = film.BUILD / "Frame-Inspector.html"
    target.write_text(html)
    print(target)


if __name__ == "__main__":
    build()
