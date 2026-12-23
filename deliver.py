"""Create the same verified, portable render package locally and in CI.

One machine:    python3 deliver.py master
Many machines:  python3 deliver.py master --plan          (after one bake; prints the parts)
                python3 deliver.py master --part 0-91     (once for each part, anywhere)
                python3 deliver.py master --join          (with every part in build/parts)

All parts must share one bake. Blender's ocean differs in the last bit from run
to run, so parts from separate bakes would not match where they meet.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import tempfile

import film
import inspect_film
import review

PRESETS = {"proofs": (1280, 1280), "preview": (960, 960),
           "master": (1920, 2560), "uhd": (3840, 3840)}
SAMPLES = tuple(n for n in (41, 148, 183, 219, 314, 415, 730, 924, 1030, 1174, 1340, 1478) if n < film.FRAMES)
PARTS = film.BUILD/"parts"
PLAN = film.BUILD/"plan.json"
MACHINES, WORTHWHILE = 18, 240          # most parts, and core-seconds that justify one


def costs():
    """Relative cost of every frame, from the points measured in film.py."""
    points = getattr(film, "COST", ((0, 1), (film.FRAMES-1, 1)))
    out = []
    for (a, x), (b, y) in zip(points, points[1:]):
        out += [x+(y-x)*(i-a)/(b-a) for i in range(a, b)]
    return out+[points[-1][1]]


def plan(quality):
    """Contiguous parts of equal work, and the stills, which are drawn separately."""
    parts = ["stills"]
    if quality != "proofs":
        cost = costs()
        total = sum(cost)
        work = total*(PRESETS[quality][1]/960)**2
        count = max(1, min(MACHINES, round(work/WORTHWHILE)))
        edges, done = [0], 0
        for i, c in enumerate(cost):
            if len(edges) < count and done+c/2 >= total*len(edges)/count:
                edges.append(i)
            done += c
        parts += [f"{a}-{b}" for a, b in zip(edges, edges[1:]+[film.FRAMES])]
    return parts


def blender():
    if hasattr(film, "blender_version"):
        return film.blender_version()
    return subprocess.check_output([film.BLENDER, "-v"], text=True).splitlines()[0]


def revision():
    found = subprocess.run(["git", "-c", "safe.directory=*", "rev-parse", "HEAD"], text=True, capture_output=True)
    return found.stdout.strip() if found.returncode == 0 else None


def stills(folder, width, internal):
    """Sample frames, each from its own process, so none can lean on its neighbours."""
    folder.mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(max_workers=min(film.JOBS, len(SAMPLES))) as pool:
        list(pool.map(lambda i: film.render(i, i+1, width, internal, folder/f"{i:04d}.png", still=True),
                      SAMPLES))


def part(quality, name):
    width, internal = PRESETS[quality]
    if name == "stills":
        stills(PARTS/"proofs", width, internal)
        return
    first, end = map(int, name.split("-"))
    if not 0 <= first < end <= film.FRAMES:
        raise SystemExit("Choose a part inside the film, such as 0-91")
    PARTS.mkdir(parents=True, exist_ok=True)
    out = PARTS/f"{first:04d}.mkv"
    # The delivery-size pictures exactly, with the checksums film.py takes of them.
    # Encoding the film here would leave a keyframe and a dip in quality at every
    # join. Ut Video is lossless and quick to read back, which the encoder needs.
    render = [film.RENDERER, film.CACHE, internal, *range(first, end)]
    encode = ["ffmpeg", "-nostdin", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
              "-s", f"{internal}x{internal*816//1920}", "-framerate", film.FPS, "-i", "pipe:0",
              "-filter_complex", f"[0:v]scale={width}:{width*816//1920}:flags=lanczos+accurate_rnd,"
              "format=rgb24,split=2[scene][checks]",
              "-map", "[scene]", "-c:v", "utvideo", "-pix_fmt", "gbrp", out,
              "-map", "[checks]", "-c:v", "rawvideo", "-f", "framehash", "-hash", "sha256",
              out.with_suffix(".frames")]
    with subprocess.Popen([str(v) for v in render], stdout=subprocess.PIPE) as renderer:
        try:
            film.run(*encode, stdin=renderer.stdout)
        finally:
            renderer.stdout.close()
    if renderer.returncode:
        raise RuntimeError(f"Renderer exited with {renderer.returncode}")


def join(movie, width):
    """Encode the finished parts in one pass, exactly as one machine would."""
    pieces, hashes = [], []
    for piece in sorted(PARTS.glob("*.mkv")):
        if int(piece.stem) != len(hashes):
            break
        hashes += film.frame_hashes(piece.with_suffix(".frames")).values()
        pieces.append(f"file '{piece.name}'\n")
    if len(hashes) != film.FRAMES:
        raise RuntimeError(f"No part starts at frame {len(hashes)}")
    order, reel = PARTS/"order.txt", PARTS/"reel"
    order.write_text("".join(pieces))
    # The reel stands in for the renderer. It hands over the same raw pictures.
    reel.write_text("#!/bin/sh\nexec ffmpeg -nostdin -v error -f concat -i "
                    f"{shlex.quote(str(order.resolve()))} -fps_mode passthrough -f rawvideo -pix_fmt rgb24 -\n")
    reel.chmod(0o755)
    renderer, film.RENDERER = film.RENDERER, reel
    try:
        film.render(0, film.FRAMES, width, width, movie)
    finally:
        film.RENDERER = renderer
    if list(film.frame_hashes(movie.with_suffix(".frames")).values()) != hashes:
        raise RuntimeError("The joined pictures differ from the rendered parts")
    return len(pieces)


def checksum(path):
    with path.open("rb") as handle:
        return hashlib.file_digest(handle, "sha256").hexdigest()


def validate(movie, width):
    """Decode every frame and check that neither muxed stream ended early."""
    film.run("ffmpeg", "-v", "error", "-xerror", "-nostdin", "-i", movie,
             "-map", "0:v:0", "-map", "0:a:0", "-f", "null", "-")
    info = json.loads(subprocess.check_output(
        ["ffprobe", "-v", "error", "-show_streams", "-of", "json", movie]))
    video, audio = info["streams"]
    expected = (width, width*816//1920, "24/1", film.FRAMES, "h264", "yuv420p", "aac", 48000, 2)
    actual = (video["width"], video["height"], video["avg_frame_rate"], int(video["nb_frames"]),
              video["codec_name"], video["pix_fmt"], audio["codec_name"], int(audio["sample_rate"]),
              audio["channels"])
    if expected != actual or any(abs(float(s["duration"])-film.FRAMES/film.FPS) > .001 for s in (video, audio)):
        raise RuntimeError(f"Unexpected movie streams: {actual}")
    # Every frame lands on its own 24th of a second, joins included.
    stamps = subprocess.check_output(["ffprobe", "-v", "error", "-select_streams", "v", "-show_entries",
                                      "packet=pts_time", "-of", "csv=p=0", movie], text=True).split()
    if any(abs(float(t.strip(","))*film.FPS-i) > .01
           for i, t in enumerate(sorted(stamps, key=lambda t: float(t.strip(","))))):
        raise RuntimeError("Frames are early, late or unevenly spaced")
    hashes = film.frame_hashes(movie.with_suffix(".frames"))
    if list(hashes) != list(range(film.FRAMES)) or len(set(hashes.values())) < film.FRAMES-14:
        raise RuntimeError("Missing frame sequence or too many duplicate frames")
    if hashes[0] != hashes[film.FRAMES-1]:
        raise RuntimeError("The black endpoints differ")
    return hashes


def assemble(folder, quality, joined=False):
    width, internal = PRESETS[quality]
    frames = None
    manifest = None
    machines = 1
    movie = folder/"The-Second-Sea.mp4"
    if quality != "proofs":
        if joined:
            machines = join(movie, width)
        else:
            film.render(0, film.FRAMES, width, internal, movie)
        with ThreadPoolExecutor() as pool:
            checked = pool.submit(validate, movie, width)
            sheet = pool.submit(review.sheet, movie, folder/"Contact-Sheet.png")
            frames, _ = checked.result(), sheet.result()
        manifest = movie.with_suffix(".frames")
    proofs = folder/"proofs"
    if joined:
        shutil.copytree(PARTS/"proofs", proofs)
    else:
        stills(proofs, width, internal)
    for index in SAMPLES:
        rgb = subprocess.check_output(["ffmpeg", "-v", "error", "-i", proofs/f"{index:04d}.png",
                                       "-pix_fmt", "rgb24", "-f", "rawvideo", "-"])
        if frames is not None and hashlib.sha256(rgb).hexdigest() != frames[index]:
            raise RuntimeError(f"Independent RGB render of frame {index} differs")
    inspect_film.build(manifest)
    for name in ("Frame-Inspector.html", "score.json", "score.wav"):
        shutil.copyfile(film.BUILD/name, folder/name)
    shutil.copyfile("DISCLAIMER.md", folder/"DISCLAIMER.md")
    baked = json.loads(PLAN.read_text()) if joined else {"revision": revision(), "blender": blender()}
    metadata = {"revision": baked["revision"],
                "workflow_revision": os.getenv("GITHUB_SHA"), "preset": quality, "width": width,
                "height": width*816//1920, "internal_width": internal, "samples": SAMPLES,
                "frames_verified": len(frames or {}), "fps": film.FPS, "parts": machines,
                "blender": baked["blender"],
                "ffmpeg": subprocess.check_output(["ffmpeg", "-version"], text=True).splitlines()[0]}
    (folder/"Render.json").write_text(json.dumps(metadata, indent=2)+"\n")
    lines = [f"{checksum(p)}  {p.relative_to(folder)}\n"
             for p in sorted(folder.rglob("*")) if p.is_file()]
    (folder/"SHA256SUMS").write_text("".join(lines))
    if os.getenv("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a") as out:
            print(f"## The Second Sea · {quality}\n\n{width} × {width*816//1920} · "
                  f"{len(SAMPLES)} independent PNGs · stereo 48 kHz\n", file=out)
            if frames:
                print(f"Verified {film.FRAMES:,} frames at 24 fps and both {film.FRAMES/film.FPS:g}-second streams. "
                      f"All {len(SAMPLES)} PNGs matched their pre-encode frames.\n", file=out)
                print(f"MP4 SHA-256 `{checksum(movie)}`\n", file=out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("quality", choices=PRESETS, nargs="?", default="master")
    step = parser.add_mutually_exclusive_group()
    step.add_argument("--plan", action="store_true", help="Print the parts to share out, as JSON")
    step.add_argument("--part", metavar="FIRST-END", help="Render one part, or `stills`")
    step.add_argument("--join", action="store_true", help="Package the parts in build/parts")
    args = parser.parse_args()
    if args.plan:
        parts = plan(args.quality)
        PLAN.write_text(json.dumps({"revision": revision(), "blender": blender(), "parts": parts})+"\n")
        print(json.dumps(parts))
        return
    if args.part:
        part(args.quality, args.part)
        return
    if not args.join:
        film.bake()
    output = film.BUILD/"delivery"
    # A failed run never mixes new files into a successful earlier package.
    with tempfile.TemporaryDirectory(dir=film.BUILD) as temp:
        folder = Path(temp)/"delivery"
        folder.mkdir()
        assemble(folder, args.quality, args.join)
        if output.exists():
            output.rename(Path(temp)/"prior")
        folder.rename(output)
    print(f"Verified package in {output}")


if __name__ == "__main__":
    main()
