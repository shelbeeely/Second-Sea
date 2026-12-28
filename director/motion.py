"""Decode the Lighthouse HK 2012 spline animations into local transform tracks."""

import struct
from pathlib import Path
import numpy as np
from scipy.interpolate import BSpline
from director.lighthouse import package


def block(data, tracks, count):
    pos = 4 * tracks
    result = np.zeros((count, tracks, 10))

    def take(fmt):
        nonlocal pos
        v = struct.unpack_from("<" + fmt, data, pos)
        pos += struct.calcsize("<" + fmt)
        return v

    def align():
        nonlocal pos
        pos = (pos + 3) & ~3

    def curve():
        n, degree = take("HB")
        knots = take(f"{n+degree+2}B")
        return n + 1, degree, knots

    def evalcurve(spline, vals):
        n, d, knots = spline
        return BSpline(knots, vals, d)(np.arange(count))

    def vector(mask, default):
        v = np.full((count, 3), float(default))
        if mask & 112:
            info = curve()
            align()
        bounds = {}
        for i in range(3):
            if mask & (16 << i):
                bounds[i] = take("ff")
            elif mask & (1 << i):
                v[:, i] = take("f")[0]
        if bounds:
            vals = (
                np.array(take(f"{len(bounds)*info[0]}H")).reshape(info[0], -1) / 65535.0
            )
            for col, (i, (lo, hi)) in enumerate(bounds.items()):
                v[:, i] = evalcurve(info, lo + (hi - lo) * vals[:, col])
        align()
        return v

    def quat():
        nonlocal pos
        n = int.from_bytes(data[pos : pos + 5], "little")
        pos += 5
        q = np.array(
            [((n >> (12 * i) & 4095) - 2047) / (2047 * np.sqrt(2)) for i in range(3)]
        )
        return np.insert(
            q, (n >> 36) & 3, (-1 if n >> 38 & 1 else 1) * np.sqrt(max(0, 1 - q @ q))
        )

    for i in range(tracks):
        fmt, t, r, s = data[4 * i : 4 * i + 4]
        if fmt != 69:
            raise ValueError(fmt)
        result[:, i, :3] = vector(t, 0)
        if r & 240:
            info = curve()
            result[:, i, 3:7] = evalcurve(info, [quat() for _ in range(info[0])])
        elif r:
            result[:, i, 3:7] = quat()
        else:
            result[:, i, 6] = 1
        align()
        result[:, i, 7:] = vector(s, 1)
    if not 0 <= len(data) - pos < 16:
        raise ValueError((len(data), pos))
    q = result[:, :, 3:7]
    length = np.linalg.norm(q, axis=2, keepdims=True)
    if not np.isfinite(result).all() or np.any(abs(length - 1) > 0.05):
        raise ValueError("Invalid rotation")
    q /= length
    return result


def clips(d):
    base = d.index(b"__classnames__") - 64
    a, l, g, v, e, _, _ = struct.unpack_from("<7I", d, base + 180)
    y = d[base + a :]
    ptr = dict(struct.iter_unpack("<ii", y[l:g]))
    objects = [struct.unpack_from("<3i", y, o) for o in range(v, e - 11, 12)]
    roots = []
    for x, _, m in objects:
        if x >= 0 and d.startswith(b"hkaDefaultAnimatedReferenceFrame", base + 256 + m):
            duration, count = struct.unpack_from("<f4xi", y, x + 48)
            roots.append(
                (
                    duration,
                    np.frombuffer(y, "<f4", count * 4, ptr[x + 52]).reshape(-1, 4),
                )
            )
    for o in range(v, e - 11, 12):
        x, _, m = struct.unpack_from("<3i", y, o)
        if x < 0 or not d.startswith(b"hkaSplineCompressedAnimation", base + 256 + m):
            continue
        duration, tracks = struct.unpack_from("<fi", y, x + 12)
        frames, blocks, limit = struct.unpack_from("<iii", y, x + 40)
        offsets = list(struct.unpack_from(f"<{blocks}I", y, ptr[x + 68]))
        offsets.append(struct.unpack_from("<I", y, x + 120)[0])
        start = ptr[x + 116]
        parts = []
        for i, (u, w) in enumerate(zip(offsets, offsets[1:])):
            total = min(limit, frames - i * (limit - 1))
            part = block(y[start + u : start + w], tracks, total)
            parts.append(part[int(i > 0) :])
        poses = np.concatenate(parts)
        if len(poses) != frames:
            raise ValueError("Missing animation block")
        root = next((a for t, a in roots if t == duration and len(a) == frames), None)
        yield duration, poses, root


def export(source, out, layout=None):
    import json

    b = source.read_bytes()
    rows, name, *_ = package(b)
    out.mkdir(parents=True, exist_ok=False)
    summary = []
    for i in [6442, 6763, 6954, 7005, 6407]:
        k, parent, label, p, s = rows[i - 1]
        if name(k) != "AnimationPackageWrapper":
            raise ValueError("Expected Lighthouse base map")
        d = b[p : p + s]
        labels = [
            n.split("Metadata_")[-1]
            for k, pa, n, _, _ in rows
            if pa == parent and name(k) == "SharedSkeletonAnimationMetadata"
        ]
        decoded = list(clips(d))
        if len(labels) != len(decoded):
            raise ValueError((label, labels))
        for idx, (duration, poses, root) in enumerate(decoded):
            key = labels[idx]
            if not key.replace("_", "").isalnum():
                raise ValueError("Invalid track label")
            t = np.linspace(0, duration, len(poses))
            data = dict(seconds=t, local=poses.astype("f4"))
            if root is not None:
                data["reference"] = root
            np.savez_compressed(out / (key + ".npz"), **data)
            path = root if root is not None else poses[:, 0, :3]
            np.savetxt(
                out / (key + ".csv"),
                np.column_stack([t, path]),
                delimiter=",",
                header="seconds,x,y,z" + (",yaw" if root is not None else ""),
                comments="",
                fmt="%.8f",
            )
            summary.append(
                dict(
                    clip=key,
                    wrapper=i,
                    index=idx,
                    seconds=duration,
                    frames=len(poses),
                    tracks=poses.shape[1],
                    reference=root is not None,
                )
            )
            if key == "BathyPath_Full" and layout:
                config = json.loads((layout / "layout.json").read_text())
                guide = next(a for a in config["actors"] if a.get("guideOnly"))
                scene = json.loads((layout / "scene.json").read_text())
                xyz = (root[:, :3] + np.subtract(guide["location"], config["origin"]))[
                    :, [0, 2, 1]
                ] * config["scale"]
                look = (
                    xyz
                    + np.column_stack(
                        [np.cos(root[:, 3]), np.zeros(len(t)), np.sin(root[:, 3])]
                    )
                    * 30
                )
                scene["keys"] = [
                    dict(
                        time=float(sec), position=p.tolist(), target=q.tolist(), fov=65
                    )
                    for sec, p, q in zip(t, xyz, look)
                ]
                with (layout / "source-ride.json").open("x") as f:
                    json.dump(scene, f, allow_nan=False)
    (out / "clips.json").write_text(json.dumps(summary, indent=2))
    print(len(summary), "clips", sum(c["frames"] for c in summary), "samples")


if __name__ == "__main__":
    import argparse

    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source", type=Path)
    cli.add_argument("output", type=Path)
    cli.add_argument("--layout", type=Path)
    args = cli.parse_args()
    export(args.source, args.output, args.layout)
