"""Review renders without decoding lossy frames to compare their content."""
import argparse
from itertools import groupby
from pathlib import Path
import subprocess as sp
import sys
import hashlib
import tempfile

import film


def intervals(values):
    for _, grp in groupby(enumerate(values), lambda it: it[1] - it[0]):
        span = [v for _, v in grp]
        yield str(span[0]) if len(span) == 1 else f"{span[0]}–{span[-1]}"


def compare(first, second):
    a, b = film.frame_hashes(first), film.frame_hashes(second)
    changed = sorted(f for f in a.keys() | b.keys() if a.get(f) != b.get(f))
    if not changed:
        print(f"All {len(a)} RGB frames match.")
        return 0
    print(f"{len(changed)} changed, added or missing frames")
    print(", ".join(intervals(changed)))
    return 1


def verify(ref, frames):
    baseline = film.frame_hashes(ref)
    film.bake()
    failed = []
    with tempfile.TemporaryDirectory() as temp:
        for i in frames:
            path = Path(temp)/f"{i}.png"
            film.render(i, i+1, 1920, 2560, path, True)
            rgb = sp.check_output(["ffmpeg", "-v", "error", "-i", path,
                                   "-pix_fmt", "rgb24", "-f", "rawvideo", "-"])
            digest = hashlib.sha256(rgb).hexdigest()
            if baseline.get(i) != digest:
                failed.append(i)
    if failed:
        print("Different pixels at frames", *failed, file=sys.stderr)
        print("Check the toolchain versions before treating this as a regression.", file=sys.stderr)
        return 1
    print(f"Verified {len(frames)} individually rendered frames.")
    return 0


def sheet(movie, output, count=film.FRAMES):
    # Thirty-two positions, three or four to a shot and fourteen down the long ride
    # of the second sea, preserving the film aspect ratio. Keep this proof outside the
    # source tree, just like the rendered master.
    frames = (41, 85, 128, 153, 183, 219, 262, 300, 330, 353, 375, 415, 456,
              515, 597, 680, 750, 790, 830, 860, 890, 940, 990, 1030, 1060, 1080, 1174, 1240, 1300, 1340, 1420, 1478)
    if count != film.FRAMES:
        frames = [round((i+.5)*count/32) for i in range(32)]
    expr = "+".join(f"eq(n\\,{i})" for i in frames)
    vf = f"select={expr},scale=480:204,tile=4x8:padding=4:margin=4:color=0x07101c"
    output.parent.mkdir(parents=True, exist_ok=True)
    film.run("ffmpeg", "-loglevel", "error", "-y", "-i", movie, "-vf", vf, "-frames:v", 1,
             "-update", 1, output)
    print(output)
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="action", required=True)
    proof = sub.add_parser("sheet", help="Make a 32-still contact sheet from a full render")
    proof.add_argument("movie", type=Path, nargs="?", default=Path("build/The-Second-Sea.mp4"))
    proof.add_argument("-o", type=Path, default=Path("build/contact.png"))
    check = sub.add_parser("verify", help="Rebuild frames and verify pre-encode hashes")
    check.add_argument("frames", nargs="*", type=film.checked_index, default=[41, 183, 314, 475, 595, 1104, 1210])
    diff = sub.add_parser("diff", help="Compare two full-length, same-resolution frame manifests")
    diff.add_argument("other", type=Path)
    for child in (check, diff):
        child.add_argument("--reference", type=Path, default=Path("review/reference.frames"))
    args = parser.parse_args()
    if args.action == "diff":
        return compare(args.reference, args.other)
    if args.action == "sheet":
        return sheet(args.movie, args.o)
    return verify(args.reference, args.frames)


if __name__ == "__main__":
    sys.exit(main())
