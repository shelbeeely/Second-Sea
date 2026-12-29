"""Probe three short center lines in the combined geometry."""

from .continuous import read
from pathlib import Path
import sys
import numpy as np


def check(path):
    d, b = read(path)

    def acc(i):
        a = d["accessors"][i]
        v = d["bufferViews"][a["bufferView"]]
        return np.frombuffer(
            b,
            "<f4" if a["type"] == "VEC3" else "<u4",
            a["count"] * (3 if a["type"] == "VEC3" else 1),
            v["byteOffset"],
        )

    scene = d["scenes"][0]
    join = np.array(scene["extras"]["marks"][4])
    pool = np.array(scene["extras"]["route"][-2])
    probes = [(join + [s * 1.17, -0.75, s * 3.1], [0, 1, 2], 0.78) for s in (1, -1)] + [
        (pool + [0, -2.4, 0], [0, 2, 1], 2.9)
    ]

    # Exterior approach chords use a local frame with depth along travel.
    chords = []
    if "hiddenScenery" in scene["extras"]:
        path = np.array(scene["extras"]["route"][-14:-8])
        for start, end in zip(path, path[1:]):
            axis = (end - start) / np.linalg.norm(end - start)
            side = np.cross(axis, [0, 1, 0])
            side /= np.linalg.norm(side)
            frame = np.column_stack((side, np.cross(axis, side), axis))
            chords.append(((start + end) / 2, frame, np.linalg.norm(end - start) / 2))

    def cross(u, v):
        return u[:, 0] * v[:, 1] - u[:, 1] * v[:, 0]

    def trace(i, t):
        n = d["nodes"][i]
        m = np.array(n.get("matrix", np.eye(4))).reshape(4, 4) @ t
        for j in n.get("children", []):
            trace(j, m)
        if "mesh" not in n:
            return
        for p in d["meshes"][n["mesh"]]["primitives"]:
            xyz = acc(p["attributes"]["POSITION"]).reshape(-1, 3) @ m[:3, :3] + m[3, :3]
            lo, hi = xyz.min(0), xyz.max(0)
            for o, axes, limit in probes + chords:
                if np.any(lo > o + limit) or np.any(hi < o - limit):
                    continue
                a, b, c = (
                    (
                        (xyz - o)[:, axes]
                        if isinstance(axes, list)
                        else (xyz - o) @ axes
                    )[acc(p["indices"])]
                    .reshape(-1, 3, 3)
                    .transpose(1, 0, 2)
                )
                x, y, z = cross(b, c), cross(c, a), cross(a, b)
                total = x + y + z
                mask = (
                    ((x >= 0) & (y >= 0) & (z >= 0)) | ((x <= 0) & (y <= 0) & (z <= 0))
                ) & (abs(total) > 0.00001)
                hits = (a[:, 2] * x + b[:, 2] * y + c[:, 2] * z)[mask] / total[mask]
                if np.any(abs(hits) < limit):
                    raise ValueError((n["name"], o, hits))

    for r in scene["nodes"]:
        trace(r, np.eye(4))
    print(len(chords), "approach chords checked")
    print("Shaft and transfer openings clear on three sampled lines")


if __name__ == "__main__":
    check(Path(sys.argv[1]))
