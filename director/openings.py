"""Subtract two door clearances from compiled loading-room partitions only."""

import numpy as np


def split(poly, axis, sign, limit):
    inside = []
    outside = []
    prev = poly[-1]
    d = sign * prev[axis] - limit
    for point in poly:
        e = sign * point[axis] - limit
        if (d < 0) != (e < 0):
            q = prev + (point - prev) * (d / (d - e))
            inside.append(q)
            outside.append(q)
        (inside if e < 0 else outside).append(point)
        prev = point
        d = e
    return inside, outside


def openings(xyz, uv, frame):
    # Extra columns carry world offsets while we interpolate local vertices and UVs.
    M, center, shaft = frame
    world = xyz[:, [0, 2, 1]] * 0.01 @ M[:3, :3] + M[3, :3] - center
    boxes = (
        [([0, 0, 0], [2.2, 3, 2.2])]
        if shaft
        else [
            ([x, -0.2, z], [0.88, 1.45, 0.8]) for x, z in [(1.17, 3.1), (-1.17, -3.1)]
        ]
    )
    polys = [np.column_stack([world, xyz, uv])]
    for origin, radii in boxes:
        if np.any(world.min(0) > np.add(origin, radii)) or np.any(
            world.max(0) < np.subtract(origin, radii)
        ):
            continue
        result = []
        for poly in polys:
            for axis, sign, end in [
                (k, s, radii[k] + s * origin[k]) for k in (2, 0, 1) for s in (1, -1)
            ]:
                poly, out = split(poly, axis, sign, end)
                if len(out) >= 3:
                    result.append(out)
                if len(poly) < 3:
                    break
        polys = result
    for p in polys:
        a = np.asarray(p)
        yield a[:, 3:6], a[:, 6:]
