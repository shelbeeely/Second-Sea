"""The director's desk as one page: the whole film, small, through all thirteen pairs of eyes at once.

python3 -m director.desk draws build/desk/eyes.mp4, a sheet with a window for each of them, and puts the page beside it. On
the page the film runs, and whoever is touched has the eyes from that moment on. What was chosen stands under it as a cut
that film.py draws in full: SECOND_SEA_CUT="jack gown@0:40 extended@1:02". One sheet holds one moment of one world."""
import argparse
import json
import os
from pathlib import Path
import queue
import shutil
import subprocess
import tempfile
import threading

import numpy as np
from PIL import Image

from director.delivery import Cut
from director.trailer import trailer

COLUMNS = 4
OUT = Path("build/desk")


def draw(rate, width, jobs):
    height = width*408//960
    cut = Cut("extended")
    shot = json.loads(trailer().read_text())
    shot["render"].update(width=width, height=height)
    OUT.mkdir(parents=True, exist_ok=True)
    small = Path("build/desk.json")
    small.write_text(json.dumps(shot))
    names = [*Cut.VIEWS, *Cut.PASSENGERS]
    todo = queue.Queue()
    count = cut.frames*rate//24
    for k in range(count):
        if not (OUT/f"{k:04}.jpg").exists():
            todo.put(k)
    failed = []

    def work():
        env = dict(os.environ, OMP_NUM_THREADS="1")
        env.pop("SECOND_SEA_PREVIEW", None)
        with tempfile.TemporaryDirectory() as folder, subprocess.Popen(
                ["build/director", small, "session"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env) as director:
            one = Path(folder)/"one.ppm"
            while not failed:
                try:
                    k = todo.get_nowait()
                except queue.Empty:
                    break
                sheet = np.zeros((-(-len(names)//COLUMNS)*height, COLUMNS*width, 3), np.uint8)
                for i, who in enumerate(names):
                    time = min(k/rate, (cut.frames-1)/24) - cut.departs/24
                    director.stdin.write(json.dumps({"op": "preview", "time": time, "pov": who, "output": str(one)})+"\n")
                    director.stdin.flush()
                    said = json.loads(director.stdout.readline())
                    if "error" in said:
                        failed.append((k, who, said["error"]))
                        break
                    y, x = divmod(i, COLUMNS)
                    sheet[y*height:(y+1)*height, x*width:(x+1)*width] = np.asarray(Image.open(one))
                else:
                    part = OUT/f"{k:04}.part"
                    Image.fromarray(sheet).save(part, "JPEG", quality=94, subsampling=0)
                    part.rename(OUT/f"{k:04}.jpg")
            director.stdin.close()

    crew = [threading.Thread(target=work) for _ in range(jobs)]
    [one.start() for one in crew]
    [one.join() for one in crew]
    if failed:
        raise SystemExit(f"The director refused: {failed}")
    sound = ["-i", "build/score.wav", "-c:a", "aac", "-b:a", "96k", "-shortest"] if Path("build/score.wav").exists() else []
    subprocess.run(["ffmpeg", "-nostdin", "-v", "error", "-y", "-framerate", str(rate), "-i", OUT/"%04d.jpg", *sound[:2], "-c:v", "libx264",
                    "-preset", "slow", "-crf", "31", "-g", str(rate), "-pix_fmt", "yuv420p", *sound[2:], "-movflags", "+faststart", OUT/"eyes.mp4"], check=True)
    shutil.copy("director/desk.html", OUT/"index.html")
    print(OUT/"index.html")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--rate", type=int, default=4, choices=(1, 2, 3, 4, 6, 8, 12, 24), help="pictures a second")
    parser.add_argument("--width", type=int, default=480, help="of one window")
    parser.add_argument("--jobs", type=int, default=os.cpu_count())
    draw(**vars(parser.parse_args()))
