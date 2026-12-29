"""Jack's packet, and the same skinning as src/jack.h for all vertices at once. Units are decimetres from the
pelvis: +X to his left, +Y up, +Z ahead."""

import lzma
import struct
from pathlib import Path

import numpy as np

RATE, CLOTH_RATE, JOINTS = 120, 30, 69
ARM, SKIN, LEFT, HEAD = 1, 2, 4, 8                    # flags of a triangle
CLIPS = ("recovery", "surface", "travel", "stand")
VERTEX = np.dtype([("p", "<i2", 3), ("w", "<u2", 5), ("j", "u1", 5), ("pad", "u1")])
KEY = np.dtype([("q", "<i2", 4), ("t", "<i2", 3)])


def rotate(q, p):
    v = q[..., 1:]
    t = 2 * np.cross(v, p)
    return p + q[..., :1] * t + np.cross(v, t)


def times(a, b):
    aw, av, bw, bv = a[..., :1], a[..., 1:], b[..., :1], b[..., 1:]
    return np.concatenate([aw * bw - (av * bv).sum(-1, keepdims=True), bv * aw + av * bw + np.cross(av, bv)], -1)


class Rig:
    """Reads the export of prepare_jack.py (SSJ3) and the finished packet (SSJ4)."""

    def __init__(self, path):
        data = Path(path).read_bytes()
        data = lzma.decompress(data) if str(path).endswith(".xz") else data
        self.cloth = None
        if data[:4] == b"SSJ3":
            verts, faces, a, rate, joints, self.head, self.wrist = struct.unpack("<7I", data[4:32])
            at, sizes = 32, {"recovery": a, "travel": 841, "surface": 721}
        elif data[:4] == b"SSJ4":
            verts, faces, a, b, c, d, rate, joints, self.head, self.wrist, *_ = struct.unpack("<13I", data[4:56])
            at, sizes = 56, dict(zip(CLIPS, (a, b, c, d)))
        else:
            raise ValueError("Expected Jack's packet")
        assert rate == RATE and joints == JOINTS

        def take(kind, n):
            nonlocal at
            out = np.frombuffer(data, kind, n, at)
            at += out.nbytes
            return out

        self.faces = take("<u2", 3 * faces).reshape(-1, 3).astype(int)
        self.flags = take("u1", faces).copy()
        self.raw = take(VERTEX, verts)
        self.p, self.w, self.j = self.raw["p"] * .001, self.raw["w"] / 65535., self.raw["j"].astype(int)
        self.rest = take("<i2", 3)
        self.clips = {}
        for name, n in sizes.items():
            k = take(KEY, n * JOINTS).reshape(n, JOINTS)
            q = k["q"] / 32767.
            self.clips[name] = (q / np.linalg.norm(q, axis=2, keepdims=True), k["t"] * .001)

    def skin(self, q, t, p=None, only=slice(None)):
        """Dual quaternion skinning of the rest positions `p`. Also gives the turn at each vertex."""
        p, w, j = (self.p if p is None else p)[only], self.w[only], self.j[only]
        d = .5 * times(np.concatenate([np.zeros((len(t), 1)), t], 1), q)
        real, dual = q[j], d[j]
        w = (w * np.where((real * real[:, :1]).sum(-1) < 0, -1, 1))[..., None]
        real, dual = (real * w).sum(1), (dual * w).sum(1)
        n = np.linalg.norm(real, axis=1, keepdims=True)
        real, dual = real / n, dual / n
        return rotate(real, p) + 2 * times(dual, real * [1, -1, -1, -1])[:, 1:], real

    def write(self, path):
        def i16(v, scale):
            v = np.rint(np.asarray(v) * scale)
            if not np.isfinite(v).all() or abs(v).max() > 32767:
                raise ValueError("Jack's packet: a number is too large")
            return v.astype("<i2")

        c = self.cloth
        out = [b"SSJ4", struct.pack("<13I", len(self.p), len(self.faces), *(len(self.clips[k][0]) for k in CLIPS), RATE, JOINTS,
                                    self.head, self.wrist, len(c["index"]), len(c["shapes"]), CLOTH_RATE),
               self.faces.astype("<u2").tobytes(), self.flags.astype("u1").tobytes(), self.raw.tobytes(), self.rest.tobytes()]
        for name in CLIPS:
            q, t = self.clips[name]
            k = np.zeros(q.shape[:2], KEY)
            k["q"], k["t"] = i16(q, 32767), i16(t, 1000)
            out.append(k.tobytes())
        out += [c["index"].astype("<u2").tobytes(), np.float32(c["scale"]).tobytes(), i16(c["shapes"], 32767).tobytes()]
        out += [i16(c["weights"][name], 32767).tobytes() for name in CLIPS]
        data = b"".join(out)
        Path(path).write_bytes(lzma.compress(data, preset=9 | lzma.PRESET_EXTREME) if str(path).endswith(".xz") else data)
