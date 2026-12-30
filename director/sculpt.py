"""The tools for what director/masks.py, hats.py and props.py make: a map of the face to lay a mask on, sheets with a
thickness, raised lines, feathers, petals. Units are those of tailor.py. A mask is a sheet over a map (u, y): u goes round
the head, y up."""

from pathlib import Path

import numpy as np
from scipy.interpolate import PchipInterpolator, splev, splprep
from scipy.ndimage import distance_transform_edt, gaussian_filter, grey_closing, grey_dilation, map_coordinates
from scipy.spatial import cKDTree

from director.act_jack import ss, unit
from director.tailor import Sheet, Solid, V, cord, lathe, normals

EYE = V(.352, 7.315)
BACK, ROUND = -.35, .95                                                    # the line down through the skull that a mask goes round, and how much u there is to an angle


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


def feather(root, way, face_, long, wide, bend=.25, slot="plume", rng=None, n=13, tip=.35, twist=0., number=0, sway=0., sharp=False):
    """A feather: from `root` along `way`, its good side towards `face_`. It bends away from that, and its vane has parted here and there."""
    way = unit(np.asarray(way, float))
    up = unit(face_ - way * (np.asarray(face_) @ way))
    side = np.cross(way, up)
    s = np.linspace(0, 1, n)
    rachis = root + way * (s * long)[:, None] - up * (bend * long * s ** 2)[:, None] + side * (sway * long * s ** 2)[:, None]
    w = wide * np.minimum(1, (s / .16) ** .6) * np.where(s > 1 - tip, np.sqrt(np.maximum(0, 1 - ((s - 1 + tip) / tip) ** 2)), 1) * (.86 + .14 * np.sin(np.pi * s))
    if sharp:                                                              # like the blade of a spear
        w = wide * np.minimum(1, (s / .18) ** .6) * (1 - ss(.42, 1.02, s)) ** .8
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


def lump(p, size, seed=1):
    """Soft unevenness about `size` across, from -1 to 1: paper, felt and cloth are never flat."""
    rng = np.random.default_rng(seed)
    p = np.asarray(p, float)
    out_ = 0
    for _ in range(7):
        out_ = out_ + np.sin(p @ (unit(rng.normal(size=p.shape[-1])) * (2 * np.pi / size * rng.uniform(.6, 1.5))) + rng.uniform(0, 7))
    return out_ / 4.2


def skin_of(g, slot, away=None, paint=None, flip=None):
    """A grid of places as triangles whose good side looks away from `away`. Where it goes round, its last column lies on its first."""
    g = np.asarray(g, float)
    s = Sheet(g, slot, False, skin="head")
    p, f = g.reshape(-1, 3), s.faces()
    if flip is None:
        flip = ((p - (p.mean(0) if away is None else np.asarray(away, float))) * normals(p, f)).sum() < 0
    q = Solid(p, f[:, ::-1] if flip else f, slot, None, s.uv.reshape(-1, 2), "head")
    return q if paint is None else coloured(q, np.broadcast_to(paint, g.shape[:2]).ravel())


def grid_normals(g, away=None):
    """Which way is out on such a grid."""
    round_ = np.abs(g[:, 0] - g[:, -1]).max() < 1e-6
    s = Sheet(g[:, :-1], "", True) if round_ else Sheet(g, "", False)
    n = s.normals()
    n = np.concatenate([n, n[:, :1]], 1) if round_ else n
    return -n if ((g - (g.reshape(-1, 3).mean(0) if away is None else np.asarray(away, float))) * n).sum() < 0 else n


def plate(g, thick, slot, lining=None, away=None, paint=None, edge=None):
    """Such a grid with a thickness: its lining, and its edges closed or, with `edge` = (stuff, radius), bound."""
    g = np.asarray(g, float)
    n = grid_normals(g, away)
    h = g - n * thick
    round_ = np.abs(g[:, 0] - g[:, -1]).max() < 1e-6
    outer = skin_of(g, slot, away, paint)
    f = Sheet(g, slot, False).faces()
    inner = Solid(h.reshape(-1, 3), outer.f[:, ::-1], lining or slot, None, outer.uv, "head")
    if lining is None and paint is not None:
        inner.paint = outer.paint
    made = [outer, inner]
    rows = [(g[i], h[i]) for i in (0, -1)] + ([] if round_ else [(g[:, i], h[:, i]) for i in (0, -1)])
    for a, b in rows:
        if np.linalg.norm(np.ptp(a, axis=0)) < 1e-3:
            continue
        if edge:
            made.append(cord(even((a + b) / 2, .035, False) if not round_ else even(((a + b) / 2)[:-1], .035, True), edge[1], edge[0], "head", 7, closed=round_))
            continue
        q = np.stack([a, (a + b) / 2, b])
        s = skin_of(q, slot, flip=False)
        m = normals(s.p, s.f)[len(a) + len(a) // 2]
        k = len(a) // 2
        within = g[1, k] - g[0, k] if a is rows[0][0] else g[-2, k] - g[-1, k] if a is rows[1][0] else g[len(a) // 2, 1] - g[len(a) // 2, 0] if a is rows[2][0] else g[len(a) // 2, -2] - g[len(a) // 2, -1]
        if m @ within > 0:
            s.f = s.f[:, ::-1]
        made.append(s)
    return made


def turns(m=97, start=np.pi):
    """All the way round, from behind."""
    return np.linspace(start, start + 2 * np.pi, m)


def around_rows(rows, n=40, m=97, a=None):
    """A grid from rows of (half width, height, half depth, ahead), smoothly from one to the next. Also at which angle each column is."""
    r = np.array(rows, float)
    t = np.r_[0, np.cumsum(np.linalg.norm(np.diff(r, axis=0), axis=1))]
    r = PchipInterpolator(t, r, axis=0)(np.linspace(0, t[-1], n))
    a = turns(m) if a is None else a
    return np.stack(np.broadcast_arrays(r[:, :1] * np.sin(a), r[:, 1:2], r[:, 2:3] * np.cos(a) + r[:, 3:]), -1), a


def slab(outline, thick, slot, bevel=.02, frame=None):
    """A flat piece cut to an outline (x, y), `thick` deep behind it, its edges a little round. `frame`: (where, x, y, out)."""
    q = np.asarray(outline, float)
    if ((q - q.mean(0))[:, 0] * np.roll(q - q.mean(0), -1, 0)[:, 1] - (q - q.mean(0))[:, 1] * np.roll(q - q.mean(0), -1, 0)[:, 0]).sum() < 0:
        q = q[::-1]
    m = len(q)
    t = unit(np.roll(q, -1, 0) - np.roll(q, 1, 0))
    into = np.c_[-t[:, 1], t[:, 0]]
    rows = [np.c_[q + into * b, np.full(m, z)] for b, z in ((bevel, 0), (bevel * .3, -bevel * .3), (0, -bevel), (0, -thick + bevel), (bevel * .3, -thick + bevel * .3), (bevel, -thick))]
    p = np.concatenate(rows + [[np.r_[q.mean(0), 0]], [np.r_[q.mean(0), -thick]]])
    j = np.arange(m)
    k = (j + 1) % m
    f = [np.r_[np.c_[i * m + j, (i + 1) * m + j, (i + 1) * m + k], np.c_[i * m + j, (i + 1) * m + k, i * m + k]] for i in range(5)]
    f = np.concatenate(f + [np.c_[np.full(m, 6 * m), j, k], np.c_[np.full(m, 6 * m + 1), 5 * m + k, 5 * m + j]])
    uv = p[:, :2] + np.c_[p[:, 2] * 0, p[:, 2]]
    if frame is not None:
        o, x, y, z = (np.asarray(v, float) for v in frame)
        p = o + p[:, :1] * x + p[:, 1:2] * y + p[:, 2:] * z
        if np.cross(x, y) @ z < 0:
            f = f[:, ::-1]
    return Solid(p, f, slot, None, uv, "head")


def petals(at, out_, layers, slot, rng, tip=.0):
    """A flower: `layers` of (how many, how long, how wide, how far it has opened, how high it stands), from its heart outwards."""
    out_ = unit(np.asarray(out_, float))
    x = unit(np.cross(V(0, 1, 0) if abs(out_[1]) < .9 else V(0, 0, 1), out_))
    y = np.cross(out_, x)
    made = []
    t, w = np.linspace(0, 1, 11), np.linspace(-1, 1, 9)
    start = 0.
    for many, long, wide, opened, high in layers:
        start += 2.4
        for i in range(many):
            a = start + 2 * np.pi * i / many + rng.normal(0, .06)
            d, s = x * np.cos(a) + y * np.sin(a), y * np.cos(a) - x * np.sin(a)
            o = opened + rng.normal(0, .06)
            bend = np.linspace(-.35, .45, 11) + o                           # it rises from the heart, and its end turns out
            run = np.c_[np.r_[0, np.cumsum(np.sin(bend)[1:])], np.r_[0, np.cumsum(np.cos(bend)[1:])]] * long * rng.uniform(.92, 1.06) / 10
            half = wide * np.sin(np.pi * np.clip(t * .80 + .10, 0, 1)) ** .7 * np.where(t > .55, 1 - tip * (np.maximum(t - .55, 0) / .45) ** 1.6, 1)
            cup = .30 * wide * (1 - .7 * t)
            p = at + out_ * high + d * .02 + (run[:, :1, None] * d + run[:, 1:, None] * out_) + s * (half[:, None] * w)[..., None] \
                + (out_ * np.sin(o) - d * np.cos(o)) * (cup[:, None] * w ** 2 + .05 * wide * np.sin(5 * w + i) * t[:, None] ** 2)[..., None]
            for off, flip in ((0, False), (-.008, True)):
                g = skin_of(p + (out_ * np.sin(o) - d * np.cos(o)) * off, slot, flip=False)
                if (normals(g.p, g.f)[49] @ (out_ * np.sin(o) - d * np.cos(o)) < 0) != flip:
                    g.f = g.f[:, ::-1]
                made.append(coloured(g, np.repeat(t, 9)))
    return made


def folds(a, many, seed):
    """Pleats round a turn, no two alike: narrow ridges and wide hollows, from 0 to 1."""
    rng = np.random.default_rng(seed)
    at = np.sort((np.arange(many) + rng.uniform(-.25, .25, many)) / many) * 2 * np.pi
    d = (np.asarray(a)[..., None] - at + np.pi) % (2 * np.pi) - np.pi
    return (rng.uniform(.5, 1, many) * np.exp(-(d / (2.1 / many)) ** 2)).max(-1)
