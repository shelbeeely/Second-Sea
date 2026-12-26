"""Render a reference/engine pair at every arrival key. Run from repo root."""
import argparse
import json
import math
from pathlib import Path
import subprocess as sp

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("video", type=Path)
parser.add_argument("--width", type=int, default=480)
parser.add_argument("--full", action="store_true", help="Keep production sampling and facade detail")
parser.add_argument("--motion", action="store_true", help="Compare the full ride at 4 fps")
args = parser.parse_args()
if not args.video.is_file():
    parser.error("reference video not found")
if args.width % 8 or not 160 <= args.width <= 7680:
    parser.error("width must be a multiple of 8 between 160 and 7680")
out = Path("build/arrival-review")
out.mkdir(parents=True, exist_ok=True)
shot = Path("shots/arrival.json")
config = json.loads(shot.read_text())
prod = config["production"]
prod["ride"]["view"] = "passenger"
prod["ride"].pop("exteriors", None)  # Match the original passenger view throughout.
prod["intoCityObj"] = str((shot.parent / prod["intoCityObj"]).resolve())
if not args.full:
    prod.update(citySamples=1, reflectionSamples=0, facadeScale=0)
h = math.floor(args.width * 408 / 960 + .5)
w = round(h * 8 / 9) * 2
config["render"].update(width=args.width, height=h)
settings = out / "preview.json"
settings.write_text(json.dumps(config))
if args.motion:
    count = math.ceil(config["keys"][-1]["time"] * 4)
    requests = [json.dumps(dict(op="preview", time=i / 4, output=str(out / f"ride{i:04d}.ppm")))
                for i in range(count)]
    with (out / "motion.log").open("w") as log:
        sp.run(["build/director", settings, "session"], input="\n".join(requests)+"\n",
               text=True, stdout=log, check=True)
    graph = (f"[0:v]fps=4,scale={2*w}:{2*h},setsar=1[a];"
             f"[1:v]crop={w}:{h},scale={2*w}:{2*h},setsar=1[b];[a][b]hstack=shortest=1")
    sp.run(["ffmpeg", "-loglevel", "error", "-y", "-i", args.video, "-framerate", "4",
            "-i", out / "ride%04d.ppm", "-filter_complex", graph, "-frames:v", str(count),
            "-an", "-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "16", out / "motion.mp4"], check=True)
    raise SystemExit

requests = []
pairs = []
for i, key in enumerate(config["keys"]):
    t = key["time"]
    base = out / f"{i:02d}"
    ppm = base.with_suffix(".ppm")
    ppm.unlink(missing_ok=True)
    ref = base.with_suffix(".png")
    ref.unlink(missing_ok=True)
    requests.append(json.dumps(dict(op="preview", time=t, output=str(ppm))))
    pairs.append((t, ref, ppm))
with (out / "render.log").open("w") as log:
    sp.run(["build/director", settings, "session"], input="\n".join(requests)+"\n",
           text=True, stdout=log, check=True)
for t, ref, ppm in pairs:
    sp.run(["ffmpeg", "-loglevel", "error", "-y", "-ss", str(min(t, pairs[-1][0] - 0.05)), "-i", args.video,
            "-frames:v", "1", "-vf", f"scale={w}:{h}", ref], check=True)
    sp.run(["convert", ref, "(", ppm, "-gravity", "center", "-crop", f"{w}x{h}+0+0",
            "+repage", ")", "+append", "-background", "#101820", "-gravity", "south",
            "-splice", "0x22", "-fill", "white", "-font", "DejaVu-Sans", "-pointsize", "13",
            "-annotate", "+0+3", f"Reference     {t:.2f} s     Second Sea", ppm.with_suffix(".jpg")], check=True)
sp.run(["montage", *[p.with_suffix(".jpg") for _, _, p in pairs], "-tile", "2x",
        "-geometry", "+2+2", "-background", "black", out / "review.jpg"], check=True)
