"""Shot review, solver bake, frame inspection and delivery. Run from the repo root."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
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
GAP, SKIPPED = 684, 180           # the frame where the clock has a gap, and how many the film steps over
FPS, FRAMES = 24, (51+RIDE+DRAW)*24-SKIPPED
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
    scripts = ["physics.py", "buoy.py", "splash.py"]
    fingerprint = hashlib.sha256(version.encode()+b"".join(Path(p).read_bytes() for p in scripts)).hexdigest()
    stamp = CACHE / "solver.id"
    expected = ([f"sea{i:04d}.bin" for i in range(SWELL) if not 144 <= i < 252 and not 540 <= i < 684]
                + [f"rain{i:03d}.bin" for i in range(288)]
                + [f"foam{i:03d}.bin" for i in range(9,161)] + ["buoy.bin"])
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
        if not audio.exists() or not audio.with_suffix(".json").exists() or newer(
                audio, "score.py", CACHE/"buoy.bin"):
            run(sys.executable, "score.py")

    with ThreadPoolExecutor(max_workers=8) as pool:
        built = pool.submit(run, "make", "-s", RENDERER)
        sea, spray = pool.submit(solve, "physics.py"), pool.submit(solve, "splash.py")
        buoy = pool.submit(solve, "buoy.py", sea)       # it floats on the finished sea
        steps = [built, sea, spray, buoy, pool.submit(clouds, built), pool.submit(score, buoy)]
        for step in steps:
            step.result()
    if not all((CACHE/f).stat().st_size for f in expected):
        raise RuntimeError("Incomplete solver bake")
    stamp.write_text(f"{fingerprint}\n{version}\n")


# Measured seconds a frame at 960 pixels on one core. deliver.py uses it to share
# the film out evenly between machines. It changes how long a render takes, never
# what it draws.
COST = ((0, .5), (143, .6), (144, 2.1), (163, 1.9), (202, .9), (251, .5), (252, .5), (359, .65),
        (360, .8), (539, .75), (540, .5), (683, .55), (684, .4),
        (723, .7), (742, 1.15), (766, 1.4), (850, 1.5), (990, 1.45), (1110, 1.5), (1150, 1.75),
        (1200, 1.85), (1270, 2.0), (1367, 2.1), (1368, 4.0), (1384, 4.6), (1420, 4.4), (1436, 6.8),
        (1452, 7.6), (1468, 4.5), (1504, 3.5), (1530, 2.4), (1610, 1.7), (1662, 1.4), (1691, 1.7))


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
        "Breach": [*whale, "splash.py", *tower, "src/sea.h", "src/weather.h"],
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


def render(first, end, width, internal, out, still=False):
    """Write directly to the encoder. Never stage a sequence of input images."""
    out.parent.mkdir(parents=True, exist_ok=True)
    size = f"{internal}x{internal*816//1920}"
    resize = f"scale={width}:{width*816//1920}:flags=lanczos+accurate_rnd,format=rgb24"
    command = ["ffmpeg", "-nostdin", "-v", "error", "-y", "-f", "rawvideo",
               "-pix_fmt", "rgb24", "-s", size, "-framerate", str(FPS), "-i", "pipe:0"]
    if still:
        command += ["-vf", resize, "-frames:v", "1", "-threads", "1", "-update", "1", str(out)]
    else:
        # Keep sha256 checksums of the reviewed RGB frames *before* the lossy
        # codec. Trim audio on exact sample boundaries, including arbitrary clips.
        graph = (f"[0:v]{resize},split=2[scene][checks];"
                 "[scene]scale=in_range=pc:out_range=tv:out_color_matrix=bt709,format=yuv420p[film];"
                 f"[1:a]atrim=start_sample={first*2000}:end_sample={end*2000},asetpts=PTS-STARTPTS[a]")
        command += ["-i", str(BUILD/"score.wav"), "-filter_complex_threads", "2",
                    "-filter_complex", graph, "-map", "[film]", "-map", "[a]",
                    "-c:v", "libx264", "-threads", "5", "-crf", "16", "-preset", "medium",
                    "-maxrate", "14M", "-bufsize", "22M", "-colorspace", "bt709",
                    "-color_primaries", "bt709", "-color_trc", "bt709", "-c:a", "aac",
                    "-b:a", "256k", "-movflags", "+faststart", "-metadata", "title=The Second Sea",
                    "-metadata", f"comment={DISCLAIMER} Not for sale or monetization. {CREDIT}",
                    str(out), "-map", "[checks]", "-c:v", "rawvideo", "-threads", "1",
                    "-f", "framehash", "-hash", "sha256", str(out.with_suffix(".frames"))]
    args = [str(RENDERER), str(CACHE), str(internal)] + [str(i) for i in range(first, end)]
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
    sub.add_parser("bake", help="Build renderer, physical solvers, clouds and stereo audio")
    inspect = sub.add_parser("inspect", help="Print the state and source map for one frame")
    inspect.add_argument("frame", type=checked_index)
    for mode in ("movie", "frame"):
        job = sub.add_parser(mode)
        job.add_argument("--width", type=width_arg, default=1920, help="Output width")
        job.add_argument("--internal", type=width_arg, help="Supersampling width. Defaults to 2560 at 1920")
        job.add_argument("-o", "--output", type=Path)
        if mode == "frame":
            job.add_argument("frame", type=checked_index)
        else:
            job.add_argument("--start", type=checked_index, default=0, help="First included frame")
            job.add_argument("--end", type=int, default=FRAMES, help="First excluded frame")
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
    first, end = (args.frame, args.frame+1) if still else (args.start, args.end)
    if not first < end <= FRAMES:
        parser.error(f"Choose an end after the first frame, up to {FRAMES}")
    out = args.output or BUILD / (f"frame-{first:04d}.png" if still else "The-Second-Sea.mp4")
    if out.suffix.lower() != (".png" if still else ".mp4"):
        parser.error("Use a .png for a frame or .mp4 for a movie")
    bake()
    render(first, end, args.width, scale, out, still)


if __name__ == "__main__":
    cli()
