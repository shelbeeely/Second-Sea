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
# From which frame of the clock each piece of the film runs, and for how long, as in src/core.h.
EDIT = ((540, 144), (252, 108), (144, 108), (720, 324+RIDE*24))
# The story at its own pace. The film dwells on the way down it: see director/delivery.py.
FPS, FRAMES = 24, sum(count for _, count in EDIT)
# The film does not say this on screen, so every copy carries it. The same words
# open DISCLAIMER.md and the README.
DISCLAIMER = ("The Second Sea is an unofficial, non-profit fan work. It is not affiliated with "
              "or endorsed by 2K Games or Take-Two Interactive.")
# The one thing in the picture made by somebody else (src/colossus.h). Its license asks for this.
CREDIT = ('Statue in the city: "BioShock statue" by JlJ, cults3d.com/en/3d-model/gadget/bioshock-statue, '
          "CC BY 4.0 (creativecommons.org/licenses/by/4.0), changed.")
HELD = 66.5                      # seconds of sound for the wait at the lighthouse, before frame 612 of the story
SWELL = 1656                     # frames of the clock with open sea in them. `Plate::swell` goes round in the last thousand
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
    expected = ([f"sea{i:04d}.bin" for i in range(SWELL) if 252 <= i < 360 or i >= 603]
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
        if not sky.is_file() or sky.stat().st_size != 4*(128**3+64**3) or newer(sky, "src/core.h", "src/volume.h"):
            run(RENDERER, "--clouds", sky)
        run(RENDERER, "--fuel", CACHE)                # two minutes once; it sees by itself whether what is there will do
        run(RENDERER, "--shoal", CACHE)               # and the fish, half a minute
        run(RENDERER, "--aura", CACHE)                # and the light in the city's water, seventeen seconds

    def score(buoy):
        buoy.result()
        from director.delivery import Cut
        cut = Cut()
        run("make", "-s", "director")
        audio = BUILD / "score.wav"
        made = audio, audio.with_name("surround.wav"), audio.with_suffix(".json")
        welcome = Path(os.environ.get("SECOND_SEA_WELCOME") or ROOT / "assets/welcome.opus")
        source = hashlib.sha256(welcome.read_bytes()).hexdigest()
        source += " " + (os.environ.get("SECOND_SEA_TITLE") or "words")
        source += " " + cut.name
        for key in ("SECOND_SEA_NEON", "SECOND_SEA_HIDE_SIGNS", "SECOND_SEA_LIGHTHOUSE"):
            source += " " + os.environ.get(key, "")
        for asset in ("rooms.bin", "into_the_cit.obj", "neon.bin"):
            path = ROOT / "local-assets" / asset
            source += " " + (hashlib.sha256(path.read_bytes()).hexdigest() if path.exists() else "-")
        marker = BUILD / "score-source.txt"
        if (not marker.exists() or marker.read_text() != source or not all(p.exists() for p in made)
                or newer(audio, "score.py", "acoustics.py", BUILD/"director", cut.shot, "shots/arrival.json", CACHE/"buoy.bin")):
            marker.unlink(missing_ok=True)
            run(sys.executable, "score.py", "--welcome", welcome)
            marker.write_text(source)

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


def checked_index(value):
    n = int(value)
    if not 0 <= n < FRAMES:
        raise argparse.ArgumentTypeError(f"Choose frame 0 through {FRAMES-1}")
    return n


def describe(n):
    state = json.loads(sp.check_output([RENDERER, "--inspect", str(n)]))
    start = round((n/FPS + (HELD if n >= 612 else 0)) * 48000)
    state["audio_samples"] = [start, start + 48000 // FPS]
    cues = BUILD / "score.json"
    if cues.exists():
        state["active_events"] = [e for e in json.loads(cues.read_text())
                                  if e["start"] < start/48000 + 1/FPS and e["end"] > start/48000]
    # The timeline is authored once, in C++. This lookup only points to
    # functions and data that explain how to review a particular output frame.
    solid = ["src/model.h", "src/trace.h", "src/solid.h"]
    tower, city, whale = ["src/lighthouse.h", *solid], ["src/abyss.h", "src/bubble.h", *solid], ["src/cetacean.h"]
    maps = {
        "Open water": ["buoy.py", *tower, "src/sea.h", "src/weather.h"],
        "The call": [*tower, "src/weather.h"],
        "Undertow": ["src/crash.h", "src/jack.h", "src/slick.h", "src/bubble.h"],
        "City below": ["src/under.h", "src/plunge.h", "src/fuselage.h", "src/luggage.h", "src/debris.h", "src/jack.h", "src/pipeline.h", "src/descent.h", *tower, *city],
        "The second sea": [*tower, *city, *whale, "src/dive.h", "src/sights.h", "src/sea.h", "src/descent.h", "src/title.h", "src/sign.h"]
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


BOLEX = os.environ.get("SECOND_SEA_CAMERA") == "bolex"                    # a 16 mm camera: its pictures are 4:3 (src/bolex.h)
STRIP = BOLEX and os.environ.get("SECOND_SEA_STRIP", "0") not in ("", "0")   # not the picture alone but the piece of film it is on (src/strip.h)


def picture(width, pixel=False, strip=STRIP):
    """How large the frames are that the renderers hand over."""
    if pixel:
        return width, round(width * 1080 / 2424)
    if strip:
        return 2*int(width*15.95/9.65/2+.5), 2*int(width*7.62/9.65/2+.5)
    return width, width*3//4 if BOLEX else width * 816 // 1920


def window(width):
    """Where on a piece of film the part begins that a projector shows: the middle of the picture is 7.98 mm from the edge (src/strip.h)."""
    wide, high = picture(width, strip=True)
    return math.floor((7.98-15.95/2)*width/9.65+(wide-width)/2+.5), (high-width*3//4)//2


def width_arg(value):
    w = int(value)
    step = 128 if BOLEX else 160
    if w < 320 or w > 7680 or w % step:
        raise argparse.ArgumentTypeError(f"Use a multiple of {step} between 320 and 7680")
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


def render(first, end, width, internal, out, still=False, pixel=False, shot=None, score=None, input_fps=FPS, timing=None, shot_offset=0, projected=False):
    """Write directly to the encoder. Never stage a sequence of input images. `projected`: of pieces of film, what a projector shows."""
    out.parent.mkdir(parents=True, exist_ok=True)
    size = "x".join(map(str, picture(internal, pixel)))
    wide, height = picture(width, pixel, STRIP and not projected)
    resize = f"scale={wide}:{height}:flags=lanczos+accurate_rnd,format=rgb24"
    if STRIP and projected:
        resize = "crop={}:{}:{}:{},format=rgb24".format(wide, height, *window(width))
    command = ["ffmpeg", "-nostdin", "-v", "error", "-y", "-f", "rawvideo",
               "-pix_fmt", "rgb24", "-s", size, "-framerate", str(input_fps), "-i", "pipe:0"]
    if still:
        command += ["-vf", resize, "-frames:v", "1", "-threads", "1", "-update", "1", str(out)]
    else:
        # Keep sha256 checksums of the reviewed RGB frames *before* the lossy
        # codec. Trim audio on exact sample boundaries, including arbitrary clips.
        # The ceiling is 14 Mbit/s at 1920, and rises and falls with the size.
        rate = 14*(math.sqrt(wide*height/(1920*816)))**1.7
        graph = (f"[0:v]{resize},split=2[scene][checks];"
                 "[scene]scale=in_range=pc:out_range=tv:out_color_matrix=bt709,format=yuv420p[film];"
                 + f"[1:a]atrim=start_sample={first*2000}:end_sample={end*2000},asetpts=PTS-STARTPTS[a]")
        command += ["-i", str(score or BUILD/"score.wav"), "-filter_complex_threads", "2",
                    "-filter_complex", graph, "-map", "[film]", "-map", "[a]",
                    *(timing.mux_args() + ["-fps_mode:v", "passthrough"] if timing else []),
                    "-c:v", "libx264", "-threads", "5", "-crf", "16", "-preset", "medium",
                    "-maxrate", f"{rate:.1f}M", "-bufsize", f"{rate*11/7:.1f}M", "-colorspace", "bt709",
                    "-color_primaries", "bt709", "-color_trc", "bt709", "-c:a", "aac", "-ac", "2",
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
        job.add_argument("--shot", type=Path, help="Draw another shot than the film: a production director JSON, by absolute frames of the story")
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
    scale = args.internal or (2560 if args.width == 1920 and not BOLEX else args.width)
    if BOLEX and (scale != args.width or args.shape != "cinema"):
        parser.error("The Bolex has one picture, 4:3, and its film has grain of its own size: no --internal, no --shape")
    still = args.command == "frame"
    config = json.loads(args.shot.read_text()) if args.shot else {}
    edit = ride_edit(config)
    limit = sum(edit) if edit else FRAMES
    journey = None
    if args.shot is None:
        from director.delivery import Cut
        run("make", "-s", "director")
        journey = Cut()
        limit = journey.frames
        if args.shape != "cinema":
            parser.error("The Pixel shape comes from `python3 deliver.py pixel24`")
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
        if not edit and (first < origin or (production["mode"] == "city" and (first < 360 or end > 1188))):
            parser.error("choose valid production frames (isolated city supports 360 through 1187)")
        run("make", "-s", "director")
    bake()
    if journey:
        if not still:
            journey.conform(speakers_only=True)
        render(first, end, args.width, scale, out, still, shot=journey.shot,
               score=journey.audio/"score.wav", shot_offset=journey.offset)
    else:
        render(first, end, args.width, scale, out, still, args.shape == "pixel", args.shot)


if __name__ == "__main__":
    cli()
