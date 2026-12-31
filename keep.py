"""What has not changed since an earlier film is not drawn again.

Every part of a film comes with the checksum of each of its frames drawn 160 pixels wide. The next film draws all
frames that small, which is some ten minutes on one machine and not a day, and takes over the parts in which every one
is still the same. The camera moves, so what changed anywhere in a shot shows in some small frame of it. A few whole
frames are drawn as well and held against the old ones, for a change that only the full size has.

    python3 keep.py "The Second Sea · jack · fast"      the last run of that name on GitHub that still has parts
    python3 deliver.py fast --plan --keep FOLDER        takes over what it can from that folder and plans the rest
"""
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import urllib.request

import film

WIDTH, WHOLE = 160, 4                   # of the small frames, and how many are drawn in full
QUALITIES = ("fast", "master")          # the parts of the larger ones are too big to be kept for days


def small(cut, first, end):
    """The checksum of each frame, drawn small. One core, because the rest of the machine is at work."""
    size = WIDTH*round(WIDTH*816/1920)*3
    with subprocess.Popen([str(v) for v in cut.raw(first, end, WIDTH)], stdout=subprocess.PIPE,
                          env={**os.environ, "OMP_NUM_THREADS": "1"}) as renderer:
        try:
            for frame in range(first, end):
                picture = renderer.stdout.read(size)
                if len(picture) != size:
                    raise RuntimeError(f"No small picture of frame {frame}")
                yield hashlib.sha256(picture).hexdigest()[:16]
        finally:
            renderer.kill()             # at the first frame that differs nobody wants the rest


def note(cut, quality, first, end):
    return json.dumps({"cut": cut.name, "quality": quality, "first": first, "end": end, "small": [*small(cut, first, end)]})


def keep(cut, quality, folder, parts, draw):
    """Move the parts that still hold from `folder` to `parts`. `draw(first, end, folder)` draws in full."""
    old = []
    for path in sorted(Path(folder).glob("*.small")):
        part = json.loads(path.read_text())
        if (part["cut"], part["quality"]) == (cut.name, quality) and path.with_suffix(".mkv").exists():
            old.append((part["first"], part["end"], part["small"], path))

    def holds(part):
        first, end, then, _ = part
        return len(then) == end-first and all(a == b for a, b in zip(then, small(cut, first, end)))

    with ThreadPoolExecutor(os.cpu_count()) as pool:
        held = [part for part, same in zip(old, pool.map(holds, old)) if same]
    for first, end, _, path in held[::max(1, -(-len(held)//WHOLE))]:
        middle = (first+end)//2
        with tempfile.TemporaryDirectory() as temp:
            draw(middle, middle+1, Path(temp))
            now, = film.frame_hashes(next(Path(temp).glob("*.frames"))).values()
        if now != film.frame_hashes(path.with_suffix(".frames"))[middle-first]:
            print(f"Frame {middle} is another one in full size, so all is drawn again", file=sys.stderr)
            return []
    Path(parts).mkdir(parents=True, exist_ok=True)
    for *_, path in held:
        for file in Path(folder).glob(path.stem+".*"):
            file.rename(Path(parts)/file.name)
    print(f"{sum(end-first for first, end, *_ in held)} of {cut.frames} frames are as they were", file=sys.stderr)
    return [(first, end) for first, end, *_ in held]


def earlier(name):
    """The last run of this name that still has its parts, or nothing."""
    def ask(path):
        request = urllib.request.Request(f"https://api.github.com/repos/{os.environ['GITHUB_REPOSITORY']}/actions/{path}",
                                         headers={"Authorization": f"Bearer {os.environ['GH_TOKEN']}"})
        with urllib.request.urlopen(request, timeout=60) as answer:
            return json.load(answer)
    for run in ask("workflows/render.yml/runs?per_page=50")["workflow_runs"]:
        if run["display_title"] == name and str(run["id"]) != os.getenv("GITHUB_RUN_ID"):
            if any(a["name"].startswith("part-") and not a["expired"] for a in ask(f"runs/{run['id']}/artifacts?per_page=100")["artifacts"]):
                return run["id"]
    return ""


if __name__ == "__main__":
    print(earlier(sys.argv[1]))
