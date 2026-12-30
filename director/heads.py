"""The heads, hands and hair of the people in wardrobe.py. His head and hands are the ones of the rig; hers are the same
mesh, gently reshaped, on the same bones. Hair is made of locks: lines that grow out of the scalp and are combed."""

import numpy as np
from scipy.spatial import cKDTree

from director.dress_jack import parts
from director.jack_rig import HEAD
from director.tailor import NARROW, Solid, V, ball, limb, normals, smin, ss, unit

TAU = 2 * np.pi
WRIST = V(3.81, -.53, .35)
HAND = .88                                       # hers, of his
EYE = V(.352, 7.315, .285)                       # the middle of an eyeball, and how big it is
EYEBALL = .205
NECK = .24                                       # how much shorter than his her neck is


def hers(p):
    """Where a point of his head is on hers."""
    p = np.array(p, float)
    x, y, z = p.T
    front = ss(-.1, .35, z)
    s = np.sign(x)
    a = abs(x)
    a = a * (1 - .10 * ss(7.25, 6.45, y) * ss(6.0, 6.3, y) - .025)                                     # a finer jaw
    a = a + .035 * np.exp(-((y - 7.02) / .16) ** 2 - ((a - .60) / .2) ** 2) * front                   # cheekbones
    z = z - .050 * np.exp(-((y - 7.47) / .09) ** 2) * ss(.3, .55, z) * np.exp(-(a / .62) ** 4)        # no brow ridge
    z = z + .045 * np.exp(-((y - 7.90) / .20) ** 2) * front
    nose = np.exp(-(a / .20) ** 4) * ss(6.80, 6.90, y) * ss(7.42, 7.20, y) * ss(.55, .72, z)
    z = z - .085 * nose * np.clip((z - .60) / .28, 0, 1)
    a = a * (1 - .17 * np.exp(-((y - 6.97) / .13) ** 2) * ss(.45, .6, z) * (a < .32))
    y = y + .028 * nose * np.exp(-((y - 6.93) / .10) ** 2)
    # Fuller lips in a smaller mouth.
    m = np.exp(-(a / .34) ** 4 - ((y - 6.575) / .13) ** 4) * front
    y = y + .30 * (y - 6.580) * m
    z = z + .030 * m * np.exp(-((y - 6.575) / .075) ** 2) * np.exp(-(a / .20) ** 2)
    a = a * (1 - .09 * m)
    y = y + .16 * np.maximum(0, a - .10) * m                                                          # and no frown
    # A shorter chin.
    low = ss(6.52, 6.28, y) * ss(5.95, 6.15, y) * front
    y = y + .055 * low
    z = z - .035 * low
    e = np.exp(-((a - .36) / .24) ** 4 - ((y - 7.315) / .15) ** 4) * front                            # larger eyes, a little aslant
    a, y = a + .10 * (a - .36) * e, y + (.13 * (y - 7.315) + .05 * (a - .34)) * e
    ear = ss(.80, .90, a) * np.exp(-((y - 7.05) / .42) ** 4) * ss(.15, -.05, z)
    y, a = y - .14 * (y - 7.05) * ear, a - .30 * (a - .80) * ear
    n = ss(6.45, 6.05, y)                                                                             # her neck
    n = n * (1 - ss(-.02, .25, z) * ss(5.9, 6.3, y))
    a, z = a * (1 - .20 * n), z + (.17 * (-.38 - z)) * n
    return np.stack([s * a, y, z], 1)


def head(rig, sex):
    """The face and the skull, two eyes, and lashes. Paint goes by where a point was on his face."""
    sel = (rig.flags & HEAD) > 0
    piece = parts(rig)[rig.faces[:, 0]]
    size = np.bincount(parts(rig))
    small = size[piece] < 30                                              # his eyes, which were blank
    f = rig.faces[sel & ~small]
    used, f = np.unique(f, return_inverse=True)
    f = f.reshape(-1, 3)
    p = rig.p[used]
    # The same place is several vertices of the mesh, and is to be smooth.
    key, first, weld = np.unique(np.rint(p * 1000).astype(int), axis=0, return_index=True, return_inverse=True)
    f = weld.ravel()[f]
    p = p[first]
    f = f[(f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2])]
    q = hers(p) if sex == "f" else p
    out = [Solid(q, f, "face", None, p[:, :2].copy(), "head")]
    a = EYE.copy()
    if sex == "f":
        a = a + V(.0, .004, 0)
    for e in (1, -1):
        out.append(eyeball(a * V(e, 1, 1), EYEBALL))
    return out, q, f


def eyeball(at, r, m=28, n=14):
    """The front of an eye. Its paint goes by how far a place is from where it looks, in dm."""
    t = np.linspace(0, 1.45, n)
    b = np.arange(m) / m * TAU
    p = np.stack([np.sin(t)[:, None] * np.cos(b), np.sin(t)[:, None] * np.sin(b), np.cos(t)[:, None] + 0 * b], -1) * r
    p[..., 2] += .016 * np.exp(-(t / .30) ** 2)[:, None]                      # the cornea stands out
    i = np.arange(n * m).reshape(n, m)
    i = np.c_[i, i[:, :1]]
    f = np.concatenate([np.stack([i[:-1, :-1], i[1:, :-1], i[1:, 1:]], -1).reshape(-1, 3), np.stack([i[:-1, :-1], i[1:, 1:], i[:-1, 1:]], -1).reshape(-1, 3)])
    q = p.reshape(-1, 3)
    return Solid(q + at, f, "eye", None, q[:, :2].copy(), "head")


def to_her_hand(p):
    """His left hand (or, mirrored, his right) as hers: smaller, and at the end of her arm."""
    s = np.where(p[:, :1] > 0, 1., -1.) * V(1, 0, 0) + V(0, 1, 1)
    q = WRIST + (p * s - WRIST) * HAND - V(NARROW, 0, 0)
    return q * s


def wristed(p, sex):
    """Both hands, with the first of the forearm drawn in to meet a bare arm or a cuff."""
    s = np.where(p[:, :1] > 0, 1., -1.) * V(1, 0, 0) + V(0, 1, 1)
    q, way = p * s, unit(V(.09, -.47, .40))
    axis = V(3.79, -.42, .26) + way * ((q - V(3.79, -.42, .26)) @ way)[:, None]
    q = axis + (q - axis) * (1 - .26 * ss(-.62, -.16, q[:, 1]))[:, None]
    return to_her_hand(q * s) if sex == "f" else q * s


# ---- Hair ----------------------------------------------------------------------------------------------------------

SKULL, ROUND = V(0, 7.50, -.46), V(.90, 1.17, 1.10)                          # the egg the hair lies on


def hairline(phi, sex):
    """How low hair grows at the turn `phi` (0 ahead, pi behind) round the head."""
    d = np.degrees(phi)
    if sex == "f":
        return np.interp(d, [0, 25, 45, 58, 72, 84, 96, 112, 135, 180], [8.02, 8.02, 7.92, 7.66, 7.42, 7.20, 7.22, 6.98, 6.66, 6.42])
    return np.interp(d, [0, 20, 38, 50, 62, 74, 82, 92, 104, 125, 150, 180], [8.00, 8.02, 8.10, 7.92, 7.56, 7.32, 7.05, 6.98, 7.18, 6.80, 6.48, 6.38])


def bearing(p):
    return np.arctan2(abs(p[..., 0]), p[..., 2] + .50)


class Scalp:
    def __init__(self, sex, p, f, rng):
        self.sex, self.p, self.f, self.n = sex, p, f, normals(p, f)
        self.tree = cKDTree(p)
        self.rng = rng

    def grows(self, p, more=0.):
        return p[..., 1] - hairline(bearing(p), self.sex) + more

    def roots(self, n, more=0.):
        """`n` places on it, evenly, and which way is out there."""
        a, b, c = (self.p[self.f[:, k]] for k in range(3))
        area = np.linalg.norm(np.cross(b - a, c - a), axis=1) * (self.grows((a + b + c) / 3, more + .25) > 0)
        k = self.rng.choice(len(area), int(n * 1.7), p=area / area.sum())
        u, v = self.rng.random((2, len(k), 1))
        flip = u + v > 1
        u, v = np.where(flip, 1 - u, u), np.where(flip, 1 - v, v)
        q = a[k] + (b - a)[k] * u + (c - a)[k] * v
        q = q[(self.grows(q, more) > self.rng.random(len(q)) * .05) & ((abs(q[:, 0]) < .885) | (q[:, 1] > 7.45) | (q[:, 2] < -.72))]     # not on an ear
        q = q[:n]
        return q, unit(q - SKULL)

    def off(self, p, d):
        """Keep locks at least `d` off the skull itself; the ears do not count."""
        if not hasattr(self, "bone"):
            k = (abs(self.p[:, 0]) < .87) | (self.p[:, 1] > 7.5) | (self.p[:, 2] < -.75)
            self.bone = cKDTree(self.p[k]), self.p[k], self.n[k]
        tree, q, n = self.bone
        x = p.reshape(-1, 3)
        for _ in range(3):
            k = tree.query(x, 4)[1]
            gap = ((x[:, None] - q[k]) * n[k]).sum(2)
            i = gap.argmax(1)[:, None]
            m = np.take_along_axis(n[k], i[..., None], 1)[:, 0]
            x = x + m * np.maximum(0, np.broadcast_to(d, p.shape[:-1]).ravel() - gap.max(1))[:, None]
        return x.reshape(p.shape)

    def cap(self, thick=.03):
        """The dark of the hair under the locks."""
        g = self.grows(self.p)
        keep = (g[self.f] > .07).all(1) & ~((abs(self.p[self.f][..., 0]).max(1) > .885) & (self.p[self.f][..., 1].min(1) < 7.45) & (self.p[self.f][..., 2].min(1) > -.72))
        used, f = np.unique(self.f[keep], return_inverse=True)
        p = self.p[used] + self.n[used] * (thick * ss(.06, .25, g[used]))[:, None]
        return Solid(p, f.reshape(-1, 3), "scalp", None, None, "head")


def egg(p, falls=False):
    """How far out of the egg a point is, about, and which way is out. `falls`: below its middle it goes straight down."""
    q = p - SKULL
    if falls:
        q = q * np.stack([np.ones(p.shape[:-1]), (q[..., 1] > 0) * 1., np.ones(p.shape[:-1])], -1)
    e = q / ROUND
    r = np.linalg.norm(e, axis=-1, keepdims=True)
    return ((r - 1) * np.linalg.norm(q, axis=-1, keepdims=True) / r)[..., 0], unit(e / ROUND)


def comb(p, way, height, long, steps, falls=False, lift=.18):
    """Lay each lock from its root along the field `way(p)`, over the head at `height(p, s)`, for `long` dm.
    `s` goes from 0 at the root to 1 at the end. Returns [lock][step] points."""
    at = p.copy()
    out = [at.copy()]
    ds = np.broadcast_to(long, len(p)) / (steps - 1)
    for k in range(1, steps):
        s = k / (steps - 1)
        n = egg(at, falls)[1]
        d = way(at)
        d = unit(d - n * (d * n).sum(1, keepdims=True))
        at = at + d * ds[:, None]
        h, n = egg(at, falls)
        at = at + n * ((height(at, s) - h) * min(1, 1 / max(1, steps * lift - k + 1)))[:, None]
        out.append(at.copy())
    return np.stack(out, 1)


def clump(p, rng, groups, much=.6, tip=1.):
    """Draw locks together into wisps towards their ends."""
    mid = p[:, p.shape[1] // 2]
    lead = rng.choice(len(p), groups, replace=False)
    near = lead[cKDTree(mid[lead]).query(mid)[1]]
    s = np.linspace(0, 1, p.shape[1])[None, :, None]
    return p + (p[near] - p) * (much * s ** tip), near


def curl(p, r, turn, steps, inwards=True, sideways=None, tight=.35):
    """Go on from the end of each lock in a curl of radius `r`, through `turn` radians, under or out."""
    end, d = p[:, -1], unit(p[:, -1] - p[:, -3])
    n = egg(end, True)[1] if sideways is None else sideways
    n = unit(n - d * (n * d).sum(1, keepdims=True)) * (-1 if inwards else 1)
    r, turn = np.broadcast_to(r, len(p)), np.broadcast_to(turn, len(p))
    out = [p]
    at = end
    a = np.zeros(len(p))
    da = turn / steps
    for k in range(steps):
        a = a + da
        rr = r * (1 - tight * k / steps)
        at = at + (d * np.cos(a - da / 2)[:, None] + n * np.sin(a - da / 2)[:, None]) * (rr * da)[:, None]
        out.append(at[:, None])
    return np.concatenate(out, 1)


def rolled(axis, r, a0, a1, n, rng, steps=14, e1=None, depth=.45, drift=.12):
    """A roll of hair: locks wound round `axis` from the turn `a0` to `a1`."""
    axis = np.array(axis, float)
    t = rng.random(n)
    run = np.linspace(0, 1, len(axis))
    q = np.linspace(0, 1, steps)
    tt = np.clip(t[:, None] + drift * (q[None] - .5) * (1 + .5 * rng.standard_normal((n, 1))), 0, 1)
    c = np.stack([np.interp(tt, run, axis[:, k]) for k in range(3)], -1)
    d = unit(axis[-1] - axis[0])
    e1 = unit(e1 - d * (e1 @ d))
    e2 = np.cross(d, e1)
    a = a0 + (a1 - a0) * q[None] + .10 * rng.standard_normal((n, 1))
    rad = np.interp(tt, run, np.broadcast_to(r, len(axis))) * (1 - depth * rng.random((n, 1)) ** 2.2 - .10 * q[None])
    return c + (np.cos(a)[..., None] * e1 + np.sin(a)[..., None] * e2) * rad[..., None]


def bundle(path, r, n, rng, steps=None, wave=.03, waves=2.):
    """A tail: locks along `path`, spread through the radius `r` along it."""
    path = np.array(path, float)
    from scipy.interpolate import CubicSpline
    steps = steps or len(path) * 3
    u = np.linspace(0, 1, len(path))
    q = np.linspace(0, 1, steps)
    c = CubicSpline(u, path)(q)
    rr = np.interp(q, u, r)
    d = unit(np.gradient(c, axis=0))
    x = unit(np.cross(d, V(0, 0, 1) + 1e-3))
    z = np.cross(x, d)
    a, k = rng.random(n) * TAU, rng.random(n) ** .5
    s = np.sin(q[None] * TAU * waves + a[:, None] * 2 + rng.random((n, 1)) * 1.2) * wave * ss(0, .3, q)[None]
    return c[None] + (np.cos(a) * k)[:, None, None] * (x * rr[:, None])[None] + (np.sin(a) * k)[:, None, None] * (z * rr[:, None])[None] + s[..., None] * x[None]


class Locks:
    """Lines of hair, all of `steps` points, and how wide each is."""

    def __init__(self, steps=16):
        self.steps, self.all, self.wide = steps, [], []

    def add(self, p, wide=.024, rng=None):
        n, m, _ = p.shape
        run = np.linspace(0, m - 1, self.steps)
        k = np.minimum(run.astype(int), m - 2)
        f = (run - k)[None, :, None]
        self.all.append(p[:, k] * (1 - f) + p[:, k + 1] * f)
        self.wide.append(np.broadcast_to(wide, n))

    def done(self, scalp):
        p, w = np.concatenate(self.all), np.concatenate(self.wide)
        s = np.linspace(0, 1, self.steps)
        deep = .030 + .055 * np.random.default_rng(3).random(len(p))
        return scalp.off(p, deep[:, None] * ss(-.02, .12, s)[None]), w


def field(*terms):
    """A way to comb: the sum of (weight(p), direction or function of p)."""
    def way(p):
        d = 0
        for w, v in terms:
            w = w(p) if callable(w) else np.full(len(p), w)
            d = d + np.asarray(w)[:, None] * (v(p) if callable(v) else np.asarray(v, float)[None])
        return d
    return way


def noise(rng, n, k=1.):
    return k * rng.standard_normal(n)


def side_part(c, rng):
    """Parted on his left, combed over with a little cream, short behind."""
    L = Locks(14)
    at = .40
    q, _ = c.roots(5200)
    top = (q[:, 1] > 7.95) & (q[:, 2] > -1.15)
    over = top & (q[:, 0] < at)
    j = noise(rng, len(q))
    way = field((lambda p: 1. * (p[:, 0] > -.55), V(-1, .25, -.42)), (lambda p: 1. * (p[:, 0] <= -.55), V(-.2, -1, -.55)))
    h = lambda p, s: (.055 + .115 * ss(-1.2, .3, p[:, 2]) * ss(.45, .1, p[:, 0]) + .05 * ss(8.0, 8.5, p[:, 1])) * (1 - .55 * ss(-.45, -.95, p[:, 0])) + .008 * np.sin(38 * p[:, 2] + 9 * p[:, 0])
    a = comb(q[over] + V(0, 0, 1) * (.05 * j[over])[:, None], way, h, (1.25 + .25 * j[over]).clip(.7, 1.7), 14, lift=.12)
    L.add(clump(a, rng, 220, .45)[0])
    side = ~over
    way = field((1., lambda p: np.stack([.6 * np.sign(p[:, 0]), -.75 + 0 * p[:, 0], -.62 - .3 * ss(-.2, -.9, p[:, 2])], 1)))
    h = lambda p, s: .030 + .065 * ss(7.3, 8.1, p[:, 1])
    L.add(comb(q[side], way, h, (.42 + .06 * j[side] + .25 * ss(7.6, 8.2, q[side, 1])).clip(.15, .9), 9, lift=.1), .020)
    return L


def slick(c, rng):
    """Brilliantine: straight back off the forehead, every tooth of the comb in it."""
    L = Locks(18)
    q, _ = c.roots(5400)
    j = noise(rng, len(q))
    way = field((1., lambda p: np.stack([.10 * p[:, 0], .10 - .55 * ss(.55, .85, abs(p[:, 0])) * ss(8.1, 7.6, p[:, 1]) - .6 * ss(-1.0, -1.4, p[:, 2]), -1. + 0 * p[:, 0]], 1)))
    line = lambda p: np.where(p[:, 1] > 7.9, p[:, 0] * 46, p[:, 1] * 46)
    h = lambda p, s: .035 + .085 * ss(7.8, 8.4, p[:, 1]) * ss(-1.5, -.2, p[:, 2]) + .013 * np.sin(line(p)) + .03 * ss(.0, .5, p[:, 2])
    long = np.where(q[:, 1] > 7.9, 1.9, .85) + .15 * j
    L.add(comb(q, way, h, long.clip(.4, 2.4), 18, lift=.10), .022)
    return L


def pompadour(c, rng):
    """Piled high in front, swept back at the sides to meet behind like the tail of a duck, long sideburns, one lock astray."""
    L = Locks(18)
    q, _ = c.roots(5600)
    j = noise(rng, len(q))
    front = (q[:, 1] > 7.92) & (q[:, 2] > -.75) & (abs(q[:, 0]) < .74)
    f = q[front]
    u = rng.random(len(f)) ** .55                                         # deep in it, or on its outside
    x, back = f[:, 0], ss(.5, -.75, f[:, 2])
    swell = (1 - .72 * (abs(x) / .75) ** 2) * (1 - .35 * back)
    pts = [f, f + np.stack([.10 * x, .30 * u * swell + .04, .20 * u * (1 - back) + 0 * x], 1),
           np.stack([x * 1.06, 8.40 + .56 * u * swell - .10 * back, .42 * u * (1 - back) + f[:, 2] * .35 - .10], 1),
           np.stack([x * .98, 8.47 + .47 * u * swell, -.45 - .25 * back + 0 * x], 1), np.stack([x * .84, 8.40 + .30 * u * swell, -.98 - .12 * back], 1), np.stack([x * .66, 8.02 + .10 * u, -1.42 - .08 * u], 1)]
    from scipy.interpolate import CubicSpline
    p = CubicSpline([0, .14, .36, .58, .80, 1.], np.stack(pts, 1), axis=1)(np.linspace(0, 1, 18))
    p[..., 0] += .012 * np.sin(p[..., 2] * 30 + 14 * x[:, None])
    L.add(clump(p, rng, 160, .55, .7)[0], .028)
    s = q[~front]
    way = field((1., lambda p: np.stack([-.55 * np.sign(p[:, 0]) * ss(-1.05, -1.4, p[:, 2]), .16 - .55 * ss(-.95, -1.4, p[:, 2]) - .8 * ss(7.25, 7.05, p[:, 1]) * ss(-.5, -.3, p[:, 2]), -1. + .8 * ss(7.3, 7.05, p[:, 1]) * ss(-.5, -.3, p[:, 2])], 1)))
    h = lambda p, s: .055 + .11 * ss(7.2, 7.9, p[:, 1]) + .010 * np.sin(p[:, 1] * 44)
    L.add(clump(comb(s, way, h, (1.15 + .15 * j[~front] - .75 * (s[:, 1] < 7.3)).clip(.2, 1.6), 16, lift=.12), rng, 200, .4)[0], .024)
    burn, _ = c.roots(9000, more=.42)                                     # down before the ears
    b = burn[(np.degrees(bearing(burn)) > 72) & (np.degrees(bearing(burn)) < 90) & (burn[:, 1] < 7.4)][:260]
    L.add(comb(b, field((1., V(0, -1, -.12))), lambda p, s: .02 + 0 * p[:, 0], .20, 5), .018)
    k = 46                                                                 # the lock that falls on his brow
    t = np.linspace(0, 1, 18)
    base = np.stack([.16 - .10 * np.sin(2.6 * t) + .10 * t, 8.52 - .52 * t ** 1.3, .40 + .20 * np.sin(np.pi * np.minimum(1, t * 1.05)) ** .8 + .10 * t], 1)
    spread = rng.standard_normal((k, 1, 3)) * V(.045, .03, .03) * (1 - .6 * t)[None, :, None]
    w = base[None] + spread
    hook = ss(.7, 1, t)[None, :, None] * V(-.13, .06, -.02)
    L.add(w + hook, .020)
    return L


def flat_top(c, rng):
    """A crew cut: bristles, level as a brush on top, clipped close at the sides."""
    L = Locks(5)
    q, n = c.roots(9500)
    j = rng.random(len(q))
    level = 8.80 + .06 * ss(-1.2, .5, q[:, 2]) - .40 * ss(-.85, -1.50, q[:, 2]) - .26 * ss(.50, .90, abs(q[:, 0]))
    up = level - q[:, 1]
    high = ss(7.95, 8.42, q[:, 1])
    long = high * np.clip(up, .06, .40) + (1 - high) * (.07 + .07 * ss(7.2, 8.1, q[:, 1]))
    stand = ss(7.45, 8.05, q[:, 1])[:, None]                                # those at the side lie down, higher up they stand straight
    lie = unit(n * (.42 - .30 * stand) + V(0, 1.6, .06) * stand + V(0, -1, -.25) * (1 - stand))
    t = np.linspace(0, 1, 5)[None, :, None]
    p = q[:, None] + (lie * (long * (.90 + .12 * j))[:, None])[:, None] * t + rng.standard_normal((len(q), 1, 3)) * .012 * t
    L.add(p, .016)
    return L


def tousled(c, rng):
    """Curls that the wind has been in, short round the ears."""
    L = Locks(16)
    q, _ = c.roots(5200)
    j = noise(rng, len(q))
    top = ss(7.75, 8.15, q[:, 1])
    way = field((1., lambda p: np.stack([.75 * p[:, 0], -.35 + 0 * p[:, 0], .55 * ss(-.75, .1, p[:, 2]) - .55 * ss(-.5, -1.1, p[:, 2])], 1)), (.55, lambda p: np.stack([np.sin(7 * p[:, 2] + 3 * p[:, 1]), 0 * p[:, 0], np.sin(6 * p[:, 0] + 1)], 1)))
    lean = rng.random(len(q)) ** .6
    h = lambda p, s: (.05 + .25 * ss(7.6, 8.3, p[:, 1]) * lean) * (1 - .25 * s)
    p = comb(q, way, h, (.30 + .52 * top + .08 * j).clip(.12, 1.0), 16, lift=.25)
    p, near = clump(p, rng, 190, .82, .6)
    s = np.linspace(0, 1, 16)[None, :]
    ph = (near * 2.399)[:, None]
    n = egg(p[:, 8])[1]
    x = unit(np.cross(n, V(.3, 1, .2)))
    y = np.cross(n, x)
    amp = (.030 + .060 * top)[:, None] * ss(.05, .5, s)
    turn = ph + s * TAU * (1.1 + .5 * np.sin(ph))
    p = p + (np.cos(turn) * amp)[..., None] * x[:, None] + (np.sin(turn) * amp)[..., None] * y[:, None] + (np.sin(turn * 1.0 + 1) * amp * .5)[..., None] * n[:, None]
    L.add(p, .022)
    return L


def pageboy(c, rng):
    """To the collar, from a side part, a wave over one eye, and the ends turned under."""
    L = Locks(26)
    q, _ = c.roots(4300)
    j = noise(rng, len(q))
    at = .34
    right = q[:, 0] < at
    s_ = np.where(right, -1., 1.)
    q = q + np.stack([.03 * s_ * (abs(q[:, 0] - at) < .05), 0 * j, 0 * j], 1)
    out = []
    lean = rng.random(len(q)) ** .5
    for side in (True, False):
        m = right == side
        p, k = q[m], lean[m]
        e = -1. if side else 1.
        way = field((1., lambda p, e=e: np.stack([e * (1.1 * ss(7.2, 7.9, p[:, 1])), -.55 - .9 * ss(8.3, 7.6, p[:, 1]), .10 * ss(8.0, 8.5, p[:, 1]) * ss(-.3, .3, p[:, 2]) - .55 * ss(.25, .55, p[:, 2]) - .45 * ss(-.5, -1.2, p[:, 2])], 1)))
        h = lambda p, s, k=k, e=e: (.07 + (.12 + .10 * (e < 0) * ss(-.4, .4, p[:, 2]) * ss(7.4, 8.2, p[:, 1])) * k + .05 * ss(7.2, 6.4, p[:, 1])) + (.058 * np.sin(5.6 * p[:, 1] + 1.8 * p[:, 2] + 1.) * ss(8.35, 7.7, p[:, 1])) + .05 * ss(7.4, 6.6, p[:, 1])
        low = 6.36 + .06 * noise(rng, len(p))
        over = np.linalg.norm((p - V(at, 8.6, -.3)) * [1, 1, .55], axis=1)
        long = np.clip(p[:, 1] - low, .1, 9) * .80 + 1.05 * ss(7.3, 8.5, p[:, 1])
        w = comb(p, way, h, long, 30, True, .10)
        # Each ends at the same height, whatever way it came.
        for i in range(8, 30):
            w[:, i, 1] = np.maximum(w[:, i, 1], low - .02 * (i - 29))
        out.append(w)
    p = np.concatenate(out)
    p[..., 2] -= .60 * np.maximum(0, p[..., 2] - .14) * ss(8.10, 7.45, p[..., 1])     # it stays off her face
    p[..., 2] += .050 * np.sin(5.6 * p[..., 1] + 2.4) * ss(8.0, 7.4, p[..., 1])
    p = curl(p, .19 + .02 * noise(rng, len(p)), 4.0, 10, True)
    L.add(clump(p, rng, 150, .50)[0], .026)
    return L


def twist(c, rng):
    """Up for the evening: swept back off the brow in one wave and rolled into a French twist."""
    L = Locks(22)
    q, _ = c.roots(4600)
    j, lean = noise(rng, len(q)), rng.random(len(q)) ** .55
    aim = V(.02, 7.70, -1.62)
    way = field((1., lambda p: unit(aim + V(0, 1, 0) * (.55 * (p[:, 1] - 7.7))[:, None] - p) + np.stack([0 * p[:, 0], .35 * ss(-1.2, .2, p[:, 2]) * ss(7.9, 7.3, p[:, 1]), 0 * p[:, 0]], 1)))
    h = lambda p, s: .035 + .05 * lean + (.20 * lean * ss(-.9, .3, p[:, 2]) * ss(7.95, 8.4, p[:, 1])) + .022 * np.sin(5.5 * p[:, 2] + 2 * p[:, 0]) * ss(7.9, 8.4, p[:, 1]) + .007 * np.sin(50 * p[:, 1])
    far = np.linalg.norm(q - aim, axis=1)
    p = comb(q, way, h, far * 1.12, 22, lift=.14)
    L.add(clump(p, rng, 200, .35)[0], .024)
    y = np.linspace(0, 1, 9)
    axis = np.stack([.03 + .03 * np.sin(3 * y), 6.72 + 1.62 * y, -1.44 - .17 * np.sin(np.pi * y) ** .7 + .22 * y ** 3], 1)
    r = .10 + .20 * np.sin(np.pi * np.clip(y * .92 + .05, 0, 1)) ** .7
    L.add(rolled(axis, r, -2.9, 1.9, 1500, rng, 22, V(-1, 0, 0), .35, -.14), .026)
    top = rolled(axis[6:], r[6:] * .9, -1., 4., 300, rng, 22, V(-1, 0, 0), .5, .3)
    L.add(top, .022)
    return L


def italian(c, rng):
    """The Italian cut: short and layered, all kiss curls and flicks."""
    L = Locks(24)
    q, _ = c.roots(4800)
    j, lean = noise(rng, len(q)), rng.random(len(q)) ** .5
    way = field((1., lambda p: np.stack([.95 * p[:, 0] + .20, -.55 + 0 * p[:, 0], .34 * ss(-.55, .35, p[:, 2]) * ss(7.5, 8.0, p[:, 1]) + .16 * ss(7.8, 7.3, p[:, 1]) * ss(-.6, -.1, p[:, 2]) - .55 * ss(-.45, -1.1, p[:, 2])], 1)))
    h = lambda p, s: .07 + .15 * lean * ss(6.9, 7.9, p[:, 1]) + .05 * ss(7.2, 7.0, p[:, 1])
    p = comb(q, way, h, ((.38 + .20 * ss(7.4, 8.3, q[:, 1])) * (1 - .45 * ss(.05, .35, q[:, 2])) + .05 * j).clip(.14, .8), 14, lift=.2)
    p, near = clump(p, rng, 210, .84, .6)
    rnd = np.sin(near * 12.9898) * 43758.5453
    rnd = rnd - np.floor(rnd)
    low = ss(7.5, 7.1, p[:, -1, 1])
    p = curl(p, .085 + .045 * rnd, 3.0 + 1.6 * rnd, 12, False, egg(p[:, -1])[1] * (1 - .6 * low)[:, None] + np.stack([np.cos(near * 1.7), .3 + 0 * rnd, np.sin(near * 1.7)], 1) * .9, .45)
    L.add(p, .024)
    return L


TIE = V(0, 8.30, -1.40)


def ponytail(c, rng):
    """Drawn up high and tied, a tail that swings, and a rolled fringe."""
    L = Locks(24)
    q, _ = c.roots(4300)
    fringe = (np.degrees(bearing(q)) < 40) & (q[:, 1] > 7.9) & (q[:, 2] > .12)
    b = q[~fringe]
    way = field((1., lambda p: unit(TIE - p) + np.stack([0 * p[:, 0], .30 * ss(-.9, .1, p[:, 2]) * ss(8.0, 7.4, p[:, 1]), 0 * p[:, 0]], 1)))
    h = lambda p, s: .040 + .03 * ss(7.8, 8.4, p[:, 1]) + .008 * np.sin(44 * p[:, 1] + 30 * p[:, 0])
    p = comb(b, way, h, np.linalg.norm(b - TIE, axis=1) * 1.13, 22, lift=.12)
    L.add(p, .022)
    path = [TIE + V(0, -.06, .10), TIE + V(0, .12, -.16), TIE + V(0, .10, -.48), TIE + V(0, -.36, -.76), TIE + V(0, -1.0, -.78), TIE + V(0, -1.62, -.62), TIE + V(0, -2.05, -.56)]
    t = bundle(path, [.10, .12, .20, .27, .27, .20, .08], 1500, rng, 30, .03, 1.4)
    t, near = clump(t, rng, 60, .55, 1.5)
    t = curl(t, .12, 3.2 + .8 * np.sin(near), 9, False, np.stack([np.cos(near * 2.1), 0 * near, np.sin(near * 2.1) - .6], 1), .4)
    L.add(t, .026)
    f = q[fringe]
    u = comb(f, field((1., lambda p: np.stack([.1 * p[:, 0], .3 + 0 * p[:, 0], 1. + 0 * p[:, 0]], 1))), lambda p, s: .05 + .10 * rng.random(len(f)), .22, 8, lift=.3)
    L.add(u, .024)
    ax = np.stack([np.linspace(-.50, .50, 9), 8.10 - .16 * np.linspace(-1, 1, 9) ** 2, .70 - .26 * np.linspace(-1, 1, 9) ** 2], 1)
    L.add(rolled(ax, np.r_[.12, np.full(7, .175), .12], .3, 5.6, 700, rng, 24, V(0, 1, -.3), .4, .05), .024)
    return L


def bandana(c, rng):
    """A bumper roll over the brow, a scarf tied behind it, and curls to the shoulder."""
    L = Locks(28)
    q, _ = c.roots(4400)
    j, lean = noise(rng, len(q)), rng.random(len(q)) ** .5
    line = lambda p: p[:, 2] - (-.02 - .55 * (8.5 - p[:, 1]).clip(0, 2))       # ahead of the scarf or behind it
    fore = line(q) > 0
    a = q[fore]
    p = comb(a, field((1., lambda p: np.stack([.02 * p[:, 0], .9 + 0 * p[:, 0], .05 - .55 * ss(8.0, 7.5, p[:, 1])], 1))), lambda p, s: .04 + .05 * s, (.50 - .38 * ss(7.6, 8.1, a[:, 1])).clip(.10, .8), 10, lift=.3)
    L.add(p, .022)
    x = np.linspace(-1, 1, 13)
    axis = np.stack([.66 * x, 8.50 - .30 * x ** 2 - .10 * x ** 4, .42 - .38 * x ** 2], 1)
    r = .10 + .20 * (1 - x ** 4)
    L.add(rolled(axis, r, -2.0, 3.9, 1700, rng, 28, V(0, 0, 1), .45, .10), .026)
    b = q[~fore]
    way = field((1., lambda p: np.stack([.75 * p[:, 0], -1. + 0 * p[:, 0], -.50 * ss(-.1, -.6, p[:, 2]) - .3 * ss(8.0, 8.5, p[:, 1]) - 1.3 * ss(-.75, -.15, p[:, 2]) * ss(7.3, 7.9, p[:, 1])], 1)))
    k = lean[~fore]
    low = 5.92 + .16 * noise(rng, len(b))
    h = lambda p, s: .06 + .10 * k + .16 * k * ss(7.4, 6.4, p[:, 1])
    w = comb(b, way, h, (b[:, 1] - low) * .92 + .35 * ss(8.0, 8.6, b[:, 1]), 26, True, .1)
    w, near = clump(w, rng, 85, .80, 1.1)
    s = np.linspace(0, 1, 26)[None]
    ph = near[:, None] * 2.399
    amp = .075 * ss(.35, .75, s)
    w[..., 0] += amp * np.cos(ph + s * TAU * 2.2)
    w[..., 2] += amp * np.sin(ph + s * TAU * 2.2) - .10 * ss(.4, 1, s)
    w = curl(w, .11, 3.6, 8, False, np.stack([np.cos(near * 1.3), 0 * near, np.sin(near * 1.3) - .3], 1), .4)
    ahead = (w[..., 2] > -.30) & (w[..., 1] < 7.6)
    w[..., 2] = np.where(ahead, -.30 + (w[..., 2] + .30) * .3, w[..., 2])
    L.add(w, .026)
    return L


def bow(at, e1, e2, out_, slot, size=.42, tails=.5):
    """A ribbon tied in a bow at `at`: `e1` along it, `e2` up."""
    from director.tailor import Sheet, lathe
    from director.garments import turned
    res = []
    for e in (-1, 1):
        t = np.linspace(0, 1, 26)
        w = np.linspace(-1, 1, 7)
        loop = np.stack([e * size * np.sin(np.pi * t) ** .8, .10 * np.sin(TAU * t), .05 + .11 * np.sin(np.pi * t) + .05 * np.cos(np.pi * t)], 1)
        wide = .06 + .10 * np.sin(np.pi * t)
        p = loop[:, None] + np.stack([0 * w, w, .08 * w ** 2], 1)[None] * wide[:, None, None]
        tail = np.stack([e * (.04 + .30 * t), -tails * t ** 1.1, .05 + .06 * np.sin(4 * t)], 1)
        q = tail[:, None] + np.stack([.5 * w, .25 * e * w, .06 * np.cos(3 * w)], 1)[None] * (.04 + .13 * t)[:, None, None]
        for m in (p, q):
            g = Sheet(m[..., :1] * e1 + m[..., 1:2] * e2 + m[..., 2:] * out_ + at, slot, skin="head")
            res += [g, turned(g, "start", .03, .012), turned(g, "end", .03, .012)]
    res.append(lathe([(1e-3, -.10), (.07, -.09), (.085, 0), (.07, .09), (1e-3, .10)], at + out_ * .07, e2, slot, "head", 12))
    return res


def hair_ribbon(slot="ribbon"):
    from director.tailor import cord
    a = np.arange(24) / 24 * TAU
    out_ = unit(V(0, .55, -1))
    e1, e2 = V(1, 0, 0), np.cross(out_, V(1, 0, 0))
    c = TIE + V(0, .02, .02)
    return [cord(c + .115 * (np.cos(a)[:, None] * e1 + np.sin(a)[:, None] * e2), .042, slot, "head", 8, 1.6, out_[None] * np.ones((24, 1)), True)] + bow(TIE + V(0, .17, -.02), e1, unit(V(0, 1, .4)), unit(V(0, .5, -1)), slot, .40, .55)


def head_scarf(slot="bandana"):
    """The folded scarf from the nape over the ears, knotted on top."""
    from director.tailor import Sheet
    from director.garments import turned
    a = np.arange(80) / 80 * TAU
    up, back = unit(V(0, 1, .02)), unit(V(0, -.30, -1))
    c = V(0, 7.55, -.52)
    d = np.sin(a)[:, None] * V(1, 0, 0) + np.cos(a)[:, None] * unit(V(0, 1, .42))
    side = unit(np.cross(d, np.roll(d, -1, 0) - np.roll(d, 1, 0)))
    side = side * np.sign(side[:, 2:] + 1e-9)
    rows = []
    for k in np.linspace(-1, 1, 13):
        w = .21 + .05 * np.cos(a)
        q = c + d * 1.2 + side * (w * k)[:, None]
        for _ in range(8):
            h, n = egg(q, True)
            q = q - n * (h - (.165 + .030 * np.cos(k * 1.4) + .016 * np.sin(9 * k + 2 * np.sin(2 * a))))[:, None]
        rows.append(q)
    s = Sheet(np.stack(rows), slot, True, skin="head")
    s.flip = (s.normals() * d).sum() < 0
    top = s.at(0., .5, .02)
    return [s, turned(s, "top", .08, .03), turned(s, "hem", .08, .03)] + bow(top, V(1, 0, 0), unit(V(0, .35, 1)), unit(V(0, 1, -.1)), slot, .34, .30)


STYLES = dict(suit=("m", side_part), dinner=("m", slick), rocker=("m", pompadour), sport=("m", flat_top), worker=("m", tousled),
              shirtwaist=("f", pageboy), gown=("f", twist), costume=("f", italian), bobbysoxer=("f", ponytail), capri=("f", bandana))


def dress_hair(rig, name):
    """The head of one of them with its hair: solids, and locks as (points, widths)."""
    sex, style = STYLES[name]
    rng = np.random.default_rng(sum(map(ord, name)))
    parts_, p, f = head(rig, sex)
    c = Scalp(sex, p, f, rng)
    locks, wide = style(c, rng).done(c)
    extra = hair_ribbon() if name == "bobbysoxer" else head_scarf() if name == "capri" else []
    return parts_ + [c.cap()] + extra, locks, wide
