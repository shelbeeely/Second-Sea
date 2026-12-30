"""What the splicers wear besides their clothes, and what lies about: masks, hats, glasses, props (owner, 2026-12-30:
"I want to adapt all these accessories too"). The owner's archive of the game's own models, REF-28 in the asset
register, was looked at and measured. Nothing of it is in here: every piece is worked out below, on our two heads.

    python3 -m director.accessories [NAME ...]    makes them and writes local-assets/things.bin and assets/things.bin.xz

Units and bones are those of tailor.py. A mask is a sheet over a map (u, y): u goes round the head, y up."""

import lzma
import pickle
import struct
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np
from scipy.interpolate import PchipInterpolator, splev, splprep
from scipy.ndimage import distance_transform_edt, gaussian_filter, grey_closing, grey_dilation, map_coordinates
from scipy.spatial import cKDTree

from director.act_jack import ss, unit
from director.tailor import Sheet, Solid, V, cord, lathe, normals

EYE = V(.352, 7.315)
BACK, ROUND = -.35, .95                                                    # the line down through the skull that a mask goes round, and how much u there is to an angle
FINE = 2000
KINDS = ("wool", "leather", "polish", "satin", "denim", "knit", "felt", "gingham", "dots", "tweed", "cotton", "metal", "pearl", "skin", "nylon",
         "rubber", "jewel", "terry", "lace", "eye", "scalp", "hair", "dial", "face", "hand", "lash", "cord",
         "lacquer", "gilt", "plume", "glass", "steel", "paper", "sack", "wood")                          # as Wardrobe::Kind in src/wardrobe.h
PROP, HEAD, BODY = 0, 1, 2
BALD, NEAT, SMOOTH = 1, 2, 4                                                # it hides all hair; what they have in their hair is taken off; no growths under it


# ---- Tools ---------------------------------------------------------------------------------------------------------

class Face:
    """How far the face is from the line through the skull, by the way round and the height: the farther one of his and hers,
    with the hollows of the eyes filled, for a mask goes straight over them."""

    def __init__(self):
        kept = Path("build/cache/face.npy")
        if kept.exists():
            self.r = np.load(kept)
        else:
            from director import heads
            from director.jack_rig import Rig
            rig, rng = Rig("local-assets/jack.bin"), np.random.default_rng(1)
            r = np.zeros((211, 121))
            for sex in "mf":
                _, p, f = heads.head(rig, sex)
                w = rng.dirichlet((1, 1, 1), 40)
                q = np.einsum("ka,fac->fkc", w, p[f]).reshape(-1, 3)
                i = np.rint((np.arctan2(q[:, 0], q[:, 2] - BACK) + np.pi) / .03).astype(int).clip(0, 210)
                j = np.rint((q[:, 1] - 5.2) / .03).astype(int)
                on = (j >= 0) & (j <= 120)
                np.maximum.at(r, (i[on], j[on]), np.hypot(q[on, 0], q[on, 2] - BACK))
            near = distance_transform_edt(r == 0, return_distances=False, return_indices=True)
            r = np.maximum(r, r[::-1])[tuple(near)]
            r = gaussian_filter(grey_dilation(grey_closing(r, (13, 13)), (3, 3)), 1.7, mode="nearest")
            self.r = (r + r[::-1]) / 2
            kept.parent.mkdir(parents=True, exist_ok=True)
            np.save(kept, self.r)

    def __call__(self, u, y, top=8.0, lean=.45):
        """Over `top` a mask goes on up, leaning back a little, where the skull curves away."""
        u, y = np.broadcast_arrays(np.asarray(u, float), np.asarray(y, float))
        k = np.stack([(u / ROUND + np.pi) / .03, (np.minimum(y, top) - 5.2) / .03])
        return map_coordinates(self.r, k, order=1, mode="nearest") - lean * np.maximum(y - top, 0)


FACE = None


def face(*a, **k):
    global FACE
    FACE = FACE or Face()
    return FACE(*a, **k)


def around(u, y, r):
    a = np.asarray(u) / ROUND
    return np.stack(np.broadcast_arrays(r * np.sin(a), y, BACK + r * np.cos(a)), -1)


def on_face(gap=.085, relief=None, **k):
    """The sheet a mask is made of: (u, y) to a place."""
    def at(u, y):
        r = face(u, y, **k) + gap
        return around(u, y, r + (relief(u, y) if relief else 0))
    return at


def out(at, u, y, e=.012):
    """Which way is out there."""
    return unit(np.cross(at(u + e, y) - at(u - e, y), at(u, y + e) - at(u, y - e)))


def hill(u, y, u0, y0, wu, wy, turn=0.):
    a, b = u - u0, y - y0
    a, b = a * np.cos(turn) + b * np.sin(turn), b * np.cos(turn) - a * np.sin(turn)
    return np.exp(-(a / wu) ** 2 - (b / wy) ** 2)


def both(f):
    """The same on either side."""
    return lambda u, y: f(abs(u), y)


def smooth(points, n=240, closed=False, corners=()):
    """A soft line through points; at `corners` it may turn sharply."""
    p = np.array(points, float)
    if corners:
        k = [0, *sorted(corners), len(p) - 1]
        return np.concatenate([smooth(p[a:b + 1], max(8, n * (b - a) // len(p)))[(i > 0):] for i, (a, b) in enumerate(zip(k, k[1:]))])
    if len(p) < 3:
        t = np.linspace(0, 1, n)[:, None]
        return p[0] * (1 - t) + p[-1] * t
    if closed:
        p = np.r_[p, p[:1]]
    c, _ = splprep(p.T, s=0, k=min(3, len(p) - 1), per=closed)
    return np.array(splev(np.linspace(0, 1, n), c)).T


def even(path, step, closed=False):
    path = np.asarray(path, float)
    if closed:
        path = np.r_[path, path[:1]]
    s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))]
    n = max(4, int(round(s[-1] / step)))
    t = np.linspace(0, s[-1], n + (not closed), endpoint=not closed)
    return np.stack([np.interp(t, s, path[:, a]) for a in range(path.shape[1])], -1)


def inside(loop):
    """How far a place is from being in a closed line, below 0 within it; looked up in a fine map of it."""
    p = even(np.asarray(loop, float), .008, True)
    lo, h = p.min(0) - .35, .0125
    n = np.ceil((p.max(0) + .35 - lo) / h).astype(int) + 1
    g = np.stack(np.meshgrid(*(lo[a] + h * np.arange(n[a]) for a in (0, 1)), indexing="ij"), -1)
    d = cKDTree(p).query(g.reshape(-1, 2))[0].reshape(n)
    a, b = p, np.roll(p, -1, 0)
    hit = np.zeros(n, bool)
    for i in range(n[1]):                                                  # a level line goes in and out of it
        y = lo[1] + h * i
        k = (a[:, 1] > y) != (b[:, 1] > y)
        x = a[k, 0] + (y - a[k, 1]) * (b[k, 0] - a[k, 0]) / (b[k, 1] - a[k, 1])
        hit[:, i] = (x[None] > (lo[0] + h * np.arange(n[0]))[:, None]).sum(1) % 2 == 1
    d = np.where(hit, -d, d)
    return lambda u, y: map_coordinates(d, np.stack(np.broadcast_arrays((np.asarray(u) - lo[0]) / h, (np.asarray(y) - lo[1]) / h)), order=1, mode="nearest")


def halves(points, **k):
    """A closed line from its half on his left, from the top to the bottom."""
    p = smooth(points, **k)
    return np.r_[p, (p * [-1, 1])[-2:0:-1]]


def eye_hole(points=None, wide=.17, tall=.105, at=EYE, turn=0.):
    """Two of them, as one distance."""
    if points is None:
        a = np.linspace(0, 2 * np.pi, 48, endpoint=False)
        q = np.c_[np.cos(a) * wide, np.sin(a) * tall]
        points = at + q @ np.array([[np.cos(turn), np.sin(turn)], [-np.sin(turn), np.cos(turn)]])
    f = inside(points)
    return (lambda u, y: f(abs(u), y)), np.asarray(points)


def clip(q, t, f):
    """What is left of triangles `t` where `f` < 0, and the edge of it as pairs of points, with the sheet on their left."""
    s = f < 0
    n = s[t].sum(1)
    mixed = (n == 1) | (n == 2)
    m, one = t[mixed], n[mixed] == 1
    first = np.argmax(s[m] == one[:, None], 1)
    a, b, c = (m[np.arange(len(m)), (first + k) % 3] for k in range(3))
    pairs = np.sort(np.r_[np.c_[a, b], np.c_[a, c]], 1)
    all_, which = np.unique(pairs, axis=0, return_inverse=True)
    which = which.ravel()
    g = f[all_[:, 0]] / (f[all_[:, 0]] - f[all_[:, 1]])
    new = q[all_[:, 0]] + (q[all_[:, 1]] - q[all_[:, 0]]) * g[:, None]
    x, y = len(q) + which[:len(m)], len(q) + which[len(m):]
    f_ = np.concatenate([t[n == 3], np.c_[a, x, y][one], np.c_[x, b, c][~one], np.c_[x, c, y][~one]])
    edge = np.r_[np.c_[x, y][one], np.c_[y, x][~one]]
    q = np.r_[q, new]
    used, back = np.unique(np.r_[f_.ravel(), edge.ravel()], return_inverse=True)
    return q[used], back[:f_.size].reshape(-1, 3), back[f_.size:].reshape(-1, 2)


def loops(edge):
    follow = dict(edge.tolist())
    out_ = []
    while follow:
        a = next(iter(follow))
        way = [a]
        while (b := follow.pop(way[-1], None)) is not None and b != a:
            way.append(b)
        if len(way) > 3:
            out_.append(np.array(way))
    return out_


def coloured(s, paint):
    s.paint = np.broadcast_to(np.clip(paint, 0, 1), len(s.p)).astype(float)
    return s


def shell(at, cut, box, slot, lining="lining", thick=.05, h=.032, paint=None, rim=None, r=.024, step=.035):
    """A sheet with a thickness, `at`(u, y), where `cut`(u, y) < 0. `rim`: the stuff of a roll along its edges."""
    u, y = np.arange(box[0], box[1] + h, h), np.arange(box[2], box[3] + h, h)
    q = np.stack(np.meshgrid(u, y, indexing="ij"), -1).reshape(-1, 2)
    i = np.arange(len(q)).reshape(len(u), len(y))
    a, b, c, d = i[:-1, :-1].ravel(), i[1:, :-1].ravel(), i[1:, 1:].ravel(), i[:-1, 1:].ravel()
    q, t, edge = clip(q, np.r_[np.c_[a, b, c], np.c_[a, c, d]], cut(q[:, 0], q[:, 1]))
    p, n = at(q[:, 0], q[:, 1]), out(at, q[:, 0], q[:, 1])
    deep = p - n * thick
    made = [Solid(p, t, slot, n, q, "head"), Solid(deep, t[:, ::-1], lining, -n, q, "head")]
    if paint is not None:
        coloured(made[0], paint(q[:, 0], q[:, 1]))
    if rim is None:
        k = len(edge)
        e = np.r_[p[edge[:, 0]], p[edge[:, 1]], deep[edge[:, 1]], deep[edge[:, 0]]]
        j = np.arange(k)
        made.append(Solid(e, np.r_[np.c_[j, j + 3 * k, j + 2 * k], np.c_[j, j + 2 * k, j + k]], slot, None, np.r_[q[edge[:, 0]], q[edge[:, 1]], q[edge[:, 1]], q[edge[:, 0]]], "head"))
    else:
        for way in loops(edge):
            w = even(q[way], step, True)
            m = out(at, w[:, 0], w[:, 1])
            made.append(cord(even(at(w[:, 0], w[:, 1]) - m * (thick * .4), step, True), r, rim, "head", 7, closed=True))
    return made


def line(at, path, r, slot, lift=.004, flat=.6, sides=6, closed=False, step=.03):
    """A raised line on a sheet: gesso that is gilded, a seam, a rib."""
    path = np.asarray(path, float)
    q = even(path, step, closed)
    n = out(at, q[:, 0], q[:, 1])
    r = np.interp(np.linspace(0, 1, len(q)), np.linspace(0, 1, np.size(r)), np.atleast_1d(r)) if np.ndim(r) else r
    return cord(at(q[:, 0], q[:, 1]) + n * lift, r, slot, "head", sides, flat, n, closed)


def dome(at, u, y, r, slot, high=.6, m=14):
    """A bead on a sheet."""
    c, n = at(np.array([u]), np.array([y]))[0], out(at, np.array([u]), np.array([y]))[0]
    a = np.linspace(0, np.pi / 2, 6)
    return lathe(np.c_[np.maximum(r * np.cos(a), 1e-4), r * high * np.sin(a)], c, n, slot, "head", m)


def volute(at, heading, long, k0, k1, power=2.2, n=90):
    """A line that rolls itself up: its bend goes from k0 to k1 along it."""
    s = np.linspace(0, 1, n)
    a = heading + np.r_[0, np.cumsum((k0 + (k1 - k0) * s ** power)[1:] * long / (n - 1))]
    return np.asarray(at) + np.c_[np.r_[0, np.cumsum(np.cos(a[:-1]))], np.r_[0, np.cumsum(np.sin(a[:-1]))]] * long / (n - 1)


def scroll(at, start, heading, long, k0, k1, r=.022, slot="gilt", power=2.2, bead=True):
    """A volute in relief, thick in its middle, with a bead where it ends. And its twin on the other side."""
    w = volute(start, heading, long, k0, k1, power)
    thick = r * np.array([.35, .8, 1., 1., .9, .8, .75])
    made = []
    for side in (1, -1):
        q = w * [side, 1]
        made.append(line(at, q, thick, slot))
        if bead:
            made.append(dome(at, *q[-1], r * 1.6, slot, .8, 10))
    return made


def mirrored(s):
    q = Solid(s.p * [-1, 1, 1], s.f[:, ::-1], s.slot, None if s.n is None else s.n * [-1, 1, 1], s.uv, s.skin)
    if hasattr(s, "paint"):
        q.paint = s.paint
    return q


def pair(solids):
    return solids + [mirrored(s) for s in solids]


def loft(path, section, slot, skin="head", up=None, cap=True):
    """Closed sections along a line: `section`(i) gives [m] points across (side, up)."""
    path = np.asarray(path, float)
    d = unit(np.gradient(path, axis=0))
    up = np.broadcast_to(V(0, 1, 0) if up is None else up, d.shape)
    up = unit(up - d * (up * d).sum(1, keepdims=True))
    side = np.cross(up, d)
    q = np.stack([path[i] + section(i) @ np.stack([side[i], up[i]]) for i in range(len(path))])
    s = Sheet(q, slot, True, skin=skin)
    p, f, uv = q.reshape(-1, 3), s.faces(), s.uv[:, :q.shape[1]].reshape(-1, 2)
    if cap:
        m, k = q.shape[1], len(p)
        p = np.r_[p, q[0].mean(0)[None], q[-1].mean(0)[None]]
        uv = np.r_[uv, uv[:1], uv[-1:]]
        j = np.arange(m)
        f = np.r_[f, np.c_[np.full(m, k), (j + 1) % m, j], np.c_[np.full(m, k + 1), k - m + j, k - m + (j + 1) % m]]
    middle = np.repeat(path, q.shape[1], 0)
    if ((q.reshape(-1, 3) - middle) * normals(p, f)[:len(middle)]).sum() < 0:
        f = f[:, ::-1]
    return Solid(p, f, slot, None, uv, skin)


def ring_of(m, wide, tall, square=2.):
    a = np.linspace(0, 2 * np.pi, m, endpoint=False)
    c, s = np.cos(a), np.sin(a)
    return np.c_[np.sign(c) * abs(c) ** (2 / square) * wide, np.sign(s) * abs(s) ** (2 / square) * tall]


def feather(root, way, face_, long, wide, bend=.25, slot="plume", rng=None, n=13, tip=.35, twist=0., number=0, sway=0.):
    """A feather: from `root` along `way`, its good side towards `face_`. It bends away from that, and its vane has parted here and there."""
    way = unit(np.asarray(way, float))
    up = unit(face_ - way * (np.asarray(face_) @ way))
    side = np.cross(way, up)
    s = np.linspace(0, 1, n)
    rachis = root + way * (s * long)[:, None] - up * (bend * long * s ** 2)[:, None] + side * (sway * long * s ** 2)[:, None]
    w = wide * np.minimum(1, (s / .16) ** .6) * np.where(s > 1 - tip, np.sqrt(np.maximum(0, 1 - ((s - 1 + tip) / tip) ** 2)), 1) * (.86 + .14 * np.sin(np.pi * s))
    w = np.maximum(w, .012 * wide)
    across = np.array([-1, -.55, 0, .55, 1])
    turn = twist * s
    q = []
    for k, x in enumerate(across):
        ww = w.copy()
        if rng is not None and abs(x) == 1:                                # where the barbs have parted
            ww = ww * (1 - .28 * (rng.random(n) > .78) * rng.random(n))
        sd = side * np.cos(turn)[:, None] + up * np.sin(turn)[:, None]
        q.append(rachis + sd * (x * ww)[:, None] - up * (abs(x) ** 1.6 * .22 * w)[:, None])
    q = np.stack(q, 1)
    i = np.arange(n * 5).reshape(n, 5)
    a, b, c, d = i[:-1, :-1].ravel(), i[:-1, 1:].ravel(), i[1:, 1:].ravel(), i[1:, :-1].ravel()
    f = np.r_[np.c_[a, b, c], np.c_[a, c, d]]
    if (np.cross(q[1, 3] - q[1, 2], q[2, 2] - q[1, 2]) @ up) < 0:
        f = f[:, ::-1]
    uv = np.stack(np.broadcast_arrays(across[None] * .45 + 2 * (number % 15), (s * long)[:, None]), -1).reshape(-1, 2)
    return coloured(Solid(q.reshape(-1, 3), f, slot, None, uv, "head"), np.repeat(s, 5))


def creased(s, angle=38):
    """Points parted where a surface has an edge, so that light does not go round it."""
    fn = np.cross(s.p[s.f[:, 1]] - s.p[s.f[:, 0]], s.p[s.f[:, 2]] - s.p[s.f[:, 0]])
    fn = unit(fn + 1e-15)
    corners = np.argsort(s.f.ravel(), kind="stable")
    owner = s.f.ravel()[corners]
    starts = np.r_[0, np.flatnonzero(np.diff(owner)) + 1, len(owner)]
    f, p, uv = s.f.copy(), [s.p], [s.uv]
    paint = [s.paint] if hasattr(s, "paint") else None
    limit, k = np.cos(np.radians(angle)), len(s.p)
    for a, b in zip(starts, starts[1:]):
        v, mine = owner[a], corners[a:b]
        groups = []
        for c in mine:
            n = fn[c // 3]
            for g in groups:
                if g[0] @ n > limit:
                    g[1].append(c)
                    break
            else:
                groups.append((n, [c]))
        for g in groups[1:]:
            f.ravel()[g[1]] = k
            p.append(s.p[v][None])
            uv.append(s.uv[v][None])
            if paint:
                paint.append(s.paint[v][None])
            k += 1
    q = Solid(np.concatenate(p), f, s.slot, None, np.concatenate(uv), s.skin)
    if paint:
        q.paint = np.concatenate(paint)
    return q


def moved(s, turn=None, to=(0, 0, 0), size=1.):
    p = s.p * size
    q = Solid(p @ np.asarray(turn).T + to if turn is not None else p + np.asarray(to, float), s.f, s.slot, None, s.uv, s.skin)
    if hasattr(s, "paint"):
        q.paint = s.paint
    return q


def turning(axis, angle):
    x, y, z = unit(np.asarray(axis, float))
    c, s = np.cos(angle), np.sin(angle)
    k = np.array([[0, -z, y], [z, 0, -x], [-y, x, 0]])
    return np.eye(3) * c + s * k + (1 - c) * np.outer([x, y, z], [x, y, z])


def band(y0, y1, tilt=0., gap=.10, thick=.03, slot="strap", part=(-np.pi, np.pi), m=120, skull=None):
    """A strap round the head between two heights, `tilt` lower behind, over the hair."""
    a = np.linspace(*part, m, endpoint=part[1] - part[0] < 6.2)
    closed = part[1] - part[0] > 6.2
    rows = []
    for off, v in ((0, 0), (.6, 0), (1, .12), (1, .5), (1, .88), (.6, 1), (0, 1), (0, .5)):
        y = y0 + (y1 - y0) * v - tilt * (1 - np.cos(a)) / 2
        r = (skull or head_round)(a, y) + gap + thick * off
        rows.append(np.stack([r * np.sin(a), y, BACK + r * np.cos(a)], -1))
    q = np.stack(rows)                                                     # [round its section][along]
    s = Sheet(q.transpose(1, 0, 2), slot, True, skin="head")
    p, f = q.transpose(1, 0, 2).reshape(-1, 3), s.faces()
    if closed:
        k, n = 8, len(p)
        last, j = np.arange(n - k, n), np.arange(k)
        f = np.r_[f, np.c_[last, last[(j + 1) % k], (j + 1) % k], np.c_[last, (j + 1) % k, j]]
    n = normals(p, f)
    if ((p - V(0, 0, BACK)) * [1, 0, 1] * n).sum() < 0:
        f = f[:, ::-1]
    along = np.cumsum(np.r_[0, np.linalg.norm(np.diff(q[3], axis=0), axis=1)])
    uv = np.stack(np.broadcast_arrays(along[:, None], np.array([-.02, 0, .02, .5 * abs(y1 - y0), abs(y1 - y0), abs(y1 - y0) + .02, abs(y1 - y0) + .04, 0])[None]), -1).reshape(-1, 2)
    return Solid(p, f, slot, None, uv, "head")


def head_round(a, y):
    """How far out the head is there, hair pressed flat, without the ears."""
    from director.heads import ROUND as E, SKULL
    y = np.asarray(y, float)
    k = np.sqrt(np.maximum(.02, 1 - ((y - SKULL[1]) / E[1]) ** 2 * (y > SKULL[1])))
    x, z, dz = E[0] * k, E[2] * k, SKULL[2] - BACK
    s, c = np.sin(a), np.cos(a)
    A, B, C = (s / x) ** 2 + (c / z) ** 2, -2 * c * dz / z ** 2, (dz / z) ** 2 - 1
    return (-B + np.sqrt(np.maximum(0, B * B - 4 * A * C))) / (2 * A)


# ---- Masks ---------------------------------------------------------------------------------------------------------

def rabbit():
    """A hare of papier-mache, lacquered, with gilded scrolls; its ears stand a foot over the brow."""
    muzzle = both(lambda u, y: .40 * hill(u, y, 0, 6.72, .34, .30) + .10 * hill(u, y, .20, 6.66, .15, .16) + .06 * hill(u, y, 0, 6.93, .085, .06) - .05 * hill(u, y, 0, 6.60, .03, .16)
                  + .07 * hill(u, y, .36, 7.52, .26, .07, .12) - .05 * hill(u, y, .37, 7.31, .20, .13) + .05 * hill(u, y, .62, 7.02, .24, .16, -.5) + .05 * hill(u, y, 0, 7.55, .06, .5))
    at = on_face(.09, muzzle)
    edge = halves([(0, 8.32), (.30, 8.34), (.62, 8.40), (.92, 8.34), (1.02, 8.0), (1.06, 7.4), (1.10, 6.95), (1.04, 6.68), (.78, 6.58), (.42, 6.53), (.17, 6.50), (.05, 6.57), (0, 6.64)], n=300, corners=(3,))
    hole, rim = eye_hole(EYE + np.array([(-.15, -.01), (-.09, .085), (.03, .12), (.15, .085), (.19, .0), (.13, -.09), (.0, -.115), (-.10, -.08)]))
    f = inside(edge)
    made = shell(at, lambda u, y: np.maximum(f(u, y), -hole(u, y)), (-1.2, 1.2, 6.4, 8.5), "lacquer", rim="gilt", r=.028)
    # The ears: hollow leaves that stand on the brow.
    s = np.linspace(0, 1, 46)
    mid = smooth([(.60, 8.18, .40), (.68, 8.75, .30), (.80, 9.35, .16), (.76, 9.95, .02), (.56, 10.42, -.02)], n=46)
    wide = PchipInterpolator([0, .15, .45, .72, .9, 1], [.25, .24, .33, .27, .13, .012])(s)
    t = np.linspace(-1, 1, 15)
    facing = unit(np.array([.22, .05, 1.]))
    d = unit(np.gradient(mid, axis=0))
    side = unit(np.cross(d, facing))
    front = np.cross(side, d)
    ear = mid[:, None] + side[:, None] * (t[None] * wide[:, None])[..., None] + front[:, None] * ((abs(t) ** 1.8)[None] * wide[:, None] * .42)[..., None]
    for g, slot, flip in ((ear, "lacquer", False), (ear - front[:, None] * .045, "lacquer", True)):
        sheet = Sheet(g, slot, False, skin="head", flip=flip)
        q, fc = g.reshape(-1, 3), sheet.faces()
        if (normals(q, fc)[7 + 15 * 20] @ facing > 0) == flip:
            fc = fc[:, ::-1]
        made += pair([Solid(q, fc, slot, None, sheet.uv.reshape(-1, 2) + 5 * flip, "head")])
    rim_ = np.r_[ear[:, 0], ear[::-1, -1]] - np.r_[front, front[::-1]] * .02
    made += pair([cord(even(rim_, .045), .030, "gilt", "head", 7)])
    vein = mid[4:-6] + front[4:-6] * .012
    made += pair([cord(vein, np.linspace(.016, .006, len(vein)), "gilt", "head", 6, .6, front[4:-6])])
    # Scrolls on brow and cheek, lines round the eyes.
    grown = lambda k: EYE + (rim - EYE) * k
    for side_ in (1, -1):
        made.append(line(at, grown(1.36) * [side_, 1], .014, "gilt", closed=True))
    made += scroll(at, (.13, 7.62), .55, 1.05, 1.2, 15) + scroll(at, (.42, 7.74), 1.0, .62, -2.5, -17, .018)
    made += scroll(at, (.60, 7.20), -.9, 1.15, 1.5, 13) + scroll(at, (.74, 7.42), .35, .70, 2.5, 17, .018)
    made += scroll(at, (.30, 7.06), -1.0, .80, 2.6, 14, .017) + scroll(at, (.86, 6.98), 1.75, .60, -1.5, -15, .016)
    made += [line(at, volute((0, 7.66), np.pi / 2, .46, 0, 0), [.012, .02, .006], "gilt")]
    # A brooch on the brow: a drop, a bead and a fan of rays.
    for k in range(-3, 4):
        a = np.pi * 1.5 + k * .30
        ray = V(0, 8.03) + np.outer(np.linspace(.07, .24 - .022 * abs(k), 6), [np.cos(a), np.sin(a)])
        made.append(line(at, ray, [.010, .020, .010], "gilt", .022, .8))
    made += [dome(at, 0, 8.10, .052, "stone", .9), dome(at, 0, 7.74, .032, "stone", .9)]
    return made


def bird():
    """A long bent beak, and a crest of plumes that lies back over the head."""
    rng = np.random.default_rng(5)
    ridge = both(lambda u, y: .16 * hill(u, y, 0, 7.0, .20, .26) + .08 * hill(u, y, .34, 7.53, .28, .07, .10) - .05 * hill(u, y, .37, 7.31, .20, .12) + .04 * hill(u, y, .60, 7.0, .2, .14))
    at = on_face(.09, ridge)
    edge = halves([(0, 8.22), (.40, 8.20), (.78, 8.02), (1.02, 7.62), (1.10, 7.2), (1.02, 6.86), (.74, 6.72), (.46, 6.80), (.24, 6.78), (0, 6.74)], n=260)
    hole, rim = eye_hole(EYE + np.array([(-.17, -.055), (-.07, .06), (.06, .10), (.17, .07), (.23, .03), (.12, -.05), (.0, -.075), (-.09, -.075)]))
    f = inside(edge)
    made = shell(at, lambda u, y: np.maximum(f(u, y), -hole(u, y)), (-1.2, 1.2, 6.5, 8.4), "lacquer", rim="trim", r=.022)
    for k in (1, -1):
        made.append(line(at, (EYE + (rim - EYE) * 1.22) * [k, 1], .020, "gilt", closed=True))
    # The beak: two halves of horn, the upper one over the lower, with a ridge and nostrils.
    path = smooth([(0, 7.10, .66), (0, 7.10, 1.05), (0, 6.94, 1.50), (0, 6.58, 1.92), (0, 6.02, 2.20)], n=48)
    s = np.linspace(0, 1, 48)
    size = PchipInterpolator([0, .12, .5, .85, 1], [.27, .25, .165, .07, .008])(s)

    def across(i):
        q = ring_of(28, size[i], size[i] * 1.12, 1.8)
        q[:, 1] = np.where(q[:, 1] < 0, q[:, 1] * .72, q[:, 1] * (1 + .22 * np.exp(-(q[:, 0] / (.18 * size[i] + 1e-6)) ** 2)))
        groove = np.exp(-((q[:, 1] + .18 * size[i]) / (.10 * size[i] + 1e-6)) ** 2) * (1 - s[i]) ** .3
        return q * (1 - .13 * groove)[:, None]
    beak = loft(path, across, "beak")
    made.append(coloured(beak, np.r_[np.repeat(s, 28), 0, 1]))
    made += pair([lathe([(1e-4, .012), (.018, .010), (.03, -.004), (.036, -.02)], V(.205, 7.17, 1.02), V(1, .35, .2), "dark", "head", 12)])
    # Plumes: three rows on the brow, two on each temple; the longest behind.
    number = 0
    for row, (y, long, lift, wide, many) in enumerate(((8.05, 1.55, .95, .16, 9), (8.12, 1.25, .62, .15, 8), (8.16, .85, .35, .125, 9))):
        for i in range(many):
            u = (i - (many - 1) / 2) * 1.55 / many
            root = at(np.array([u]), np.array([y]))[0] - V(0, 0, .03 * (2 - row))
            way = V(u * .62, 1.05, -lift + .25 * abs(u)) + rng.normal(0, .04, 3)
            number += 1
            made.append(feather(root, way, V(u * .8, .35, 1), long * (1 - .20 * abs(u)) * rng.uniform(.9, 1.06), wide, .26, rng=rng, number=number, twist=rng.normal(0, .15), sway=u * .10))
    for side_ in (1, -1):
        for row, (u0, long, many) in enumerate(((1.02, 1.15, 6), (.95, .72, 6))):
            for i in range(many):
                y = 7.92 - i * .20
                root = at(np.array([side_ * (u0 - .03 * i * row)]), np.array([y]))[0]
                way = V(side_ * .50, .62 - .27 * i, -1.0) + rng.normal(0, .04, 3)
                number += 1
                made.append(feather(root, way, V(side_ * 1, .1, .55), long * (1 - .05 * i) * rng.uniform(.92, 1.06), .145, .10, rng=rng, number=number, twist=side_ * .2))
    return made


def cat():
    """A Venetian cat: short ears, scrolls that run round the eyes, whiskers of wire that end in curls."""
    muzzle = both(lambda u, y: .26 * hill(u, y, 0, 6.90, .26, .20) + .10 * hill(u, y, .17, 6.84, .13, .12) + .07 * hill(u, y, 0, 7.03, .07, .05) - .06 * hill(u, y, 0, 6.76, .03, .13)
                  + .07 * hill(u, y, .36, 7.55, .25, .07, .25) - .05 * hill(u, y, .37, 7.31, .2, .14) - .10 * hill(u, y, .74, 8.22, .15, .22, -.3))
    at = on_face(.09, muzzle, lean=.30)
    edge = halves([(0, 8.02), (.26, 8.06), (.46, 8.16), (.72, 8.62), (.84, 8.72), (.98, 8.52), (1.06, 8.06), (1.09, 7.5), (1.06, 7.05), (.86, 6.78), (.52, 6.67), (.20, 6.64), (.06, 6.69), (0, 6.74)], n=340, corners=(4,))
    hole, rim = eye_hole(EYE + np.array([(-.17, -.07), (-.10, .055), (.03, .13), (.16, .13), (.24, .09), (.19, -.02), (.06, -.10), (-.07, -.115)]))
    f = inside(edge)
    made = shell(at, lambda u, y: np.maximum(f(u, y), -hole(u, y)), (-1.2, 1.2, 6.5, 8.9), "lacquer", rim="gilt", r=.027)
    grown = lambda k: EYE + (rim - EYE) * k + [0, .008]
    for k in (1, -1):
        made += [line(at, grown(1.30) * [k, 1], .021, "gilt", closed=True), line(at, smooth([(.62, 8.14), (.78, 8.52), (.84, 8.58), (.94, 8.40), (.98, 8.12)], 60) * [k, 1], .013, "gilt")]
    made += scroll(at, (.10, 7.58), .9, 1.05, -1.6, -14) + scroll(at, (.30, 7.70), .35, .75, 3.0, 16, .018) + scroll(at, (.66, 7.60), .9, .72, -2.0, -16, .018)
    made += scroll(at, (.62, 7.16), -.75, 1.10, 2.0, 14) + scroll(at, (.86, 7.40), -1.2, .66, -2.2, -16, .017) + scroll(at, (.30, 7.08), -.6, .62, 3.2, 17, .016) + scroll(at, (.12, 7.86), .2, .52, 3.6, 19, .015)
    for k in range(5):                                                     # a small crown of drops on the brow
        a = np.pi / 2 + (k - 2) * .52
        made.append(line(at, V(0, 7.72) + np.outer(np.linspace(.05, .17, 6), [np.cos(a), np.sin(a)]), [.008, .021, .008], "gilt", .01, .8))
    made += [dome(at, 0, 7.72, .036, "stone", .9), dome(at, 0, 7.05, .060, "gilt", .5)]
    for i, (y, rise, long) in enumerate(((6.93, .10, 1.42), (6.86, -.06, 1.50), (6.79, -.26, 1.38))):
        root = at(np.array([.22]), np.array([y]))[0]
        s = np.linspace(0, 1, 40)
        run = root + np.c_[s * long, rise * s * long - .16 * s ** 2 * long, -.55 * s ** 1.6 * long]
        w = volute((0, 0), 0, .62, 2, 26, 1.4, 44)
        x = unit(run[-1] - run[-2])
        end = run[-1] + w[1:, :1] * x + w[1:, 1:] * V(0, 1 if i < 2 else -1, 0)
        made += pair([cord(np.r_[run, end], np.r_[np.linspace(.015, .011, 40), np.full(43, .011)], "wire", "head", 6), dome(at, .22, y, .028, "gilt", .7, 10)])
    return made


def butterfly():
    """Two pairs of wings with the eyes in their upper ones; the body is the nose."""
    def at(u, y):
        a = abs(u)
        r = face(np.minimum(a, .62), np.clip(y, 6.9, 7.8), top=7.8) + .09
        near = around(np.minimum(a, .62), y, r + .20 * hill(a, y, 0, 6.98, .11, .22) + .05 * hill(a, y, .35, 7.52, .26, .07))
        far = np.maximum(a - .62, 0)
        x = near[..., 0] + far * .93
        z = near[..., 2] - .42 * far - .16 * far ** 2 + .035 * np.sin(5.5 * a) * ss(.5, .9, a) - .10 * np.maximum(0, y - 7.9) ** 1.0
        return np.stack([np.sign(u) * x + (u == 0) * 0, y, z], -1)
    edge = halves([(0, 7.50), (.14, 7.62), (.44, 7.94), (.92, 8.28), (1.32, 8.36), (1.44, 8.18), (1.36, 7.72), (1.14, 7.30), (1.02, 7.12), (1.16, 6.86), (1.24, 6.46), (1.08, 6.14), (.84, 6.12), (.62, 6.42), (.40, 6.82), (.18, 6.86), (0, 6.80)], n=420, corners=(5,))
    hole, rim = eye_hole(None, .185, .115, EYE + [.02, 0], .12)
    f = inside(edge)
    veins = [smooth(v, 60) for v in ([(.20, 7.44), (.62, 7.86), (1.18, 8.22)], [(.62, 7.40), (.96, 7.72), (1.36, 8.10)], [(.66, 7.32), (.98, 7.48), (1.30, 7.72)], [(.52, 7.14), (.80, 6.86), (1.12, 6.62)], [(.42, 7.10), (.66, 6.72), (.92, 6.20)], [(.62, 7.20), (.86, 7.12), (1.06, 7.10)])]
    tree = cKDTree(np.concatenate(veins))

    def paint(u, y):                                                       # dark along the veins and at the edge
        q = np.c_[abs(u), y]
        return np.maximum(.9 * ss(.055, .012, tree.query(q)[0]), ss(-.13, -.045, f(u, y) + .02 * np.sin(q[:, 1] * 31) * np.sin(q[:, 0] * 27)))
    made = shell(at, lambda u, y: np.maximum(f(u, y), -hole(u, y)), (-1.55, 1.55, 6.0, 8.5), "wing", rim="edge", r=.020, paint=paint)
    for v in veins:
        for k in (1, -1):
            made.append(line(at, v * [k, 1], [.012, .009, .005], "edge"))
    spots = [((1.10, 7.94), .17, .13, .7), ((1.02, 6.50), .13, .16, .3)] + [((x, y), .036, .044, 0) for x, y in ((1.30, 8.20), (1.355, 7.98), (1.32, 7.80), (1.20, 7.55), (1.11, 6.94), (1.17, 6.72), (1.17, 6.38), (1.02, 6.24), (.84, 6.26), (.72, 6.44))]
    for (c, w, t, turn) in spots:
        for ring, slot in enumerate(("spot", "ring", "pupil") if w > .1 else ("spot",)):
            g, _ = eye_hole(None, w * (1 - .34 * ring), t * (1 - .34 * ring), V(*c), turn)
            up = lambda u, y, k=ring: at(u, y) + out(at, u, y) * (.004 + .003 * k)
            made.append(shell(up, g, (-1.55, 1.55, 6.0, 8.5), slot, h=.02)[0])
    for k in (1, -1):
        made.append(line(at, (EYE + [.02, 0] + (rim - EYE - [.02, 0]) * 1.20) * [k, 1], .024, "gilt", closed=True))
    body = lathe([(1e-4, 0), (.035, .02), (.075, .10), (.095, .25), (.085, .42), (.055, .55), (.06, .62), (.045, .72), (1e-4, .78)], at(np.array([0.]), np.array([6.88]))[0] + V(0, -.02, .02), V(0, 1, -.20), "gilt", "head", 18)
    made.append(body)
    s = np.linspace(0, 1, 60)
    feeler = np.c_[.03 + .62 * s ** 1.25, 7.62 + 1.50 * s, .60 - .10 * s - .30 * s ** 2]
    w = volute((0, 0), 1.2, .85, -2, -17, 1.2, 60)
    made += pair([cord(np.r_[feeler, feeler[-1] + np.c_[w[1:, 0], w[1:, 1], np.zeros(59)]], np.r_[np.linspace(.024, .013, 60), np.full(59, .013)], "gilt", "head", 7)])
    return made


def spider():
    """A half mask under a pleated fan, on which a web is strung."""
    nose = both(lambda u, y: .13 * hill(u, y, 0, 6.98, .13, .20) + .06 * hill(u, y, .35, 7.50, .26, .07) - .05 * hill(u, y, .37, 7.31, .2, .12))
    low = on_face(.09, nose)
    edge = halves([(0, 7.72), (.4, 7.78), (.8, 7.84), (1.16, 7.86), (1.26, 7.5), (1.20, 7.08), (1.0, 6.84), (.72, 6.80), (.46, 6.93), (.28, 7.03), (.14, 6.92), (0, 6.86)], n=300, corners=(3,))
    hole, rim = eye_hole(EYE + np.array([(-.17, -.05), (-.07, .05), (.05, .09), (.20, .09), (.23, .05), (.12, -.06), (.0, -.08), (-.09, -.08)]))
    f = inside(edge)
    made = shell(low, lambda u, y: np.maximum(f(u, y), -hole(u, y)), (-1.35, 1.35, 6.7, 8.0), "lacquer", rim="web", r=.024)
    # The fan: ribs from the brow outwards, the paper between them folded in.
    ribs = np.radians([4, 27, 50, 71, 90, 109, 130, 153, 176])
    long = [1.24, 1.20, 1.14, 1.12, 1.16, 1.12, 1.14, 1.20, 1.24]

    def fan(a, r):
        """At an angle over the brow, so far out: folded between the ribs, bent round the head, and hollow where it ends."""
        k = np.clip(np.searchsorted(ribs, a) - 1, 0, len(ribs) - 2)
        t = np.clip((a - ribs[k]) / (ribs[k + 1] - ribs[k]), 0, 1)
        full = np.interp(a, ribs, long) * (1 - .10 * np.sin(np.pi * t))
        d = r * full
        u, y = d * np.cos(a) * 1.02, 7.74 + d * np.sin(a) * .98
        p = around(u, y, face(u, y, top=7.85, lean=-.10) + .10)
        return p + unit(p * [1, 0, 1] - [0, 0, BACK]) * ((.055 * (1 - 2 * np.minimum(t, 1 - t) * 1.0) - .03) * r * 1.5)[..., None], np.stack([a * 1.1, d], -1)
    a = np.linspace(ribs[0], ribs[-1], 193)
    r = np.linspace(.02, 1, 30)
    g, uv = fan(*np.meshgrid(a, r, indexing="ij"))
    i = np.arange(g.shape[0] * g.shape[1]).reshape(g.shape[:2])
    q = np.r_[np.c_[i[:-1, :-1].ravel(), i[:-1, 1:].ravel(), i[1:, 1:].ravel()], np.c_[i[:-1, :-1].ravel(), i[1:, 1:].ravel(), i[1:, :-1].ravel()]]
    p = g.reshape(-1, 3)
    if (normals(p, q)[len(p) // 2 + 15] @ V(0, 0, 1)) < 0:
        q = q[:, ::-1]
    made += [Solid(p, q, "fan", None, uv.reshape(-1, 2), "head"), Solid(p - V(0, 0, .02), q[:, ::-1], "lining", None, uv.reshape(-1, 2), "head")]
    for b in ribs:
        made.append(cord(fan(np.full(24, b), np.linspace(.03, 1.0, 24))[0] + V(0, 0, .012), np.linspace(.024, .015, 24), "web", "head", 6))
    for d in (.20, .34, .48, .63, .79, 1.0):                                # threads sag between the ribs
        w = np.linspace(ribs[0], ribs[-1], 129)
        t = np.interp(w, ribs, np.arange(len(ribs))) % 1
        made.append(cord(fan(w, d * (1 - (.085 if d < 1 else 0) * np.sin(np.pi * t)))[0] + V(0, 0, .012), .011 if d < 1 else .017, "web", "head", 5))
    made.append(line(low, np.c_[np.linspace(-1.15, 1.15, 90), 7.735 + .10 * (np.linspace(-1.15, 1.15, 90) / 1.15) ** 2], .030, "web"))
    for k in (1, -1):
        made.append(line(low, (EYE + (rim - EYE) * 1.24) * [k, 1], .018, "web", closed=True))
    # The spider sits between the eyes.
    c = low(np.array([0.]), np.array([7.52]))[0] + V(0, 0, .05)
    made += [lathe([(1e-4, -.12), (.05, -.10), (.078, -.04), (.07, .03), (.03, .07), (1e-4, .08)], c, V(0, 1, .1), "stone", "head", 16), lathe([(1e-4, -.05), (.038, -.02), (.034, .03), (1e-4, .05)], c + V(0, .115, 0), V(0, 1, 0), "gilt", "head", 12)]
    for i, (up, wide_) in enumerate(((.24, .16), (.10, .24), (-.08, .24), (-.25, .17))):
        leg = smooth([(.03, .06 - .04 * i, 0), (.55 * wide_, up * .55 + .05, .045), (wide_, up, -.02)], 16) + c
        made += pair([cord(leg, np.linspace(.014, .007, 16), "gilt", "head", 6)])
    return made


def owl():
    """Rows of small feathers, laid like slates from the eyes outwards, with horns of long ones."""
    rng = np.random.default_rng(9)
    puff = both(lambda u, y: .10 * hill(u, y, 0, 7.25, .10, .35) + .09 * hill(u, y, .37, 7.32, .36, .36) + .05 * hill(u, y, .3, 6.9, .4, .2))
    at = on_face(.08, puff)
    edge = halves([(0, 8.12), (.40, 8.20), (.80, 8.10), (1.10, 7.75), (1.16, 7.25), (1.02, 6.88), (.70, 6.66), (.34, 6.62), (.12, 6.80), (0, 6.90)], n=240)
    hole, rim = eye_hole(None, .125, .125)
    f = inside(edge)
    made = shell(at, lambda u, y: np.maximum(f(u, y), -hole(u, y)), (-1.3, 1.3, 6.5, 8.3), "felt", rim="felt", r=.02)
    number = 0
    # Slates: each lies away from the nearer eye, and the outer rows are laid first.
    spots = []
    for ring in np.arange(.235, 1.35, .098):
        many = int(2 * np.pi * ring / .125)
        for i in range(many):
            a = 2 * np.pi * (i + .5 * (int(ring / .098) % 2)) / many
            u, y = EYE + ring * V(np.cos(a), np.sin(a) * 1.02)
            if u > .012 and f([u], [y])[0] < .03:
                spots.append((ring, u, y, a))
    for ring, u, y, a in sorted(spots, reverse=True):
        for side in (1, -1):
            uu = np.array([side * u]), np.array([y])
            n, p = out(at, *uu)[0], at(*uu)[0]
            step = at(np.array([side * (u + .05 * np.cos(a))]), np.array([y + .05 * np.sin(a)]))[0] - p
            number += 1
            made.append(feather(p + n * .012, unit(step) + n * (.16 + .10 * rng.random()), n, (.20 + .22 * min(1, ring)) * rng.uniform(.88, 1.12), .062 + .035 * min(1, ring), .22, rng=rng, n=7, tip=.45, number=number, twist=rng.normal(0, .12)))
    for side in (1, -1):                                                   # the horns
        for i in range(9):
            t = i / 8
            root = at(np.array([side * (.42 + .62 * t)]), np.array([7.98 - .34 * t]))[0] + V(0, 0, .03)
            number += 1
            made.append(feather(root, V(side * (.62 + .25 * t), 1.0 - .35 * t, -.42 - .3 * t), V(side * .25, .1, 1), (1.12 - .42 * abs(t - .35)) * rng.uniform(.92, 1.05), .105, -.10, rng=rng, number=number, sway=.06 * side))
        c, n = at(np.array([side * EYE[0]]), np.array([EYE[1]]))[0], out(at, np.array([side * EYE[0]]), np.array([EYE[1]]))[0]
        made.append(lathe([(.118, -.03), (.122, .045), (.150, .070), (.182, .062), (.205, .030), (.215, -.02)], c, n, "ring", "head", 40))
        for i in range(34):
            a = 2 * np.pi * i / 34
            x, y = unit(np.cross(V(0, 1, 0), n)), unit(np.cross(n, np.cross(V(0, 1, 0), n)))
            d = x * np.cos(a) + y * np.sin(a)
            number += 1
            made.append(feather(c + d * .165 + n * .03, d + n * .30, n, .135, .026, .1, "down", n=5, number=number))
    path = smooth([(0, 7.22, .74), (0, 7.10, .92), (0, 6.90, 1.02), (0, 6.66, .98), (0, 6.52, .90)], n=30)
    s = np.linspace(0, 1, 30)
    size = PchipInterpolator([0, .2, .5, .85, 1], [.105, .13, .115, .045, .006])(s)
    ridge = lambda i: ring_of(20, size[i], size[i] * 1.2, 1.8) * [1, 1] + np.c_[np.zeros(20), .16 * size[i] * (np.sin(np.linspace(0, 2 * np.pi, 20, endpoint=False)) > .9)]
    made.append(coloured(loft(path, ridge, "beak", up=V(0, .5, 1)), np.r_[np.repeat(s, 20), 0, 1]))
    return made


def fish():
    """A goldfish that is worn as a helmet: scales, goggle eyes, thick lips, and fins that ripple."""
    def at(u, y):
        a = np.asarray(u) / ROUND
        t = np.clip((y - 6.35) / 3.0, 0, 1)
        wide = 1.10 * np.sqrt(np.clip(1 - t ** 3.2, 0, 1)) * (1 - .10 * (1 - t) ** 2)
        deep = 1.38 * np.sqrt(np.clip(1 - t ** 3.0, 0, 1)) * (1 - .06 * (1 - t) ** 2)
        c, s = np.cos(a), np.sin(a)
        r = 1 / np.sqrt((s / np.maximum(wide, .02)) ** 2 + (c / np.maximum(deep, .02)) ** 2)
        row = np.floor(y / .15)                                            # each scale lies over the one behind it
        v, w = y / .15 - row, (np.asarray(u) * np.maximum(r, .3) / .18 + .5 * (row % 2)) % 1 - .5
        scale = .022 * (1 - np.clip(np.hypot(w * 1.35, v - .05), 0, 1)) * ss(.55, .8, abs(np.asarray(u)) + .35 * (y > 8.0)) * ss(9.25, 9.0, y)
        lip = .16 * np.exp(-((y - 6.56) / .10) ** 2) * ss(1.1, .5, abs(a)) + .10 * np.exp(-((y - 6.86) / .16) ** 2) * ss(1.0, .3, abs(a)) - .05 * np.exp(-((y - 6.72) / .035) ** 2) * ss(1.1, .6, abs(a))
        gill = .05 * np.exp(-((abs(a) - 1.42 - .22 * np.sin((y - 6.5) * 1.6)) / .06) ** 2) * ss(6.5, 6.8, y) * ss(8.3, 8.0, y)
        return np.stack([(r + scale + lip + gill) * s, np.broadcast_to(y, np.shape(r)), -.38 + (r + scale + lip + gill) * c], -1)
    E = V(.42, 7.36)
    hole, _ = eye_hole(None, .135, .17, E)
    brim = lambda u, y: 6.44 - .10 * np.cos(np.asarray(u) / ROUND * 1.0) + .16 * ss(.5, 0, abs(np.asarray(u))) - y
    gold = lambda u, y: np.clip(.10 + .9 * ss(7.6, 8.9, y) + .35 * ss(1.0, 2.6, abs(u)) - .5 * ss(7.2, 6.8, y) + .12 * np.sin(u * 5 + y * 3) * np.sin(y * 7), 0, 1)
    full = np.pi * ROUND
    made = shell(at, lambda u, y: np.maximum(np.maximum(brim(u, y), y - 9.345), -hole(u, y)), (-full, full, 6.2, 9.36), "scales", rim=None, thick=.04, h=.030, paint=gold)
    for side in (1, -1):                                                   # eyes like portholes
        c, n = at(np.array([side * E[0]]), np.array([E[1]]))[0], unit(V(side * .42, .02, 1))
        a = np.arange(48) / 48 * 2 * np.pi
        x, y = unit(np.cross(V(0, 1, 0), n)), V(0, 1, 0)
        for k, (big, h, slot, r) in enumerate(((.225, .05, "white", .062), (.180, .10, "white", .034), (.262, .00, "dark", .022))):
            made.append(cord(c + n * h + np.cos(a)[:, None] * x * big * .86 + np.sin(a)[:, None] * y * big * 1.05, r, slot, "head", 10, closed=True))
        made.append(line(at, smooth([(E[0] - .24, 7.62), (E[0] - .05, 7.70), (E[0] + .20, 7.62), (E[0] + .32, 7.44)], 40) * [side, 1], [.02, .05, .02], "scales", .02))
    a = np.linspace(-1.25, 1.25, 90)
    for y, r, slot in ((6.60, .070, "lip"), (6.47, .085, "lip")):
        p = at(a * ROUND, y + .15 * ss(.7, 0, abs(a)) - .02) + out(at, a * ROUND, np.full(90, y)) * .02
        made.append(cord(p, r * np.sqrt(np.maximum(.02, 1 - (a / 1.26) ** 4)), slot, "head", 14))
    # Fins: rays with a skin between them, its edge torn into points.

    def fin(root, tip, many, slot="fin", out_=V(1, 0, 0), folds=.03, deep=.22):
        m, n = many * 8 + 1, 14
        t = np.linspace(0, 1, m)
        a_, b_ = smooth(root, m), smooth(tip, m)
        ray = abs(np.sin(np.pi * t * many))
        s_ = np.linspace(0, 1, n)[:, None]
        reach = 1 - deep * ray
        g = a_ + (b_ - a_) * (s_ * reach)[..., None] + out_ * (folds * np.cos(2 * np.pi * t * many) * s_)[..., None]
        sh = Sheet(g, slot, False, skin="head")
        return [coloured(Solid(g.reshape(-1, 3) + off, sh.faces()[:, ::o], slot, None, sh.uv.reshape(-1, 2), "head"), np.repeat(s_.ravel(), m)) for o, off in ((1, 0), (-1, -np.asarray(out_) * .012))] + \
            [cord(a_[k * 8] + (b_[k * 8] - a_[k * 8]) * s_ * .98 + out_ * folds * s_, np.linspace(.022, .008, n), slot, "head", 6) for k in range(many + 1)]
    made += fin([(0, 9.28, .10), (0, 9.36, -.30), (0, 9.22, -.80), (0, 8.70, -1.32), (0, 8.1, -1.60)], [(0, 9.66, -.10), (0, 10.24, -.72), (0, 10.10, -1.42), (0, 9.35, -2.02), (0, 8.4, -2.05)], 11, out_=V(1, 0, 0))
    made += pair(fin([(1.10, 7.75, -.62), (1.14, 7.4, -.60), (1.12, 7.0, -.62), (1.06, 6.72, -.66)], [(1.62, 8.10, -.98), (1.78, 7.50, -1.05), (1.70, 6.90, -1.02), (1.40, 6.42, -.95)], 6, out_=V(.3, 0, 1)))
    return made


def welding():
    """A welder's shield of sheet steel, with a dark window in a frame, on a band of leather."""
    def at(u, y):
        a = np.asarray(u) / 1.05
        t = ss(8.15, 9.05, y)
        r = 1.13 - .10 * (7.4 - y) * (y < 7.4) * .25
        z0 = -.10 - .22 * ss(7.2, 6.0, y)
        k = 1 - .52 * t ** 2
        return np.stack([r * np.sin(a) * (1 - .10 * t ** 2), np.broadcast_to(y, np.shape(a)) - .12 * t * (1 - np.cos(a)), z0 + (r * np.cos(a) * 1.04 + .10) * k - .05 * t], -1)
    window = lambda u, y: np.maximum(abs(u) - .46, abs(y - 7.36) - .25)
    edge = halves([(0, 8.98), (.6, 8.98), (1.15, 8.86), (1.52, 8.55), (1.66, 8.0), (1.68, 7.2), (1.62, 6.4), (1.50, 6.0), (1.0, 5.92), (0, 5.88)], n=300, corners=(7,))
    f = inside(edge)
    dent = lambda u, y: at(u, y) - out(at, u, y) * (.03 * hill(u, y, -.72, 8.2, .22, .16) + .025 * hill(u, y, .85, 6.6, .3, .2) + .02 * hill(u, y, .55, 8.5, .15, .2))[..., None]
    made = [creased(s, 50) for s in shell(dent, lambda u, y: np.maximum(f(u, y), -window(u, y)), (-1.8, 1.8, 5.8, 9.1), "steel", "inner", .03, .04, rim="steel", r=.026)]
    # The frame: a box that stands out from it, the glass behind a lip.

    def box(wide, tall, z0, z1, slot, r=.05):
        q = ring_of(48, wide, tall, 9.)
        rows = [np.c_[q * k + [0, 7.36], np.full(48, z)] for k, z in ((1, z0), (1, z1 - .02), (.985, z1), (.86, z1), (.85, z1 - .015), (.85, z1 - .10))]
        s = Sheet(np.stack(rows), slot, True, skin="head")
        p, fc = np.stack(rows).reshape(-1, 3), s.faces()
        if ((p - p.mean(0))[:96] * normals(p, fc)[:96]).sum() < 0:
            fc = fc[:, ::-1]
        return creased(Solid(p, fc, slot, None, s.uv[:, :48].reshape(-1, 2), "head"), 30)
    made.append(box(.62, .38, .80, 1.24, "steel"))
    q = np.r_[[[0, 0]], ring_of(48, .54, .33, 9.)]
    j = np.arange(48)
    made.append(Solid(np.c_[q + [0, 7.36], np.r_[1.175, np.full(48, 1.165)]], np.c_[np.zeros(48, int), 1 + j, 1 + (j + 1) % 48], "glass", None, q, "head"))
    for x in (-.565, .565):
        for y in (-.32, .32):
            made.append(lathe([(1e-4, .02), (.02, .018), (.032, .006), (.034, -.01)], V(x, 7.36 + y, 1.24), V(0, 0, 1), "bolt", "head", 12))
    made += pair([lathe([(1e-4, .15), (.10, .145), (.115, .12), (.115, .05), (.06, .045), (.06, -.05)], at(np.array([1.52]), np.array([7.52]))[0], V(1, 0, .05), "bolt", "head", 24)])
    made += [band(7.42, 7.72, .10, .05, .035, "strap"), cord([(1.05, 7.5, -.05), (1.0, 7.55, -.22)], .03, "bolt", "head"), cord([(-1.05, 7.5, -.05), (-1.0, 7.55, -.22)], .03, "bolt", "head")]
    return made


# ---- All of them ---------------------------------------------------------------------------------------------------

WHITE_WORN = ("lacquer", "d9d2c0", "8f7f66", 1.)
# name: how it is made, where it is worn, what it does to the hair, planes that press the hair flat (a place, and the way it is pressed from), and its colours.
MASK = [((0, 7.6, .02), (0, .10, 1))]
THINGS = dict(
    rabbit=(rabbit, HEAD, NEAT | SMOOTH, MASK, dict(
        black=dict(lacquer=("lacquer", "1c1714", "0c0a09"), gilt=("gilt", "c99a45", "4a1c10"), lining=("sack", "7a6a54"), stone=("jewel", "7c1218")),
        white=dict(lacquer=("lacquer", "ddd6c4", "8a7a60", 2.), gilt=("lacquer", "cfc6b0", "8a7a60", 2.), lining=("sack", "7a6a54"), stone=("pearl", "d8cdb8")))),
    bird=(bird, HEAD, NEAT | SMOOTH, MASK, dict(
        white=dict(lacquer=("lacquer", "d8d0be", "8a7a60", 2.), trim=("lacquer", "c9bfa8", "8a7a60", 2.), gilt=("lacquer", "b9ab8e", "7a6a50", 2.), beak=("lacquer", "8f7c62", "ded5c0", 2.), dark=("rubber", "15100d"), plume=("plume", "a69a86", "ece6d8"), lining=("sack", "7a6a54")),
        cyan=dict(lacquer=("lacquer", "0f5a56", "08302f"), trim=("gilt", "b98d42", "4a1c10"), gilt=("gilt", "c99a45", "4a1c10"), beak=("lacquer", "4c4349", "b7adb0"), dark=("rubber", "15100d"), plume=("plume", "0a3f40", "1c9a90"), lining=("sack", "7a6a54")),
        pink=dict(lacquer=("lacquer", "a8566a", "5c2433"), trim=("gilt", "b98d42", "4a1c10"), gilt=("gilt", "c99a45", "4a1c10"), beak=("lacquer", "59434a", "cbb9b4"), dark=("rubber", "15100d"), plume=("plume", "8e3852", "e79aae"), lining=("sack", "7a6a54")))),
    cat=(cat, HEAD, NEAT | SMOOTH, MASK, dict(
        white=dict(lacquer=("lacquer", "ddd6c4", "8a7a60", 2.), gilt=("lacquer", "cfc6b0", "8a7a60", 2.), wire=("steel", "a9a69c", "6b4a30"), lining=("sack", "7a6a54"), stone=("pearl", "d8cdb8")),
        black=dict(lacquer=("lacquer", "1d1613", "0c0908"), gilt=("gilt", "c99a45", "4a1c10"), wire=("metal", "c9a65e"), lining=("sack", "7a6a54"), stone=("jewel", "0f5c3d")))),
    butterfly=(butterfly, HEAD, NEAT | SMOOTH, MASK, dict(
        white=dict(wing=("lacquer", "ddd6c6", "a59a86", 2.), edge=("lacquer", "bcb29c", "7a6a50", 2.), gilt=("lacquer", "cfc6b0", "8a7a60", 2.), spot=("lacquer", "9a968c", "6b6860", 2.), ring=("lacquer", "c9c3b4", "8a7a60", 2.), pupil=("lacquer", "5e5c58", "3a3836", 2.), lining=("sack", "7a6a54")),
        orange=dict(wing=("lacquer", "a4430f", "24100a"), edge=("lacquer", "1c0d08", "0c0604"), gilt=("gilt", "c99a45", "4a1c10"), spot=("lacquer", "d99a3a", "8a5a1c"), ring=("lacquer", "1a5a60", "0c3034"), pupil=("jewel", "5fc4c0"), lining=("sack", "7a6a54")))),
    spider=(spider, HEAD, NEAT | SMOOTH, MASK, dict(
        black=dict(lacquer=("lacquer", "2a1213", "120707"), fan=("satin", "34181a", "34181a"), web=("lacquer", "d9ccb2", "8a7a60", 2.), gilt=("gilt", "c99a45", "4a1c10"), stone=("jewel", "8f0f18"), lining=("sack", "4a3c30")),
        red=dict(lacquer=("lacquer", "8c1018", "3c0609"), fan=("satin", "7e0e15", "7e0e15"), web=("metal", "c9c6bd"), gilt=("metal", "c9c6bd"), stone=("jewel", "0c0c0e"), lining=("sack", "4a3c30")))),
    owl=(owl, HEAD, NEAT | SMOOTH, MASK, dict(
        white=dict(plume=("plume", "a89c88", "efe9dc"), down=("plume", "d8ccb4", "f2ecdf"), felt=("felt", "8a7d68"), ring=("lacquer", "e3dccb", "8a7a60", 2.), beak=("lacquer", "a8573a", "3c2a20"), lining=("sack", "7a6a54")),
        brown=dict(plume=("plume", "4a2c16", "c58a4a"), down=("plume", "a8672c", "e8b46a"), felt=("felt", "4a3320"), ring=("gilt", "c08a3a", "4a1c10"), beak=("lacquer", "2c241e", "0f0c0a"), lining=("sack", "7a6a54")))),
    fish=(fish, HEAD, BALD | NEAT | SMOOTH, [], dict(
        gold=dict(scales=("lacquer", "e0a028", "b8330c"), white=("lacquer", "e9dfc4", "a89470", 2.), dark=("lacquer", "4a1c0c", "1c0a05"), lip=("lacquer", "b8482c", "6a1c10"), fin=("plume", "c8480e", "f2c04a"), lining=("sack", "6a5238")))),
    welding=(welding, HEAD, NEAT | SMOOTH, [((0, 7.72, 0), (0, 1, 0)), ((0, 7.6, .02), (0, .10, 1))], dict(
        steel=dict(steel=("steel", "8c8a86", "5a2f18"), inner=("steel", "2a2826", "1a1614"), glass=("glass", "0c3a1c", "3f9a58"), bolt=("steel", "a8a49c", "5a2f18", .3), strap=("leather", "6b3a18")))),
)


def make(name):
    made, *_ = THINGS[name]
    pieces = {}
    for s in made():
        assert isinstance(s, Solid) and np.isfinite(s.p).all(), (name, s.slot)
        if not hasattr(s, "paint"):
            s.paint = np.zeros(len(s.p))
        if (rows := len(s.uv) - len(s.p)) > 0:                             # what was turned has its seam twice in its map
            s.uv = s.uv.reshape(rows, -1, 2)[:, :-1].reshape(-1, 2)
        assert len(s.uv) == len(s.p) == len(s.paint) and s.f.max() < len(s.p), (name, s.slot)
        pieces.setdefault(s.slot, []).append(s)
    out_ = []
    for slot, group in pieces.items():                                     # one of each stuff, as far as its points can be counted
        parts, n = [[]], 0
        for s in group:
            if n + len(s.p) > 60000:
                parts.append([])
                n = 0
            parts[-1].append(s)
            n += len(s.p)
        for g in parts:
            at = np.cumsum([0] + [len(s.p) for s in g])
            out_.append((slot, np.concatenate([s.p for s in g]), np.concatenate([s.uv for s in g]), np.concatenate([s.f + k for s, k in zip(g, at)]), np.concatenate([s.paint for s in g])))
    return name, out_


def packed(done):
    from director.fit import Packet
    from director.wardrobe import number
    k = Packet()
    k.put(len(THINGS))
    for name, (_, worn, flags, press, colours) in THINGS.items():
        pieces = done[name]
        slots = sorted({p[0] for p in pieces})
        k.text(name, 16)
        k.put(worn, flags, len(press))
        for at, n in press:
            k.real(*at, *unit(np.array(n, float)))
        k.put(len(slots), len(colours))
        for colour, stuff in colours.items():
            k.text(colour, 12)
            for s in slots:
                kind, a, *more = stuff[s]
                b = more[0] if more else a
                k.put(KINDS.index(kind))
                k.real(*number(a), *number(b), more[1] if len(more) > 1 else 1.)
        k.put(1, len(pieces))
        for slot, p, uv, f, paint in pieces:
            k.put(slots.index(slot), len(p), len(f) & 0xffff, len(f) >> 16)
            k.line(p * FINE)
            k.line(uv * 1000)
            k.line(f)
            k.line(np.rint(paint * 255)[:, None])
            k.put(0)
    v = np.concatenate(k.out)
    return b"SST1" + struct.pack("<I", len(v)) + (v & 255).astype("u1").tobytes() + (v >> 8).astype("u1").tobytes()


def main():
    kept = Path("build/cache/things.pickle")
    face([0.], [7.])                                                          # once, before there are many of us
    names = sys.argv[1:] or list(THINGS)
    done = pickle.loads(kept.read_bytes()) if kept.exists() else {}
    with ProcessPoolExecutor(4) as pool:
        for name, pieces in pool.map(make, [n for n in THINGS if n in names or n not in done]):
            done[name] = pieces
            print(f"{name}: {sum(len(p[3]) for p in pieces)} triangles", flush=True)
    kept.write_bytes(pickle.dumps(done))
    data = packed(done)
    Path("local-assets/things.bin").write_bytes(data)
    small = lzma.compress(data, preset=9 | lzma.PRESET_EXTREME)
    Path("assets/things.bin.xz").write_bytes(small)
    print(f"assets/things.bin.xz: {len(small) / 1e6:.2f} MB")


if __name__ == "__main__":
    main()
