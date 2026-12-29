"""Packs Jack: the motion of act_jack.py on the bones he came with, and the give of his clothes.

Shirt, sleeves and trousers are cloth over that body: threads that hardly stretch, weight, and the drag of the water
or the air. They are sewn to him at collar, shoulders, cuffs, belt and shoes, and cannot go into him. What the packet
keeps is how far each point leaves the skin, before it is posed, so that it is the same mesh and the same rig for
every camera.

    python3 -m director.dress_jack [COAST]        reads and writes assets/jack.bin.xz, its line in assets/SHA256SUMS,
                                                  and local-assets/jack.bin. COAST is local-assets/coast.tri.
"""

import hashlib
import os
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np
from scipy.ndimage import gaussian_filter1d
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components

from director.act_jack import FROM, SEA, act, man
from director.jack_rig import ARM, CLIPS, CLOTH_RATE, HEAD, RATE, SKIN, Rig, rotate

ASSET, SUMS, LOCAL = Path("assets/jack.bin.xz"), Path("assets/SHA256SUMS"), Path("local-assets/jack.bin")


def parts(rig):
    """Which piece of the mesh each vertex belongs to: shirt, sleeves, cuffs, trousers, shoes, hands, head."""
    a, b = rig.faces[:, [0, 1, 2]].ravel(), rig.faces[:, [1, 2, 0]].ravel()
    return connected_components(coo_matrix((np.ones(len(a)), (a, b)), shape=(len(rig.p),) * 2))[1]


def mark(rig):
    """His head and neck, which he does not see himself, and all of each hand as skin."""
    f, part = rig.flags, parts(rig)[rig.faces[:, 0]]
    f[(f & SKIN > 0) & (f & ARM == 0)] |= HEAD
    for p in np.unique(part[f & ARM > 0]):
        if (f[part == p] & SKIN > 0).mean() > .5:
            f[part == p] |= SKIN


class Cloth:
    """Position-based threads between the welded points of his garments. Units are decimetres and seconds."""

    G, STEPS, ROUNDS = 98.1, 2, 14

    def __init__(self, rig):
        piece = parts(rig)
        size = np.bincount(piece)
        by = lambda n: [p for p in np.flatnonzero(size == n)]
        shirt, sleeves, trousers = by(755)[0], by(590), by(484)[0]
        self.index = np.flatnonzero(np.isin(piece, [shirt, *sleeves, trousers]))
        # The same place in the same garment is one point, whatever its normals or texture.
        key = np.c_[piece[self.index], np.rint(rig.p[self.index] * 1000)].astype(int)
        _, first, self.weld = np.unique(key, axis=0, return_index=True, return_inverse=True)
        self.weld = self.weld.ravel()
        self.first = self.index[first]
        self.p, self.piece = rig.p[self.first], piece[self.first]
        lookup = np.full(len(rig.p), -1)
        lookup[self.index] = self.weld
        f = lookup[rig.faces]
        self.faces = f[(f >= 0).all(1)]
        n = len(self.p)
        e = np.sort(np.concatenate([self.faces[:, [0, 1]], self.faces[:, [1, 2]], self.faces[:, [2, 0]]]), 1)
        across = np.concatenate([self.faces[:, 2], self.faces[:, 0], self.faces[:, 1]])
        edges, back, count = np.unique(e, axis=0, return_inverse=True, return_counts=True)
        order = np.argsort(back.ravel(), kind="stable")
        sorted_, two = back.ravel()[order], np.flatnonzero(np.diff(back.ravel()[order]) == 0)
        bends = np.c_[across[order[two]], across[order[two + 1]]]
        bends = bends[(bends[:, 0] != bends[:, 1]) & (count[sorted_[two]] == 2)]
        length = lambda q: np.linalg.norm(self.p[q[:, 0]] - self.p[q[:, 1]], axis=1)
        cut = np.select([self.piece == shirt, self.piece == trousers], [1.15, 1.12], 1.12)      # how much wider than he is
        keep = length(edges) > 1e-3
        self.pairs = np.concatenate([edges[keep], bends])
        self.rest = np.concatenate([length(edges[keep]) * cut[edges[keep, 0]], length(bends) * 1.03])
        threads = np.r_[np.ones(keep.sum(), bool), np.zeros(len(bends), bool)]
        self.pull, self.push = np.where(threads, 1., .30), np.where(threads, .12, .22)           # a thread pulls, it hardly pushes
        # How far each point may leave him. None of it at a seam.
        x, y = abs(self.p[:, 0]), self.p[:, 1]
        fade = lambda v, a, b: np.clip((v - a) / (b - a), 0, 1) ** 2 * (3 - 2 * np.clip((v - a) / (b - a), 0, 1))
        loose = np.full(n, 9.)
        rim = np.unique(edges[count == 1])
        for q in np.unique(self.piece):
            own, seam = np.flatnonzero(self.piece == q), rim[self.piece[rim] == q]
            if q == trousers:
                loose[own] = .62 * fade(y[own], .75, -1.0) * (.45 + .55 * fade(y[own], -8.6, -7.2))
                continue
            near = np.min(np.linalg.norm(self.p[own][:, None] - self.p[seam][None], axis=2), 1)
            loose[own] = (.75 if q == shirt else .50) * fade(near, .05, 1.1)
            if q == shirt:
                loose[own] *= fade(y[own], 1.15, 1.7)
        self.loose = loose
        self.into = .06
        m = len(self.pairs)
        rows = np.r_[self.pairs[:, 0], self.pairs[:, 1]]
        self.gather = coo_matrix((np.r_[np.ones(m), -np.ones(m)], (rows, np.r_[np.arange(m), np.arange(m)])), shape=(n, m)).tocsr()
        self.share = 1.5 / np.maximum(1, np.bincount(rows, np.r_[self.pull, self.pull], n))

    def normals(self, x):
        a, b, c = (x[self.faces[:, k]] for k in range(3))
        d = np.cross(b - a, c - a)
        out = np.stack([np.bincount(self.faces.T.ravel(), np.tile(d[:, k], 3), len(x)) for k in range(3)], 1)
        return out / np.maximum(1e-9, np.linalg.norm(out, axis=1, keepdims=True))

    def run(self, skin, water, flow, settle=1.2):
        """`skin` [time][point] at RATE in a frame that does not move, `water` how much of each point is in it, `flow` its
        current. Returns where the points go."""
        dt = 1 / (RATE * self.STEPS)
        still = int(settle * RATE)
        x = skin[0] + self.normals(skin[0]) * self.loose[:, None] * .3
        v = np.zeros_like(x)
        out = np.empty_like(skin)
        a, b = self.pairs.T
        for k in range(-still, len(skin)):
            now, was = skin[max(k, 0)], skin[max(k - 1, 0)]
            wet, stream = water[max(k, 0)][:, None], flow[max(k, 0)]
            for h in range(1, self.STEPS + 1):
                s = was + (now - was) * h / self.STEPS
                n = self.normals(s)
                # In the water it weighs next to nothing and goes where the water goes, broadside on above all.
                v = v + np.array([0, -self.G, 0]) * (1 - .97 * wet) * dt
                lag = v - stream * wet
                broad = (lag * n).sum(1, keepdims=True) * n
                v = v - broad * (1 - np.exp(-(3 + 22 * wet) * dt)) - (lag - broad) * (1 - np.exp(-(2 + 4 * wet) * dt))
                old = x
                x = x + v * dt
                for _ in range(self.ROUNDS):
                    d = x[a] - x[b]
                    far = np.sqrt((d * d).sum(1)) + 1e-9
                    c = self.rest - far
                    x = x + (self.gather @ (d * (.5 * c * np.where(c < 0, self.pull, self.push) / far)[:, None])) * self.share[:, None]
                    # Not into him, and no farther off than it is cut.
                    off = x - s
                    off = off + n * np.maximum(0, -self.into * np.minimum(1, self.loose / .1) - (off * n).sum(1))[:, None]
                    far = np.sqrt((off * off).sum(1)) + 1e-9
                    x = s + off * np.minimum(1, self.loose / far)[:, None]
                v = (x - old) / dt
            if k >= 0:
                out[k] = x
        return out


def worlds(rig, name, n):
    """A frame that does not move for each clip: where his pelvis is and how it is turned (rows: left, up, ahead),
    the height of the sea, and its current."""
    t = np.arange(n) / RATE
    o = 0 * t
    if name == "travel":
        s = t + FROM
        hip, axes = man(s)
        run = np.gradient(hip, 1 / RATE, axis=0) * [.55, .3, .55]         # the swell carries him, and the water he has round him
        swirl = np.stack([1.5 * np.sin(5.1 * t), 1.2 * np.sin(6.3 * t + 1), 1.5 * np.cos(4.3 * t)], 1)
        return hip, axes, o + SEA, run + swirl
    axes = np.tile(np.eye(3), (n, 1, 1))
    if name in ("stand", "board"):
        return np.zeros((n, 3)), axes, o - 99, np.zeros((n, 3))
    if name == "surface":                                                # to his chest in the swell
        return np.zeros((n, 3)), axes, 3.2 + .8 * np.sin(1.9 * t), np.stack([2.5 * np.sin(2.1 * t), 1.5 * np.cos(1.9 * t), 2.5 * np.sin(1.4 * t + 1)], 1)
    return np.zeros((n, 3)), axes, o + 99, np.stack([1.4 * np.sin(1.7 * t), -2.6 + 1.2 * np.sin(1.1 * t + 2), -1.2 + 1.6 * np.sin(1.3 * t)], 1)     # he rises through it


def drape(rig, cloth, name):
    """The give of the clothes in one clip, thirty times a second, and a line about it."""
    q, t = rig.clips[name]
    hip, axes, sea, flow = worlds(rig, name, len(q))
    posed = [rig.skin(a, b, only=cloth.first) for a, b in zip(q, t)]
    skin = np.stack([p for p, _ in posed]) @ axes + hip[:, None]
    water = np.clip((sea[:, None] - skin[..., 1]) / .8 + .5, 0, 1)
    x = cloth.run(skin, water, flow)
    away = np.einsum("tpk,tjk->tpj", x - skin, axes)                      # from the body again, and then from the bones
    turn = np.stack([r for _, r in posed]) * [1, -1, -1, -1]
    give = gaussian_filter1d(rotate(turn, away), 2, axis=0, mode="nearest")            # kept at 30 a second
    at = np.minimum(np.arange((len(q) - 1) * CLOTH_RATE // RATE + 2) * (RATE // CLOTH_RATE), len(q) - 1)
    off = np.linalg.norm(away, axis=2)
    return give[at].reshape(len(at), -1), (f"{name}: {off.mean():.2f} dm off the skin, at most {off.max():.2f}; one point in a thousand moves "
                                           f"faster than {np.quantile(np.linalg.norm(np.diff(away, axis=0), axis=2), .999) * RATE:.0f} dm/s")


def dress(rig, most=32):
    """The give of the clothes in all clips, as the few shapes that tell most of it."""
    cloth = Cloth(rig)
    with ProcessPoolExecutor(min(len(CLIPS), os.cpu_count() or 1)) as pool:
        gives, lines = zip(*pool.map(drape, [rig] * len(CLIPS), [cloth] * len(CLIPS), CLIPS))
    print("\n".join(lines))
    folds = [len(g) for g in gives]
    whole = np.concatenate(gives)
    u, d, shapes = np.linalg.svd(whole, full_matrices=False)
    shapes, weights = shapes[:most], (u * d)[:, :most]
    peak = abs(shapes).max(1)
    shapes, weights = shapes / peak[:, None], weights * peak
    wrong = np.linalg.norm((weights @ shapes - whole).reshape(len(whole), -1, 3), axis=2)
    print(f"{most} shapes: {np.sqrt((wrong ** 2).mean()) * 100:.1f} mm from the simulation, {np.quantile(wrong, .999) * 100:.0f} mm at worst in a thousand")
    scale = abs(weights).max()
    weights = np.split(weights / scale, np.cumsum(folds)[:-1])
    return dict(index=cloth.index, scale=scale, shapes=shapes.reshape(most, -1, 3)[:, cloth.weld], weights=dict(zip(CLIPS, weights)))


def main(coast="local-assets/coast.tri"):
    rig = Rig(ASSET)
    for short in act(rig, coast):
        print("Falls short of what it reaches for by at most", {int(k): round(float(v.max()), 2) for k, v in short.items()}, "dm")
    mark(rig)
    rig.cloth = dress(rig)
    rig.write(ASSET)
    rig.write(LOCAL)
    digest = hashlib.sha256(ASSET.read_bytes()).hexdigest()
    SUMS.write_text("".join(f"{digest}  {ASSET}\n" if line.endswith(ASSET.name) else line + "\n" for line in SUMS.read_text().splitlines()))
    print(f"{ASSET}: {ASSET.stat().st_size} bytes")


if __name__ == "__main__":
    main(*sys.argv[1:])
