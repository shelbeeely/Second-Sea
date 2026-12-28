"""Compile the private Rapture Neon OBJ and PNG kit for the production tracer."""

import argparse, json, struct, subprocess
from pathlib import Path
import numpy as np

# Source mesh, diffuse atlas, mask atlas. The shared emissive/specular maps
# store different information per channel. Use their red channel for light.
PANELS = [
    (4844, 4605, 7574),
    (3240, 3991, 4658),
    (3247, 3988, 4661),
    (3239, 4680, 7135),
    (3241, 3987, 4663),
    (3242, 7216, 7217),
    (3250, 3994, 4650),
    (3251, 3992, 4656),
    (3252, 3989, 3989),
    (3252, 4655, 4655),
    (3269, 3287, 4648),
    (3249, 3993, 7246),
    (3248, 7216, 7217),
    (4848, 4618, 7534),
    (4863, 4618, 7534),
]


def compile_kit(folder, output):
    meta = json.loads((folder / "bindings.json").read_text())

    def read(j):
        info = meta["textures"][str(j)]
        w, h = info["available"]
        path = folder / Path(info["png"]).name
        raw = subprocess.check_output(
            [
                "ffmpeg",
                "-nostdin",
                "-v",
                "error",
                "-i",
                str(path),
                "-frames:v",
                "1",
                "-f",
                "rawvideo",
                "-pix_fmt",
                "rgb24",
                "-",
            ]
        )
        return np.frombuffer(raw, "u1").reshape(h, w, 3)

    data = bytearray(b"SSN1")
    for j, d, e in PANELS:
        v = []
        uv = []
        f = []
        mat = None
        for line in next(folder.glob(f"{j}_*.obj")).read_text().splitlines():
            tag, *fields = line.split()
            if tag == "v":
                v.append(list(map(float, fields)))
            elif tag == "vt":
                uv.append(list(map(float, fields)))
            elif tag == "usemtl":
                mat = fields[0]
            elif tag == "f" and (
                j != 3252 or mat == ("mat_6644" if d == 3989 else "mat_6645")
            ):
                f.append([int(a.split("/")[0]) - 1 for a in fields])
        xyz = np.array(v)
        xyz -= 0.5 * (xyz.min(0) + xyz.max(0))
        # Front-facing local +Z. The Finley blade and liquor fascia use other axes.
        if j == 4844:
            xyz = xyz[:, [1, 2, 0]] * [-1, 1, 1]
        elif j == 3249:
            xyz = xyz * [-1, -1, 1]
        else:
            xyz = xyz[:, [0, 2, 1]] * [-1, 1, -1]
        xyz /= np.ptp(xyz[:, :2], axis=0).max()
        coords = np.array(uv)
        coords[:, 1] = 1 - coords[:, 1]
        triangles = np.column_stack((xyz, coords))[np.array(f)].astype("<f4")
        rgb = read(d)
        mask = read(e)
        h, w = rgb.shape[:2]
        if mask.shape != rgb.shape or not np.isfinite(triangles).all():
            raise ValueError(j)
        strength = (
            mask.max(axis=2)
            if e in (7135, 7217, 7246, 7574, 4648, 3989, 4655, 7534)
            else mask[:, :, 0]
        )
        data += (
            struct.pack("<III", len(f), w, h)
            + triangles.tobytes()
            + np.dstack((rgb, strength)).tobytes()
        )
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(data)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("folder", type=Path)
    cli.add_argument("output", type=Path)
    args = cli.parse_args()
    compile_kit(args.folder, args.output)
