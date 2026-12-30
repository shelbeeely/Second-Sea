"""The tailor's tools: a man's and a woman's form on the bones of the one rig, cloth cut on it in sheets, and the drape.
Units are decimetres from the pelvis in the rest pose, as in jack_rig.py: +X to his left, +Y up, +Z ahead."""

from dataclasses import dataclass, field

import numpy as np
from scipy.interpolate import CubicSpline, PchipInterpolator
from scipy.ndimage import map_coordinates
from scipy.sparse import coo_matrix
from scipy.spatial import cKDTree

from director.act_jack import SOLE, ss, unit

NARROW = .38                                    # how much nearer a woman's shoulders are to her spine, each
SCALE = {"m": 1., "f": .93}                     # she is 1.68 m to his 1.80, on the same bones
V = lambda *a: np.array(a, float)


# ---- Forms ---------------------------------------------------------------------------------------------------------

def smin(a, b, k):
    h = np.maximum(k - abs(a - b), 0) / k
    return np.minimum(a, b) - h * h * k * .25


def smax(a, b, k):
    return -smin(-a, -b, k)


def ball(p, at, r):
    q = (p - at) / r
    a, b = np.linalg.norm(q, axis=-1), np.linalg.norm(q / r, axis=-1)
    return a * (a - 1) / np.maximum(b, 1e-6)


def limb(p, keys, steps=26):
    """A round limb along a smooth line through the (x, y, z, radius) of `keys`."""
    keys = np.array(keys, float)
    s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(keys[:, :3], axis=0), axis=1))]
    q = PchipInterpolator(s, keys, axis=0)(np.linspace(0, s[-1], steps))
    out = np.full(p.shape[:-1], 9e9)
    for a, b in zip(q, q[1:]):
        d, v = b[:3] - a[:3], p - a[:3]
        t = np.clip((v @ d) / (d @ d), 0, 1)
        out = np.minimum(out, np.linalg.norm(v - t[..., None] * d, axis=-1) - (a[3] + (b[3] - a[3]) * t))
    return out


def rows(p, keys, square=2.3):
    """A trunk: at each height its half width, its front and its back."""
    keys = np.array(sorted(keys), float)
    y = np.clip(p[..., 1], keys[0, 0], keys[-1, 0])
    a, f, b = np.moveaxis(PchipInterpolator(keys[:, 0], keys[:, 1:], axis=0)(y), -1, 0)
    mid, deep = (f + b) / 2, (f - b) / 2
    r = (abs(p[..., 0] / a) ** square + abs((p[..., 2] - mid) / deep) ** square) ** (1 / square)
    side = (r - 1) * np.minimum(a, deep)
    over = np.maximum(p[..., 1] - keys[-1, 0], keys[0, 0] - p[..., 1])
    return np.maximum(side, over)


TRUNK = {
    "m": [(-1.3, 1.45, .45, -1.35), (-.9, 1.62, .66, -1.62), (-.4, 1.72, .78, -1.70), (.2, 1.66, .85, -1.58), (.9, 1.54, .90, -1.36), (1.6, 1.46, .90, -1.32),
          (2.4, 1.56, .90, -1.56), (3.2, 1.70, .90, -1.84), (3.9, 1.82, .76, -1.98), (4.4, 1.86, .56, -1.96), (4.8, 1.72, .30, -1.84), (5.08, 1.34, .12, -1.70),
          (5.34, .92, -.01, -1.52), (5.6, .66, -.06, -1.36), (5.9, .57, .02, -1.16), (6.35, .56, .12, -1.08)],
    "f": [(-1.3, 1.50, .42, -1.30), (-.9, 1.70, .62, -1.60), (-.45, 1.78, .72, -1.70), (0, 1.74, .78, -1.64), (.5, 1.58, .80, -1.44), (1.05, 1.33, .74, -1.18), (1.6, 1.15, .64, -1.02),
          (2.2, 1.22, .64, -1.16), (2.8, 1.36, .66, -1.42), (3.4, 1.47, .62, -1.60), (4.0, 1.50, .46, -1.64), (4.45, 1.46, .24, -1.58), (4.8, 1.28, .04, -1.46), (5.05, .96, -.12, -1.34),
          (5.3, .64, -.20, -1.20), (5.6, .47, -.17, -1.06), (5.95, .43, -.06, -.98), (6.35, .44, .06, -.96)]}
ARM = {"m": [(1.98, 4.42, -1.06, .60), (2.32, 3.75, -1.12, .52), (2.86, 2.5, -1.12, .47), (3.34, 1.47, -1.22, .38), (3.50, .95, -.82, .42), (3.72, .05, -.18, .30), (3.81, -.42, .22, .27)],
       "f": [(1.98, 4.46, -1.04, .46), (2.28, 3.75, -1.12, .42), (2.84, 2.5, -1.14, .385), (3.30, 1.52, -1.22, .345), (3.50, .95, -.84, .36), (3.72, .05, -.18, .26), (3.81, -.42, .22, .235)]}
ARM_WAY = unit(V(.09, -.47, .40))                                            # from the elbow to the hand at rest
LEG = {"m": [(.92, -.35, -.30, .92), (1.04, -2.0, -.14, .84), (1.18, -3.6, -.08, .64), (1.24, -4.29, -.14, .56), (1.25, -5.5, -.72, .57), (1.25, -7.2, -1.16, .38), (1.25, -8.3, -1.36, .33)],
       "f": [(.90, -.35, -.34, .95), (.99, -1.9, -.16, .80), (1.14, -3.5, -.08, .56), (1.22, -4.29, -.12, .455), (1.24, -5.5, -.74, .475), (1.24, -7.2, -1.16, .285), (1.24, -8.25, -1.34, .235)]}


def grid_net(f, lo, hi, h):
    """Surface nets over a signed distance, put exactly on it. Returns points, outward normals and triangles."""
    n = [int(np.ceil((b - a) / h)) + 1 for a, b in zip(lo, hi)]
    ax = [lo[i] + h * np.arange(n[i]) for i in range(3)]
    g = np.stack([f(np.stack(np.meshgrid([x], ax[1], ax[2], indexing="ij"), -1).reshape(-1, 3)).reshape(n[1], n[2]) for x in ax[0]])
    inside = g < 0
    corner = np.stack([inside[i:n[0] - 1 + i, j:n[1] - 1 + j, k:n[2] - 1 + k] for i in (0, 1) for j in (0, 1) for k in (0, 1)])
    cell = np.argwhere(~(corner.all(0) | ~corner.any(0)))
    number = -np.ones([m - 1 for m in n], int)
    number[tuple(cell.T)] = np.arange(len(cell))
    total, cuts = np.zeros((len(cell), 3)), np.zeros(len(cell))
    for a in range(8):
        for bit in (1, 2, 4):
            if a & bit:
                continue
            ca, cb = V(a & 1, a >> 1 & 1, a >> 2), V((a | bit) & 1, (a | bit) >> 1 & 1, (a | bit) >> 2)
            ga, gb = g[tuple((cell + ca.astype(int)).T)], g[tuple((cell + cb.astype(int)).T)]
            on = (ga < 0) != (gb < 0)
            t = np.where(on, ga / np.where(on, ga - gb, 1), 0)
            total += on[:, None] * (ca + (cb - ca) * t[:, None])
            cuts += on
    p = np.array(lo) + h * (cell + total / cuts[:, None])

    def slope(q):
        e = .02
        return unit(np.stack([f(q + e * d) - f(q - e * d) for d in np.eye(3)], -1))
    for _ in range(3):
        p = p - .8 * f(p)[:, None] * slope(p)
    faces = []
    for a in range(3):
        b, c = (a + 1) % 3, (a + 2) % 3
        cut = np.argwhere(np.diff(inside.astype(int), axis=a) != 0)
        cut = cut[(cut[:, b] > 0) & (cut[:, c] > 0) & (cut[:, b] < n[b] - 1) & (cut[:, c] < n[c] - 1)]
        out = ~inside[tuple((cut + np.eye(3, dtype=int)[a]).T)]
        ring = [number[tuple((cut - i * np.eye(3, dtype=int)[b] - j * np.eye(3, dtype=int)[c]).T)] for i, j in ((0, 0), (1, 0), (1, 1), (0, 1))]
        q = np.stack(ring, 1)
        q = np.where(out[:, None], q, q[:, ::-1])
        faces += [q[:, [0, 1, 2]], q[:, [0, 2, 3]]]
    return p, slope(p), np.concatenate(faces)


class Form:
    """The body the clothes are cut on, `sex` m or f."""

    def __init__(self, sex):
        self.sex, self.w = sex, sex == "f"
        inwards = V(NARROW * self.w, 0, 0, 0)
        self.arm = [V(*k) - inwards for k in ARM[sex]]
        self.legs = [V(*k) for k in LEG[sex]]
        self.p, self.n, self.f = grid_net(self.whole, (-4.4, -8.5, -2.4), (4.4, 6.3, 1.7), .10)
        self.tree = cKDTree(self.p)

    def trunk(self, p):
        """Without arms and legs. Shirts, jackets and bodices are cut on this."""
        q = np.stack([abs(p[..., 0]), p[..., 1], p[..., 2]], -1)
        d = rows(q, TRUNK[self.sex])
        if self.w:
            d = smin(d, ball(q, V(.66, 3.32, .42), V(.60, .60, .66)), .42)
            d = smin(d, ball(q, V(1.44, 4.52, -.94), V(.50, .50, .46)), .5)
            d = smin(d, ball(q, V(.80, -.55, -1.10), V(.86, .80, .86)), .4)
        else:
            d = smin(d, ball(q, V(.82, 3.75, .30), V(.80, .62, .62)), .4)
            d = smin(d, ball(q, V(1.92, 4.46, -1.02), V(.62, .64, .62)), .6)
            d = smin(d, ball(q, V(.78, -.55, -1.00), V(.80, .80, .80)), .4)
        return d

    def block(self, wide=0., square=0.):
        """What a set-in sleeve joins on to: the trunk with flat shoulders that end where the arm begins."""
        x = 1.60 - .34 * self.w + wide

        def sdf(p):
            q = np.stack([abs(p[..., 0]), p[..., 1], p[..., 2]], -1)
            d = rows(q, TRUNK[self.sex])
            yoke = limb(q, [(.55, 5.02 - .10 * self.w, -.80, .34), (1.1, 4.86 + square * .5, -.92, .37), (x, 4.62 + square, -1.0, .40)], 8)
            d = smin(d, yoke, .4)
            if self.w:
                d = smin(d, ball(q, V(.66, 3.32, .42), V(.60, .60, .66)), .42)
            else:
                d = smin(d, ball(q, V(.82, 3.75, .30), V(.80, .62, .62)), .4)
            return smin(d, ball(q, V(.80, -.55, -1.08), V(.82, .80, .84)), .4)
        return sdf

    def leg(self, p):
        return limb(np.stack([abs(p[..., 0]), p[..., 1], p[..., 2]], -1), self.legs)

    def lower(self, p):
        return smin(self.trunk(p), self.leg(p), .35)

    def arms(self, p):
        return limb(np.stack([abs(p[..., 0]), p[..., 1], p[..., 2]], -1), self.arm)

    def whole(self, p):
        return smin(self.lower(p), self.arms(p), .22)


def cast(sdf, o, d, ease=0., far=4.2, steps=90):
    """How far along each ray the surface is, `ease` off the form: the last way out."""
    o, d = np.broadcast_arrays(np.asarray(o, float), d)
    ease = np.broadcast_to(ease, d.shape[:-1])
    t = np.linspace(.02, far, steps)
    g = np.stack([sdf(o + d * k) - ease for k in t], 0)
    last = steps - 1 - np.argmax((g < 0)[::-1], 0)
    last = np.minimum(np.where((g < 0).any(0), last, 0), steps - 2)
    a, b = t[last], t[last + 1]
    for _ in range(14):
        m = (a + b) / 2
        low = sdf(o + d * m[..., None]) < ease
        a, b = np.where(low, m, a), np.where(low, b, m)
    return (a + b) / 2


# ---- Cloth ---------------------------------------------------------------------------------------------------------

@dataclass
class Sheet:
    """Cloth in rows (along `v`) of `u`. `closed` where its last column meets its first."""
    p: np.ndarray
    slot: str
    closed: bool = False
    uv: np.ndarray = None
    skin: object = "trunk"                       # what it moves with: "trunk", "arm", "leg", "foot", "skirt", "head", or another piece
    flip: bool = False
    play: tuple = None                           # as cloth in motion: which layer it is, from within, and `loose(p)`, how far it may go from where the bones have it

    def __post_init__(self):
        if self.uv is None:
            self.uv = lengths(self.p, self.closed)

    @property
    def shape(self):
        return self.p.shape[:2]

    def index(self):
        n, m = self.shape
        i = np.arange(n * m).reshape(n, m)
        return np.c_[i, i[:, :1]] if self.closed else i

    def faces(self):
        i = self.index()
        a, b, c, d = i[:-1, :-1], i[:-1, 1:], i[1:, 1:], i[1:, :-1]
        odd = (np.add.outer(np.arange(a.shape[0]), np.arange(a.shape[1])) & 1).astype(bool)
        t = np.where(odd[..., None, None], np.stack([np.stack([a, b, c], -1), np.stack([a, c, d], -1)], -2), np.stack([np.stack([a, b, d], -1), np.stack([b, c, d], -1)], -2)).reshape(-1, 3)
        return t[:, ::-1] if self.flip else t

    def normals(self):
        return normals(self.p.reshape(-1, 3), self.faces()).reshape(self.p.shape)

    def at(self, u, v, off=0.):
        """Places on it; `u` and `v` go from 0 to 1. `off` is out from it."""
        n, m = self.shape
        p, q = self.p, self.normals()
        if self.closed:
            p, q = (np.concatenate([a, a[:, :1]], 1) for a in (p, q))
            u = np.asarray(u) % 1.0000001
        v, u, off = np.broadcast_arrays(np.asarray(v, float) * (n - 1), np.asarray(u, float) * (p.shape[1] - 1), np.asarray(off, float))
        take = lambda a: np.stack([map_coordinates(a[..., k], [v.ravel(), u.ravel()], order=1, mode="nearest") for k in range(3)], -1)
        return (take(p) + unit(take(q)) * off.reshape(-1, 1)).reshape(*u.shape, 3)

    def finer(self, k=2):
        """The same sheet with `k` times as many threads, through its own points."""
        n, m = self.shape
        down = np.linspace(0, n - 1, (n - 1) * k + 1)
        over = np.arange(m * k) / k if self.closed else np.linspace(0, m - 1, (m - 1) * k + 1)
        p = CubicSpline(np.arange(n), self.p, axis=0)(down)
        self.p = (CubicSpline(np.arange(m + 1), np.concatenate([p, p[:, :1]], 1), axis=1, bc_type="periodic") if self.closed else CubicSpline(np.arange(m), p, axis=1))(over)
        c = np.meshgrid(down, np.r_[over, m] if self.closed else over, indexing="ij")
        self.uv = np.stack([map_coordinates(self.uv[..., i], c, order=1, mode="nearest") for i in (0, 1)], -1)
        return self


def lengths(p, closed=False):
    """How far each thread has come across and along, in decimetres of cloth, from the middle row and column."""
    p = np.concatenate([p, p[:, :1]], 1) if closed else p                # the seam is there twice, with the cloth's two ends
    across = np.linalg.norm(np.diff(p, axis=1), axis=2)
    along = np.linalg.norm(np.diff(p, axis=0), axis=2)
    u = np.concatenate([np.zeros((len(p), 1)), np.cumsum(across, 1)], 1)
    v = np.concatenate([np.zeros((1, p.shape[1])), np.cumsum(along, 0)], 0)
    return np.stack([u - u.mean(1, keepdims=True), np.broadcast_to(v.mean(1, keepdims=True), v.shape)], -1)


def normals(p, f):
    d = np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]])
    return unit(np.stack([np.bincount(f.ravel(), np.repeat(d[:, k], 3), len(p)) for k in range(3)], 1) + 1e-12)


def colours(pairs, n):
    """Threads in groups that share no point, so each group can be drawn tight at once."""
    out, left = [], np.arange(len(pairs))
    rng = np.random.default_rng(5)
    while len(left):
        order = left[rng.permutation(len(left))]
        rank = np.full(n, len(order))
        for side in (0, 1):
            np.minimum.at(rank, pairs[order, side], np.arange(len(order)))
        mine = (rank[pairs[order, 0]] == np.arange(len(order))) & (rank[pairs[order, 1]] == np.arange(len(order)))
        out.append(order[mine])
        left = order[~mine]
    return out


def drape(sheet, solid, ease=.03, seconds=1.2, stretch=(1., 1.), stiff=.05, weight=98.1, pins=None, soft=None, rounds=10, stay=None, cling=0.):
    """Let the sheet hang. `solid` is (points, normals) it cannot go into; `stretch` how much longer than it lies its cloth
    is, across and along; `stiff` how much it resists a fold; `pins` what does not move, `soft` how far the rest may go from where it was cut."""
    n, m = sheet.shape
    x = sheet.p.reshape(-1, 3).copy()
    first = x.copy()
    i = sheet.index()
    runs = [(i[:, :-1], i[:, 1:], stretch[0], 1.), (i[:-1], i[1:], stretch[1], 1.), (i[:-1, :-1], i[1:, 1:], None, .35), (i[:-1, 1:], i[1:, :-1], None, .35),
            (i[:, :-2], i[:, 2:], stretch[0], stiff), (i[:-2], i[2:], stretch[1], stiff)]
    pairs, rest, firm = [], [], []
    for a, b, k, s in runs:
        a, b = a.ravel(), b.ravel()
        far = np.linalg.norm(x[a] - x[b], axis=1)
        pairs.append(np.c_[a, b])
        rest.append(far * (np.mean(stretch) if k is None else k))
        firm.append(np.full(len(a), s))
    pairs, rest, firm = np.concatenate(pairs), np.concatenate(rest), np.concatenate(firm)
    free = np.ones(len(x)) if pins is None else 1. - np.asarray(pins, float).ravel()
    groups = [(pairs[g, 0], pairs[g, 1], rest[g], firm[g] / np.maximum(free[pairs[g, 0]] + free[pairs[g, 1]], 1e-9)) for g in colours(pairs, len(x))]
    at, nor = solid
    tree = cKDTree(at)
    v, dt = np.zeros_like(x), 1 / 90
    for step in range(int(seconds / dt)):
        old = x.copy()
        v[:, 1] -= weight * dt
        v *= .965 if step < seconds / dt * .75 else .88
        x = x + v * dt * free[:, None]
        if step % 3 == 0:
            near = tree.query(x, workers=-1)[1]
        for _ in range(rounds):
            for a, b, r, f in groups:
                d = x[a] - x[b]
                far = np.sqrt((d * d).sum(1)) + 1e-9
                push = d * ((r - far) / far * f)[:, None]
                x[a] += push * free[a][:, None]
                x[b] -= push * free[b][:, None]
        d = ((x - at[near]) * nor[near]).sum(1)
        hit = np.maximum(0, ease - d) * (free > 0)
        x += nor[near] * hit[:, None]
        if soft is not None:
            off = x - first
            far = np.linalg.norm(off, axis=1) + 1e-9
            x = first + off * np.minimum(1, np.asarray(soft).ravel() / far)[:, None]
        v = (x - old) / dt
        v[hit > 0] *= .6
        fast = np.linalg.norm(v, axis=1)
        v *= np.minimum(1, 60 / np.maximum(fast, 1e-9))[:, None]
    sheet.p = x.reshape(sheet.p.shape)
    return sheet


# ---- Cuts ----------------------------------------------------------------------------------------------------------

CHEST = 3.5                                      # above this the rays of a trunk fan out from one place, over the shoulders to the neck


def on_trunk(form, turn, y, ease, sdf=None):
    """Where a level ray at `turn` (0 ahead, + to the left) leaves the trunk."""
    turn, y = np.broadcast_arrays(np.asarray(turn, float), np.asarray(y, float))
    o = np.stack([0 * y, y, np.full(y.shape, -.42)], -1)
    d = np.stack([np.sin(turn), 0 * turn, np.cos(turn)], -1)
    return o + d * cast(sdf or form.trunk, o, d, ease)[..., None]


def bodice(form, turns, hem, neck, ease, rows=(26, 22), sdf=None, hang=0.):
    """A sheet round the trunk. `turns` [row fraction] -> columns, `hem` the height of its lower edge at each column, `neck` the point its
    upper edge comes to there. `ease(turn, y)` is how far off the form it is cut."""
    low, high = rows
    n = low + high
    s = np.linspace(0, 1, n)
    turn = turns(s)                                                     # [row, column]
    m = turn.shape[1]
    hem = np.broadcast_to(hem, m)
    out = np.empty((n, m, 3))
    y = hem + (CHEST - hem) * (np.arange(low) / low)[:, None]
    out[:low] = on_trunk(form, turn[:low], np.maximum(y, -1.05), ease(turn[:low], y), sdf)
    out[:low, :, 1] = y
    if hang:                                                            # below the hips it falls straight, or by `hang` a row wider
        o = V(0, 0, -.42)
        r = np.linalg.norm((out[:low] - o) * [1, 0, 1], axis=2)
        k = r.copy()
        for i in range(low - 2, -1, -1):
            k[i] = np.where(y[i] < .4, np.maximum(k[i], k[i + 1] * hang), k[i])
        out[:low, :, [0, 2]] = o[[0, 2]] + (out[:low] - o)[:, :, [0, 2]] * (k / r)[..., None]
    c = V(0, CHEST, -.42)
    k = np.linspace(0, 1, high)[:, None, None]
    level = np.stack([np.sin(turn[low:]), 0 * turn[low:], np.cos(turn[low:])], -1)
    to = unit(neck(turn[low:]) - c)
    angle = np.arccos(np.clip((level * to).sum(-1, keepdims=True), -1, 1))
    d = (np.sin((1 - k) * angle) * level + np.sin(k * angle) * to) / np.maximum(np.sin(angle), 1e-6)
    guess = c + d * 1.4
    out[low:] = c + d * cast(sdf or form.trunk, np.broadcast_to(c, d.shape), d, ease(turn[low:], guess[..., 1]))[..., None]
    return out


def tube(path, wide, deep, m, roll=0., steps=None, turn0=0., ahead=V(0, 0, 1)):
    """Rounds of a sleeve or a leg along `path`. `wide` and `deep` are its half widths across and ahead at each point of the path."""
    path = np.array(path, float)
    n = steps or len(path)
    s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))]
    at = np.linspace(0, s[-1], n)
    c = CubicSpline(s, path)
    p, d = c(at), unit(c(at, 1))
    wide, deep = (np.interp(at, s, np.broadcast_to(k, len(path))) for k in (wide, deep))
    z = unit(ahead - d * (d @ ahead)[:, None])
    x = np.cross(z, d)
    a = turn0 + np.arange(m) / m * 2 * np.pi
    return p[:, None] + (np.sin(a)[None, :, None] * x[:, None]) * wide[:, None, None] + (np.cos(a)[None, :, None] * z[:, None]) * deep[:, None, None], p, d


@dataclass
class Solid:
    """Anything that is not a sheet: triangles with their normals."""
    p: np.ndarray
    f: np.ndarray
    slot: str
    n: np.ndarray = None
    uv: np.ndarray = None
    skin: object = "trunk"
    w: tuple = field(default=None)

    def __post_init__(self):
        self.p, self.f = np.asarray(self.p, float), np.asarray(self.f, int)
        if self.n is None:
            self.n = normals(self.p, self.f)
        if self.uv is None:
            self.uv = np.stack([self.p[:, 0], self.p[:, 1]], 1)


def join(solids):
    at = np.cumsum([0] + [len(s.p) for s in solids])
    return Solid(np.concatenate([s.p for s in solids]), np.concatenate([s.f + k for s, k in zip(solids, at)]), solids[0].slot,
                 np.concatenate([s.n for s in solids]), np.concatenate([s.uv for s in solids]), solids[0].skin)


def cord(path, r, slot, skin="trunk", sides=6, flat=1., normal=None, closed=False):
    """A round (or, with `flat`, a flattened) cord along a path: piping, a seam, a frame, a lace."""
    path = np.array(path, float)
    n = len(path)
    d = unit(np.roll(path, -1, 0) - np.roll(path, 1, 0)) if closed else unit(np.gradient(path, axis=0) + 1e-12)
    if normal is None:
        up = np.empty_like(d)
        ref = V(0, 1, 0) if abs(d[0, 1]) < .9 else V(1, 0, 0)
        for i in range(n):
            ref = unit(ref - d[i] * (ref @ d[i]))
            up[i] = ref
    else:
        up = unit(normal - d * (normal * d).sum(1, keepdims=True))
    side = np.cross(d, up)
    a = np.arange(sides) / sides * 2 * np.pi
    r = np.broadcast_to(r, n)
    out = np.cos(a)[None, :, None] * side[:, None] + np.sin(a)[None, :, None] * up[:, None] * flat
    nor = unit(np.cos(a)[None, :, None] * side[:, None] * flat + np.sin(a)[None, :, None] * up[:, None])
    p = path[:, None] + out * r[:, None, None]
    i = np.arange(n * sides).reshape(n, sides)
    i = np.c_[i, i[:, :1]]
    if closed:
        i = np.r_[i, i[:1]]
    f = np.concatenate([np.stack([i[:-1, :-1], i[:-1, 1:], i[1:, 1:]], -1).reshape(-1, 3), np.stack([i[:-1, :-1], i[1:, 1:], i[1:, :-1]], -1).reshape(-1, 3)])
    if not closed:
        cap = np.arange(1, sides - 1)
        f = np.concatenate([f, np.stack([0 * cap, cap + 1, cap], 1), np.stack([0 * cap, cap, cap + 1], 1) + (n - 1) * sides])
    s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))]
    uv = np.stack(np.broadcast_arrays(a[None] / (2 * np.pi) * r[:, None] * 6, s[:, None]), -1).reshape(-1, 2)
    return Solid(p.reshape(-1, 3), f, slot, nor.reshape(-1, 3), uv, skin)


def lathe(profile, at, axis, slot, skin="trunk", m=20, across=None):
    """`profile` of (radius, height) turned round `axis`."""
    prof = np.array(profile, float)
    y = unit(np.asarray(axis, float))
    x = unit(np.cross(V(0, 1, 0) if abs(y[1]) < .9 else V(1, 0, 0), y)) if across is None else unit(across - y * (across @ y))
    z = np.cross(x, y)
    a = np.arange(m) / m * 2 * np.pi
    p = np.asarray(at) + (np.cos(a)[None, :, None] * x + np.sin(a)[None, :, None] * z) * prof[:, 0, None, None] + y * prof[:, 1, None, None]
    s = Sheet(p, slot, True, flip=False)
    f = s.faces()
    q = p.reshape(-1, 3)
    n = normals(q, f)
    if ((q - np.asarray(at)) * n).sum() < 0:
        f, n = f[:, ::-1], -n
    return Solid(q, f, slot, n, s.uv.reshape(-1, 2), skin)
