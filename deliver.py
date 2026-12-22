"""Create the same verified, portable render package locally and in CI."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

import film
import inspect_film
import review

PRESETS = {"proofs": (1280, 1280), "preview": (960, 960),
           "master": (1920, 2560), "uhd": (3840, 3840)}
SAMPLES = (41, 148, 183, 219, 314, 475, 595, 744, 980)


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
    if expected != actual or any(abs(float(s["duration"])-45) > .001 for s in (video, audio)):
        raise RuntimeError(f"Unexpected movie streams: {actual}")
    hashes = film.frame_hashes(movie.with_suffix(".frames"))
    if list(hashes) != list(range(film.FRAMES)) or len(set(hashes.values())) < 1066:
        raise RuntimeError("Missing frame sequence or too many duplicate frames")
    if hashes[0] != hashes[film.FRAMES-1]:
        raise RuntimeError("The black endpoints differ")
    return hashes


def assemble(folder, quality):
    width, internal = PRESETS[quality]
    frames = None
    manifest = None
    movie = folder/"The-Second-Sea.mp4"
    if quality != "proofs":
        film.render(0, film.FRAMES, width, internal, movie)
        frames = validate(movie, width)
        manifest = movie.with_suffix(".frames")
        review.sheet(movie, folder/"Contact-Sheet.png")
    stills = folder/"proofs"
    stills.mkdir()
    for index in SAMPLES:
        path = stills/f"{index:04d}.png"
        film.render(index, index+1, width, internal, path, still=True)
        if frames is not None:
            rgb = subprocess.check_output(["ffmpeg", "-v", "error", "-i", path,
                                           "-pix_fmt", "rgb24", "-f", "rawvideo", "-"])
            if hashlib.sha256(rgb).hexdigest() != frames[index]:
                raise RuntimeError(f"Independent RGB render of frame {index} differs")
    inspect_film.build(manifest)
    for name in ("Frame-Inspector.html", "score.json", "score.wav"):
        shutil.copyfile(film.BUILD/name, folder/name)
    revision = subprocess.run(["git", "rev-parse", "HEAD"], text=True, capture_output=True)
    metadata = {"revision": revision.stdout.strip() if revision.returncode == 0 else None,
                "workflow_revision": os.getenv("GITHUB_SHA"), "preset": quality, "width": width,
                "height": width*816//1920, "internal_width": internal, "samples": SAMPLES,
                "frames_verified": len(frames or {}), "fps": film.FPS,
                "blender": subprocess.check_output([film.BLENDER, "-v"], text=True).splitlines()[0],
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
                print("Verified 1,080 frames at 24 fps and both 45-second streams. "
                      "All nine PNGs matched their pre-encode frames.\n", file=out)
                print(f"MP4 SHA-256 `{checksum(movie)}`\n", file=out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("quality", choices=PRESETS, nargs="?", default="master")
    args = parser.parse_args()
    film.bake()
    output = film.BUILD/"delivery"
    # A failed run never mixes new files into a successful earlier package.
    with tempfile.TemporaryDirectory(dir=film.BUILD) as temp:
        folder = Path(temp)/"delivery"
        folder.mkdir()
        assemble(folder, args.quality)
        if output.exists():
            output.rename(Path(temp)/"prior")
        folder.rename(output)
    print(f"Verified package in {output}")


if __name__ == "__main__":
    main()
