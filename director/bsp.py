"""Read the compiled world model in the two 142/56 district packages."""

import struct
import numpy as np
from .lighthouse import package


def world(b, *, quarantine=False):
    rows, name, _, compact, _, _ = package(b)
    _, _, label, start, size = max(
        (r for r in rows if name(r[0]) == "Model"), key=lambda r: r[-1]
    )
    end = start + size
    pos = b.index(struct.pack("<ii", 4, 7), start, min(start + 128, end)) + 8

    def array(dtype, stride):
        nonlocal pos
        count, pos = compact(pos)
        if count <= 0 or pos + count * stride > end:
            raise ValueError("Invalid world array")
        values = np.frombuffer(b, dtype, count, pos)
        pos += stride * count
        return values

    vectors = array("<3f", 12)
    points = array("<3f", 12)
    nodes = array("V100", 100)
    count, pos = compact(pos)
    surfaces = []
    for _ in range(count):
        ref, pos = compact(pos + 8)
        flags, base, normal, u, v, _ = struct.unpack_from("<6i", b, pos)
        if not (
            0 <= base < len(points) and 0 <= min(u, v) and max(u, v) < len(vectors)
        ):
            raise ValueError("Invalid surface axes")
        surfaces.append((ref, flags, points[base], vectors[[u, v]]))
        _, pos = compact(pos + 24)
        pos += 20
    pool = array("<2i", 8)[:, 0]
    batches = {}
    errors = []
    for node in nodes:
        first, surface = struct.unpack_from("<ii", node, 32)
        length = node.tobytes()[78]
        if not (
            0 <= surface < len(surfaces)
            and length >= 3
            and 0 <= first <= len(pool) - length
        ):
            raise ValueError("Invalid BSP node")
        ids = pool[first : first + length]
        if ids.min() < 0 or ids.max() >= len(points):
            raise ValueError("Invalid point")
        xyz = points[ids]
        plane = np.frombuffer(node, "<f4", 4)
        error = float(abs(xyz @ plane[:3] - plane[3]).max())
        if not np.isfinite(error) or error > 0.3:
            if quarantine and np.isfinite(error):
                print("Omitting off-plane polygon", error)
                continue
            raise ValueError("BSP plane mismatch")
        errors.append(error)
        ref, flags, origin, axes = surfaces[surface]
        uv = (xyz - origin) @ axes.T
        batches.setdefault((ref, flags), []).append((xyz, uv))
    print(label, len(nodes), "BSP polygons, maximum plane error", max(errors))
    return batches
