"""Shot review, solver bake, frame inspection and delivery. Run from the repo root."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import math
import json
import os
from pathlib import Path
import shutil
import subprocess as sp
import sys

ROOT = Path(__file__).resolve().parent
os.chdir(ROOT)
BUILD = Path("build")
CACHE = BUILD / "cache"
RENDERER = BUILD / "renderer"
RIDE = 21                        # seconds the bathysphere is given on its way down, as in src/core.h
DRAW = 6                         # and seconds the last move is drawn out by
# From which frame of the clock each piece of the film runs, and for how long, as in src/core.h.
EDIT = ((252, 108), (540, 144), (144, 108), (720, (21+RIDE+DRAW)*24))
FPS, FRAMES = 24, sum(count for _, count in EDIT)
# The film does not say this on screen, so every copy carries it. The same words
# open DISCLAIMER.md and the README.
DISCLAIMER = ("The Second Sea is an unofficial, non-profit fan work. It is not affiliated with "
              "or endorsed by 2K Games or Take-Two Interactive.")
# The one thing in the picture made by somebody else (src/colossus.h). Its license asks for this.
CREDIT = ('Statue in the city: "BioShock statue" by JlJ, cults3d.com/en/3d-model/gadget/bioshock-statue, '
          "CC BY 4.0 (creativecommons.org/licenses/by/4.0), changed.")
SWELL = 1656                     # frames of the clock with open sea in them; by then the glass has closed over it
BLENDER = os.environ.get("BLENDER", "blender")
JOBS = max(1, int(os.environ.get("JOBS", os.cpu_count() or 1)))
os.environ.update(OMP_NUM_THREADS=str(JOBS), OPENBLAS_NUM_THREADS="1")


def run(*args, **kwargs):
    return sp.run([str(v) for v in args], check=True, **kwargs)


def blender_version():
    """The installed Blender, or else the one that made the solver cache."""
    if shutil.which(BLENDER):
        return sp.check_output([BLENDER, "-v"], text=True).splitlines()[0]
    recorded = (CACHE/"solver.id").read_text().split("\n") if (CACHE/"solver.id").exists() else []
    if len(recorded) > 1:
        return recorded[1]
    raise RuntimeError("Install Blender, or set BLENDER to its path, to bake the solvers")


def newer(path, *sources):
    return any(p.stat().st_mtime > path.stat().st_mtime for p in map(Path, sources))


def bake():
    """Build everything the frames need. Steps that do not depend on each other overlap."""
    CACHE.mkdir(parents=True, exist_ok=True)
    version = blender_version()
    scripts = ["physics.py", "buoy.py"]
    fingerprint = hashlib.sha256(version.encode()+b"".join(Path(p).read_bytes() for p in scripts)).hexdigest()
    stamp = CACHE / "solver.id"
    expected = ([f"sea{i:04d}.bin" for i in range(SWELL) if 252 <= i < 360 or i >= 720]
                + [f"rain{i:03d}.bin" for i in range(288)]
                + ["buoy.bin"])
    stale = not stamp.exists() or stamp.read_text().split("\n")[0] != fingerprint or not all(
        (CACHE/name).is_file() and (CACHE/name).stat().st_size > 0 for name in expected)
    if stale:
        # Only remove generated solver outputs in this project's ignored cache.
        stamp.unlink(missing_ok=True)
        for name in expected:
            (CACHE/name).unlink(missing_ok=True)

    def solve(script, after=None):
        if after:
            after.result()
        if stale:
            run(BLENDER, "-b", "-t", JOBS, "--factory-startup", "--python-exit-code", 1,
                "-P", script, "--", CACHE)

    def clouds(built):
        built.result()
        sky = CACHE / "sky.bin"
        if not sky.is_file() or sky.stat().st_size != 2432*1280*12 or newer(sky, "src/core.h", "src/volume.h"):
            run(RENDERER, "--clouds", sky)

    def score(buoy):
        buoy.result()
        audio = BUILD / "score.wav"
        made = audio, audio.with_name("surround.wav"), audio.with_suffix(".json")
        if not all(p.exists() for p in made) or newer(audio, "score.py", CACHE/"buoy.bin"):
            run(sys.executable, "score.py")

    with ThreadPoolExecutor(max_workers=8) as pool:
        built = pool.submit(run, "make", "-s", RENDERER)
        sea = pool.submit(solve, "physics.py")
        buoy = pool.submit(solve, "buoy.py", sea)       # it floats on the finished sea
        steps = [built, sea, buoy, pool.submit(clouds, built), pool.submit(score, buoy)]
        for step in steps:
            step.result()
    if not all((CACHE/f).stat().st_size for f in expected):
        raise RuntimeError("Incomplete solver bake")
    stamp.write_text(f"{fingerprint}\n{version}\n")


# Measured seconds a frame at 960 pixels on one core. deliver.py uses it to share
# the film out evenly between machines. It changes how long a render takes, never
# what it draws.
COST = ((0, .8), (20, .85), (90, 1.75), (107, 1.6), (108, .9), (233, 1.1), (234, 4.9), (251, 4.6), (252, 3.7),
        (280, 2.7), (300, 1.75), (340, .85), (359, .6), (360, 1.2), (440, 1), (480, .8), (504, .9),
        (562, 2.4), (586, 2.8), (670, 2.4), (810, 3.1), (930, 3.2), (970, 2.6), (1020, 2.5), (1090, 2.7),
        (1187, 3.3), (1188, 10), (1204, 10), (1240, 15.5), (1256, 20), (1288, 19), (1324, 14), (1390, 13.5),
        (1430, 6), (1511, 6))


def checked_index(value):
    n = int(value)
    if not 0 <= n < FRAMES:
        raise argparse.ArgumentTypeError(f"Choose frame 0 through {FRAMES-1}")
    return n


def describe(n):
    state = json.loads(sp.check_output([RENDERER, "--inspect", str(n)]))
    start = n * 48000 // FPS
    state["audio_samples"] = [start, start + 48000 // FPS]
    cues = BUILD / "score.json"
    if cues.exists():
        state["active_events"] = [e for e in json.loads(cues.read_text())
                                  if e["start"] < (n+1)/FPS and e["end"] > n/FPS]
    # The timeline is authored once, in C++. This lookup only points to
    # functions and data that explain how to review a particular output frame.
    solid = ["src/model.h", "src/trace.h", "src/solid.h"]
    tower, city, whale = ["src/lighthouse.h", *solid], ["src/abyss.h", *solid], ["src/cetacean.h"]
    maps = {
        "Open water": ["buoy.py", *tower, "src/sea.h", "src/weather.h"],
        "The call": [*tower, "src/weather.h"],
        "Undertow": ["src/abyss.h", *whale],
        "Iris": [*whale, "src/abyss.h"],
        "The second sea": [*tower, *city, *whale, "src/dive.h", "src/sights.h", "src/sea.h", "src/title.h", "src/sign.h"],
        "The bottle": ["src/bottle.h", *tower, *city, *whale, "src/dive.h", "src/sights.h", "src/title.h", "src/sign.h"]
    }
    state["sources"] = ["src/cut.h", "src/main.cpp", "src/sky.h", "src/volume.h",
                        "physics.py", "src/optics.h", "score.py", *maps[state["shot"]]]
    state["sources"] = list(dict.fromkeys(state["sources"]))
    state["audio_samples_end_exclusive"] = True
    state["audio_events_available"] = cues.exists()
    state["reference_rgb_sha256"] = None
    baseline = Path("review/reference.frames")
    if baseline.exists():
        state["reference_rgb_sha256"] = frame_hashes(baseline).get(n)
    return state


def frame_hashes(path):
    rows = (x.split(",") for x in Path(path).read_text().splitlines()
            if x.strip() and not x.startswith("#"))
    return {int(row[2]): row[-1].strip() for row in rows}


def width_arg(value):
    w = int(value)
    if w < 320 or w > 7680 or w % 160:
        raise argparse.ArgumentTypeError("Use a multiple of 160 between 320 and 7680")
    return w


def ride_edit(config):
    prod = config.get("production", {})
    if "ride" not in prod:
        return None
    start = prod.get("start", 0)
    length = math.ceil(config["keys"][-1]["time"] * FPS)
    if not 360 <= start < 1188 or length < 1 or prod.get("mode") != "city":
        raise ValueError("Invalid ride edit")
    return start, length


def score_graph(first, end, edit=None):
    """Conform the score once before trimming so partial exports stay in sync."""
    prefix = "[1:a]"
    if edit:
        start, length = edit
        tempo = (1188 - start) / length
        filters = []
        while tempo < .5:
            filters.append("atempo=0.5")
            tempo *= 2
        while tempo > 2:
            filters.append("atempo=2")
            tempo /= 2
        filters.append(f"atempo={tempo:.12f}")
        a, b, n = start * 2000, 1188 * 2000, length * 2000
        fade = min(480, n // 2)
        prefix = (
            "[1:a]asplit=3[open][ride][tail];"
            f"[open]atrim=end_sample={a},afade=t=out:ss={a-fade}:ns={fade}[pre];"
            f"[ride]atrim=start_sample={a}:end_sample={b},asetpts=PTS-STARTPTS,"
            f"{','.join(filters)},apad=whole_len={n},atrim=end_sample={n},asetpts=N/SR/TB,"
            f"afade=t=in:ns={fade},afade=t=out:ss={n-fade}:ns={fade}[mid];"
            f"[tail]atrim=start_sample={b},asetpts=PTS-STARTPTS,afade=t=in:ns={fade}[post];"
            "[pre][mid][post]concat=n=3:v=0:a=1[extended];[extended]")
    return prefix + f"atrim=start_sample={first*2000}:end_sample={end*2000},asetpts=PTS-STARTPTS[a]"


def render(first, end, width, internal, out, still=False, pixel=False, shot=None, edit=None, score=None, input_fps=FPS, timing=None, shot_offset=0):
    """Write directly to the encoder. Never stage a sequence of input images."""
    out.parent.mkdir(parents=True, exist_ok=True)
    height = round(width * 1080 / 2424) if pixel else width * 816 // 1920
    internal_height = round(internal * 1080 / 2424) if pixel else internal * 816 // 1920
    size = f"{internal}x{internal_height}"
    resize = f"scale={width}:{height}:flags=lanczos+accurate_rnd,format=rgb24"
    command = ["ffmpeg", "-nostdin", "-v", "error", "-y", "-f", "rawvideo",
               "-pix_fmt", "rgb24", "-s", size, "-framerate", str(input_fps), "-i", "pipe:0"]
    if still:
        command += ["-vf", resize, "-frames:v", "1", "-threads", "1", "-update", "1", str(out)]
    else:
        # Keep sha256 checksums of the reviewed RGB frames *before* the lossy
        # codec. Trim audio on exact sample boundaries, including arbitrary clips.
        # The ceiling is 14 Mbit/s at 1920, and rises and falls with the size.
        rate = 14*(width/1920)**1.7
        graph = (f"[0:v]{resize},split=2[scene][checks];"
                 "[scene]scale=in_range=pc:out_range=tv:out_color_matrix=bt709,format=yuv420p[film];"
                 + score_graph(first, end, edit))
        command += ["-i", str(score or BUILD/"score.wav"), "-filter_complex_threads", "2",
                    "-filter_complex", graph, "-map", "[film]", "-map", "[a]",
                    *(timing.mux_args() + ["-fps_mode:v", "passthrough"] if timing else []),
                    "-c:v", "libx264", "-threads", "5", "-crf", "16", "-preset", "medium",
                    "-maxrate", f"{rate:.1f}M", "-bufsize", f"{rate*11/7:.1f}M", "-colorspace", "bt709",
                    "-color_primaries", "bt709", "-color_trc", "bt709", "-c:a", "aac",
                    "-b:a", "256k", "-movflags", "+faststart", "-metadata", "title=The Second Sea",
                    "-metadata", f"comment={DISCLAIMER} Not for sale or monetization. {CREDIT}",
                    str(out), "-map", "[checks]", "-c:v", "rawvideo", "-threads", "1",
                    "-f", "framehash", "-hash", "sha256", str(out.with_suffix(".frames"))]
    args = [str(RENDERER), str(CACHE), str(internal)] + (["--shape", "pixel"] if pixel else []) + [str(i) for i in range(first, end)]
    if shot is not None:
        args = ["build/director", str(shot), "raw", str(first+shot_offset), str(end+shot_offset), str(internal)]
    with sp.Popen(args, stdout=sp.PIPE) as renderer:
        try:
            run(*command, stdin=renderer.stdout)
        finally:
            renderer.stdout.close()
    if renderer.returncode:
        raise RuntimeError(f"Renderer exited with {renderer.returncode}")
    print(out)


def cli():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("bake", help="Build renderer, physical solvers, clouds, and the audio in stereo and 5.1")
    inspect = sub.add_parser("inspect", help="Print the state and source map for one frame")
    inspect.add_argument("frame", type=checked_index)
    for mode in ("movie", "frame"):
        job = sub.add_parser(mode)
        job.add_argument("--shot", type=Path, help="Use a production director JSON with absolute film frames")
        job.add_argument("--width", type=width_arg, default=1920, help="Output width")
        job.add_argument("--internal", type=width_arg, help="Supersampling width. Defaults to 2560 at 1920")
        job.add_argument("-o", "--output", type=Path)
        job.add_argument("--shape", choices=("cinema", "pixel"), default="cinema",
                         help="Use the native 2424:1080 Pixel 10 frame instead of the cinema frame")
        if mode == "frame":
            job.add_argument("frame", type=int)
        else:
            job.add_argument("--start", type=int, default=0, help="First included frame")
            job.add_argument("--end", type=int, help="First excluded frame")
    args = parser.parse_args()
    if args.command == "inspect":
        run("make", "-s", RENDERER, stdout=sp.DEVNULL)
        state = describe(args.frame)
        print(json.dumps(state, indent=2))
        return
    if args.command == "bake":
        bake()
        return
    scale = args.internal or (2560 if args.width == 1920 else args.width)
    still = args.command == "frame"
    config = json.loads(args.shot.read_text()) if args.shot else {}
    edit = ride_edit(config)
    limit = sum(edit) + FRAMES - 1188 if edit else FRAMES
    journey = None
    if edit and "boarding" in config["production"]["ride"]:
        from director.delivery import Cut
        view = config["production"]["ride"]["view"]
        journey = Cut("extended" if view == "film" else "bathysphere", args.shot)
        limit = journey.frames
    first, end = (args.frame, args.frame+1) if still else (args.start, limit if args.end is None else args.end)
    if not 0 <= first < end <= limit:
        parser.error(f"Choose a valid frame range up to {limit} exclusive")
    out = args.output or BUILD / (f"frame-{first:04d}.png" if still else "The-Second-Sea.mp4")
    if out.suffix.lower() != (".png" if still else ".mp4"):
        parser.error("Use a .png for a frame or .mp4 for a movie")
    if args.shot:
        production = config.get("production", {})
        if args.shape != "cinema" or production.get("mode") not in ("film", "city", "match"):
            parser.error("--shot needs cinema framing and production mode film, match or city")
        origin = production.get("start", 0)
        if production["mode"] == "match" and end > 360:
            parser.error("match supports frames 0 through 359")
        if not edit and (first < origin or (production["mode"] == "city" and (first < 360 or (end > 1188 and not production.get("composite"))))):
            parser.error("choose valid production frames (isolated city supports 360 through 1187)")
        run("make", "-s", "director")
    bake()
    if journey:
        if not still:
            journey.conform(speakers_only=True)
        render(first, end, args.width, scale, out, still, shot=args.shot,
               score=journey.audio/"score.wav", shot_offset=journey.offset)
    else:
        render(first, end, args.width, scale, out, still, args.shape == "pixel", args.shot, edit)


if __name__ == "__main__":
    cli()
