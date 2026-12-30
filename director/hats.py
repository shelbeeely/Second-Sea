"""Hats, wigs, glasses and head pieces, made anew after the owner's archive (REF-28), to sit on both our heads; see sculpt.py.
A hat is built upright round the y axis and then set on the head, tilted back."""

import numpy as np

from director.act_jack import ss, unit
from director.sculpt import (BACK, ROUND, around_rows, band, even, face, folds, grid_normals, lump, pair, petals, plate, ring_of, skin_of, slab, smooth,
                             turning, turns)
from director.tailor import V, cord, lathe, normals


def seat(at, tilt=0., aside=0.):
    """Where a hat's own places go: up at the brow by `tilt`, and over his left ear by `aside`."""
    r = turning((0, 0, 1), -aside) @ turning((1, 0, 0), -tilt)
    return lambda q: np.asarray(q, float) @ r.T + np.asarray(at, float)


def put(solids, to):
    for s in solids:
        s.p = to(s.p)
    return solids


def press(at, tilt, low=0.):
    """The plane under a hat: over it hair lies flat."""
    n = V(0, np.cos(tilt), np.sin(tilt))
    return [(tuple(np.asarray(at, float) + n * low), tuple(n))]


def brim(inner, wide, curl, thick, slot, edge=None, n=10, m=109):
    """From the ring (half width, half depth) outwards: `wide`(a) and how high it stands, `curl`(s, a)."""
    a, s = turns(m), np.linspace(0, 1, n)[:, None]
    w = wide(a)
    g = np.stack(np.broadcast_arrays((inner[0] + w * s) * np.sin(a), curl(s, a), (inner[1] + w * s) * np.cos(a)), -1)
    return plate(g, thick, slot, slot, (0, -9, 0), edge=edge)


def fedora():
    """Brown fur felt, pinched where a thumb and two fingers take it, with a black band."""
    rows = [(.97, 0, 1.16, 0), (.965, .25, 1.15, 0), (.94, .60, 1.12, 0), (.90, .95, 1.06, -.01), (.84, 1.16, .98, -.02), (.70, 1.27, .82, -.02), (.45, 1.31, .54, -.01), (.20, 1.31, .24, 0), (.004, 1.31, .005, 0)]
    g, a = around_rows(rows, 48, 109)

    def dent(q):
        x, y, z = q[..., 0], q[..., 1], q[..., 2]
        up = ss(.55, 1.25, y)
        down = .34 * up * np.exp(-(x / .30) ** 2) * ss(-1.15, .2, z) * ss(1.25, .85, abs(z))
        nip = .24 * ss(.45, 1.15, y) * np.exp(-((abs(x) - .62) / .34) ** 2) * np.exp(-((z - .62) / .36) ** 2)
        return np.stack([x - np.sign(x) * nip, y - down + .012 * lump(q, .7, 3), z], -1)
    g = dent(g)
    made = plate(g, .03, "felt", "lining", (0, .5, 0))
    ribbon = dent(np.stack([np.stack([(np.interp(y, [0, .6], [.97, .94]) + .022 + .006 * np.sin(np.pi * k)) * np.sin(a), 0 * a + y, (np.interp(y, [0, .6], [1.16, 1.12]) + .022 + .006 * np.sin(np.pi * k)) * np.cos(a)], -1) for k, y in zip(np.linspace(0, 1, 7), np.linspace(.03, .40, 7))]))
    made += plate(ribbon, .018, "ribbon", "ribbon", (0, .2, 0))
    # A flat bow over his left ear.
    for x0, x1, out_ in ((-.24, .24, .045), (-.05, .05, .072)):
        t, h = np.linspace(x0, x1, 15), np.linspace(.05, .38, 9)
        z, y = np.meshgrid(t, h, indexing="ij")
        r = .985 + out_ + .012 * np.cos(9 * z) * (x1 > .1) - .03 * abs(z / x1) ** 6
        pinch = 1 - .22 * np.exp(-(z / .06) ** 2) * (x1 > .1)
        made += plate(np.stack([r * np.sqrt(1 - (z / 1.2) ** 2), .215 + (y - .215) * pinch, z], -1), .016, "ribbon", "ribbon", (0, .2, 0))
    made += brim((.955, 1.145), lambda a: .52 + .05 * np.cos(a) ** 2, lambda s, a: .17 * s ** 2 * np.sin(a) ** 2 + .13 * s ** 1.6 * ss(.2, -1, np.cos(a)) - .13 * s ** 1.4 * ss(.1, 1, np.cos(a)) + .01 * np.sin(3 * a + 1) * s, .034, "felt", ("ribbon", .021))
    return put(made, seat((0, 7.90, -.44), .20, .07))


def trilby():
    """An old olive hat with a round crown, its brim turned up all round but in front."""
    rows = [(.97, 0, 1.16, 0), (.97, .22, 1.16, 0), (.95, .48, 1.13, 0), (.89, .78, 1.05, 0), (.76, 1.04, .89, 0), (.55, 1.21, .64, 0), (.28, 1.29, .33, 0), (.004, 1.31, .005, 0)]
    g, a = around_rows(rows, 40, 109)
    g = g + np.stack([.030 * lump(g, 1.0, 5), .035 * lump(g, .9, 6) - .16 * np.exp(-((g[..., 0] - .10) / .42) ** 2 - ((g[..., 2] - .25) / .55) ** 2) * ss(.9, 1.3, g[..., 1]), .030 * lump(g, 1.1, 7)], -1) * ss(.1, .5, g[..., 1])[..., None]
    made = plate(g, .03, "felt", "lining", (0, .5, 0))
    y = np.linspace(.02, .30, 6)
    made += plate(np.stack([np.stack([.995 * np.sin(a), 0 * a + h, 1.185 * np.cos(a)], -1) for h in y]), .016, "ribbon", "ribbon", (0, .2, 0))
    made += brim((.955, 1.145), lambda a: .42 + 0 * a, lambda s, a: .34 * s ** 2.2 * ss(1.0, .2, np.cos(a)) - .08 * s * ss(.4, 1, np.cos(a)) + .014 * np.sin(4 * a) * s, .034, "felt", ("felt", .024))
    return put(made, seat((0, 7.88, -.44), .17, -.05))


def cap():
    """A flat cap: a full crown sewn down on its peak, a button on top, and a red lining."""
    rows = [(.985, 0, 1.18, 0), (1.03, .10, 1.24, 0), (1.10, .28, 1.35, .02), (1.13, .48, 1.38, .03), (1.08, .70, 1.32, .03), (.93, .90, 1.13, .01), (.66, 1.05, .80, -.02), (.32, 1.13, .39, -.03), (.004, 1.15, .005, -.03)]
    g, a = around_rows(rows, 40, 121)
    front = ss(.1, 1.25, g[..., 2])
    g[..., 1] = g[..., 1] * (1 - .62 * front) + .02 * front
    g[..., 2] += .16 * front * ss(.03, .2, g[..., 1])
    k = ss(.05, .25, g[..., 1])[..., None]
    g = g + k * np.stack([.030 * lump(g, .9, 2), .050 * lump(g, .8, 4), .030 * lump(g, .9, 6)], -1)
    made = plate(g, .03, "cloth", "lining", (0, .3, 0))
    for t in np.linspace(0, 2 * np.pi, 8, endpoint=False) + .39:           # the seams of its eight pieces
        i = np.argmin(abs((a - t + np.pi) % (2 * np.pi) - np.pi))
        q = g[10:-1, i]
        n = grid_normals(g, (0, .3, 0))[10:-1, i]
        made.append(cord(even(q + n * .002, .05), .012, "cloth", "head", 5))
    made.append(lathe([(1e-3, .06), (.05, .055), (.075, .03), (.08, 0)], g[-1, 0] + [0, -.01, 0], V(0, 1, 0), "cloth", "head", 14))
    # The peak.
    b, s = np.linspace(-1.02, 1.02, 61), np.linspace(0, 1, 16)[:, None]
    far = .62 * np.cos(b / 1.02 * np.pi / 2) ** .55
    r = np.stack(np.broadcast_arrays((.985 + .10 * s * abs(np.sin(b))) * np.sin(b), .035 - .17 * s * far / .62 - .16 * s ** 1.5 * np.sin(b) ** 2, 1.18 * np.cos(b) + s * far), -1)
    made += plate(r, .055, "cloth", "cloth", (0, -9, 0))
    return put(made, seat((0, 7.68, -.44), .30))


def nurse():
    """A starched cap: a pleated crown in a high turned-up cuff."""
    a = turns(181)
    front = ((1 + np.cos(a)) / 2) ** 1.2
    s = np.linspace(0, 1, 20)[:, None]
    high = .16 + .66 * front
    g = np.stack(np.broadcast_arrays((.88 + (.05 + .20 * front) * s ** 1.4) * np.sin(a), high * s + .02 * np.sin(5 * a) * s, (1.02 + (.05 + .24 * front) * s ** 1.4) * np.cos(a)), -1)
    g = g + .010 * lump(g, .8, 2)[..., None]
    blood = lambda q, k: np.clip(.36 + .75 * lump(q, .8, k) + .40 * lump(q, .25, k + 1), 0, 1)
    made = plate(g, .035, "linen", None, (0, .3, 0), paint=blood(g, 11))
    made.append(cord(even(((g[-4]) + grid_normals(g, (0, .3, 0))[-4] * .004)[:-1], .04, True), .008, "thread", "head", 5, closed=True))
    rows = [(.865, .02, 1.00, 0), (.875, .20, 1.01, -.02), (.85, .42, .99, -.05), (.71, .64, .84, -.09), (.45, .76, .54, -.11), (.16, .80, .2, -.11), (.004, .80, .005, -.11)]
    c, _ = around_rows(rows, 34, 181)
    pleat = folds(a, 16, 5)[None] * np.linspace(1, .15, 34)[:, None] * ss(.05, .3, c[..., 1])
    c = c + unit(c - [0, .2, -.1]) * (.05 * pleat)[..., None] + .02 * lump(c, .6, 8)[..., None] * [0, 1, 0]
    made += [skin_of(c, "linen", (0, .2, -.1), blood(c, 21))]
    for x in (-.45, .45):                                                  # two pins hold it
        made.append(lathe([(1e-3, .03), (.022, .022), (.03, 0), (.02, -.02)], V(x, .30, 1.155 - .32 * abs(x)), V(x, .3, 1), "pearl", "head", 12))
    return put(made, seat((0, 8.10, -.50), .24))


def rose(at, out_, size, slot, rng):
    return petals(at, out_, [(3, .52 * size, .40 * size, .05, .02), (4, .66 * size, .48 * size, .30, .0), (5, .80 * size, .56 * size, .62, -.02), (6, .92 * size, .62 * size, .95, -.05), (7, .98 * size, .64 * size, 1.30, -.09)], slot, rng, .15)


def veil():
    """A padded band round the crown; behind it cloth is gathered under a rose, stands up as a fan and falls to the shoulders."""
    a = np.arange(120) / 120 * 2 * np.pi
    to = seat((0, 8.30, -.52), .16)
    ring = to(np.c_[.77 * np.sin(a), .012 * np.sin(5 * a), .93 * np.cos(a)])
    n = np.broadcast_to(V(0, np.cos(.16), np.sin(.16)), ring.shape)
    made = [cord(ring, .13 + .012 * np.sin(17 * a), "band", "head", 14, 1.25, n, True)]
    for k in range(13):                                                    # wound with a cord of the same
        t = 2 * np.pi * k / 13
        q = to(V(.77 * np.sin(t), 0, .93 * np.cos(t)))
        x, y = unit(to(V(np.sin(t), 0, np.cos(t))) - to(V(0, 0, 0))), n[0]
        b = np.arange(16) / 16 * 2 * np.pi
        w = unit(np.cross(x, y))
        made.append(cord(q + .142 * np.cos(b)[:, None] * x + .172 * np.sin(b)[:, None] * y + .05 * np.sin(b)[:, None] * w, .015, "trim", "head", 5, closed=True))
    knot = to(V(0, .02, -.98))
    u = np.linspace(-1, 1, 141)

    def fall(long, wide0, wide1, up, seed, n=28):
        t = np.linspace(0, 1, n)[:, None]
        w = wide0 + (wide1 - wide0) * (t ** .55 if up else t ** .62)
        pl = np.sin(2 * np.pi * (9.5 * u + .35 * np.sin(4 * u + seed))) * (.6 + .4 * np.sin(23 * u + seed))
        x = w * u + .02 * np.cos(2 * np.pi * 9.5 * u) * t
        deep = (.030 + (.075 if up else .085) * t ** .7) * pl
        if up:
            y, z = long * t * (1 - .16 * u ** 2), -.16 - .50 * t ** 1.2 - .10 * u ** 2 * t + deep
        else:
            y, z = -long * t + .03 * np.sin(7 * u + 1) * t, -.12 - .17 * ss(0, .22, t) + .06 * t + .42 * (x / 1.25) ** 2 + deep
        return knot + np.stack(np.broadcast_arrays(x, y, z), -1)
    for g in (fall(1.10, .10, .86, True, 1.), fall(2.75, .10, 1.22, False, 2.6)):
        made += plate(g, .012, "cloth", "cloth", (0, 7.5, 3))
        made.append(cord(even(g[-1], .03), .014, "trim", "head", 5))
    rng = np.random.default_rng(3)
    for k in range(3):
        d = unit(V(np.cos(2.2 * k + .6), np.sin(2.2 * k + .6), -.35))
        made += petals(knot + V(0, 0, -.20), d + V(0, 0, -.6), [(1, .46, .15, 1.15, 0)], "leaf", rng, .8)
    made += rose(knot + V(0, .0, -.26), V(0, .10, -1), .40, "rose", rng)
    return made


# ---- Wigs: real hair, over a cap ---------------------------------------------------------------------------------------

def scalp_of():
    from director import heads
    from director.jack_rig import Rig
    _, p, f = heads.head(Rig("local-assets/jack.bin"), "m")
    c = heads.Scalp("m", p, f, np.random.default_rng(11))
    c.sex = "f"
    return c


def bob():
    """Straight brown hair to the jaw, cut in one line, with a fringe."""
    from director.heads import Locks, clump, comb, curl, field, noise
    c = scalp_of()
    rng, L = c.rng, Locks(26)
    q, _ = c.roots(6400)
    crown = V(0, 8.55, -.55)
    fringe = (q[:, 2] > -.10) & (abs(q[:, 0]) < .60) & (q[:, 1] > 7.85)
    for part in (True, False):
        p = q[fringe == part]
        lean = rng.random(len(p)) ** .5
        e = np.where(p[:, 0] < 0, -1., 1.)
        j = noise(rng, len(p))
        if part:
            way = field((1., lambda x: np.stack([.30 * x[:, 0], -.25 - 1.6 * ss(.30, .62, x[:, 2]), 1.1 * ss(.70, .30, x[:, 2])], 1)))
            w = comb(p, way, lambda x, s, k=lean: .10 + .13 * k + .03 * s, np.clip(p[:, 1] - 7.62, .1, 3) * .72 + .95 * np.clip(.62 - p[:, 2], 0, 1.2) + .10, 28, True, .12)
            for i in range(6, 28):
                w[:, i, 1] = np.maximum(w[:, i, 1], 7.60 + .015 * j - .012 * (i - 27))
            w[..., 0] += .015 * np.sin(9 * w[..., 0] + 4)
            L.add(clump(w, rng, 60, .45)[0], .026)
            continue
        away = lambda x, e=e: np.stack([e * (.25 + .9 * ss(7.7, 8.5, x[:, 1])), -.30 - 1.0 * ss(8.45, 7.8, x[:, 1]), .55 * (x[:, 2] - crown[2]) * ss(7.9, 8.5, x[:, 1]) - .30 * ss(.10, .35, x[:, 2])], 1)
        low = 6.50 + .02 * j + .10 * ss(-.4, -1.4, p[:, 2])
        w = comb(p, field((1., away)), lambda x, s, k=lean: .10 + .20 * k + .07 * ss(8.0, 7.0, x[:, 1]), np.clip(p[:, 1] - low, .1, 9) * .92 + .75 * ss(7.6, 8.6, p[:, 1]), 30, True, .12)
        for i in range(8, 30):
            w[:, i, 1] = np.maximum(w[:, i, 1], low - .015 * (i - 29))
        w[..., 2] -= .75 * np.maximum(0, w[..., 2] - .22) * ss(8.0, 7.6, w[..., 1])
        w = curl(w, .24 + .03 * noise(rng, len(w)), 1.5, 7, True)
        L.add(clump(w, rng, 170, .40)[0], .026)
    return [c.cap(.05)], L.done(c)


def updo():
    """Up for the evening as in the forties: a roll along the nape, all behind it swept up, and barrel curls over the brow."""
    from director.heads import Locks, clump, comb, field, noise, rolled
    c = scalp_of()
    rng, L = c.rng, Locks(24)
    q, _ = c.roots(5600)
    lean = rng.random(len(q)) ** .5
    way = field((1., lambda x: np.stack([-.75 * x[:, 0], 1.0 * ss(8.5, 8.0, x[:, 1]) + .15, .30 * ss(8.1, 8.5, x[:, 1]) - .55 * ss(-.5, .4, x[:, 2]) * ss(8.4, 7.9, x[:, 1])], 1)))
    w = comb(q, way, lambda x, s, k=lean: .10 + (.16 + .10 * ss(7.8, 8.5, x[:, 1])) * k, np.clip(8.55 - q[:, 1], .15, 3) * 1.05 + .15, 26, True, .14)
    L.add(clump(w, rng, 120, .55)[0], .027)
    t = np.linspace(-1, 1, 25)
    nape = np.stack([.80 * t, 6.42 + .24 * t ** 2, -1.52 + .62 * t ** 2], 1)
    L.add(rolled(nape, .27 * (1 - .35 * abs(t) ** 4), -.6, 5.2, 2300, rng, 22, V(0, 1, .2), .35, .10), .027)
    # Curls pinned over the brow and the crown, no two lying alike: each a coil that its hairs run round and leave at the end.
    for k in range(17):
        x, z = [(-.60, .10), (-.36, .26), (-.10, .34), (.16, .33), (.42, .24), (.64, .06), (-.48, -.16), (-.20, -.02), (.10, .04), (.38, -.06), (.58, -.28), (-.40, -.48), (-.08, -.34), (.24, -.42), (-.22, -.78), (.12, -.76), (.42, -.70)][k]
        r = rng.uniform(.115, .165)
        y = 7.5 + 1.19 * np.sqrt(max(0, 1 - (x / .93) ** 2 - ((z + .46) / 1.12) ** 2)) + r + .03
        turn = rng.uniform(-1.1, 1.1) - .7 * x
        long = rng.uniform(.17, .27)
        t = np.linspace(-1, 1, 9)
        axis = V(x, y, z) + np.stack([t * long * np.cos(turn), -.35 * x * t * long * np.cos(turn) - .05 * t ** 2, t * long * np.sin(turn)], 1)
        L.add(clump(rolled(axis, r * (1 - .25 * t ** 2), rng.uniform(0, 6), 5.6 * rng.choice([-1, 1]), 300, rng, 24, V(0, .3, 1), .42, .22), rng, 16, .35)[0], .024)
    return [c.cap(.06)], L.done(c)


# ---- Before the eyes ---------------------------------------------------------------------------------------------------

def before(x, y):
    """How far ahead the face is there."""
    x, y = np.broadcast_arrays(np.asarray(x, float), np.asarray(y, float))
    z = np.full(x.shape, .45)
    for _ in range(14):
        r = face(ROUND * np.arctan2(x, z - BACK), y)
        z = .5 * z + .5 * (BACK + np.sqrt(np.maximum(r ** 2 - x ** 2, .01)))
    return z


def disc(c, out_, r, slot, bulge=.03, m=48, n=8):
    """A lens. Its map is measured from its middle."""
    out_ = unit(np.asarray(out_, float))
    x = unit(np.cross(V(0, 1, 0), out_))
    y = np.cross(out_, x)
    a, k = np.linspace(0, 2 * np.pi, m + 1), np.linspace(1e-3, 1, n)[:, None]
    u, v = np.broadcast_arrays(r * k * np.cos(a), r * k * np.sin(a))
    g = skin_of(np.asarray(c) + u[..., None] * x + v[..., None] * y + (bulge * (1 - k ** 2) * np.ones_like(u))[..., None] * out_, slot, np.asarray(c) - out_)
    g.uv = np.stack([u, v], -1).reshape(-1, 2)
    return g


def hoop(c, out_, r, thick, slot, sides=9, flat=1., m=64):
    out_ = unit(np.asarray(out_, float))
    x = unit(np.cross(V(0, 1, 0), out_))
    y = np.cross(out_, x)
    a = np.arange(m) / m * 2 * np.pi
    return cord(np.asarray(c) + r * (np.cos(a)[:, None] * x + np.sin(a)[:, None] * y), thick, slot, "head", sides, flat, np.broadcast_to(out_, (m, 3)), True)


def glasses():
    """Round dark glasses in an ivory frame."""
    r = .262
    a = np.arange(24) / 24 * 2 * np.pi
    c = V(.365, 7.29, 0)
    c[2] = (before(c[0] + r * np.cos(a), c[1] + r * np.sin(a)) + .035).max()
    way = unit(V(.10, 0, 1))
    made = pair([hoop(c, way, r, .034, "frame", 10), disc(c, way, r * .985, "glass", .035)])
    t = np.linspace(-1, 1, 21)
    top = V(0, 7.38, 0)
    z = max(float(before([0.], [7.36])[0]) + .05, c[2])
    made.append(cord(np.stack([t * .125, top[1] - .035 * t ** 2 + .01, z + (c[2] - z) * t ** 2], 1), .028, "frame", "head", 8))
    side = c + V(r + .015, .06, -.02)
    arm = smooth([side, V(.90, 7.38, .30), V(1.00, 7.40, -.10), V(1.01, 7.38, -.52), V(.98, 7.22, -.72), V(.95, 7.02, -.76)], 50)
    made += pair([cord(even(arm, .04), .024, "frame", "head", 8, 1.5, np.broadcast_to(V(1, 0, 0), even(arm, .04).shape)), lathe([(1e-3, .03), (.02, .026), (.024, 0)], side + V(.0, 0, .02), V(0, 0, 1), "steel", "head", 10)])
    return made


def goggles():
    """Leather cups with green glass, on a strap: made for a boiler room."""
    c, way = V(.375, 7.30, .60), unit(V(.24, -.02, 1))
    x = unit(np.cross(V(0, 1, 0), way))
    y = np.cross(way, x)
    a = turns(65)
    s = np.linspace(0, 1, 12)[:, None]
    base = np.stack([c[0] + .355 * np.cos(a) * 1.0, c[1] + .345 * np.sin(a), 0 * a], -1)
    base[:, 0] = np.maximum(base[:, 0], .055)
    base[:, 2] = before(base[:, 0], base[:, 1]) + .015
    top = c + way * .32 + .265 * (np.cos(a)[:, None] * x + np.sin(a)[:, None] * y)
    k = (s ** .8)[..., None]
    g = base * (1 - k) + top * k
    g = g + (g - (c + way * .1)) * [1, 1, 0] * (.16 * np.sin(np.pi * s))[..., None] + .008 * lump(g, .25, 3)[..., None]
    cup = plate(g, .03, "leather", "leather", c + way * .1)
    front = c + way * .335
    cup += [hoop(front, way, .268, .036, "steel", 10), hoop(front - way * .05, way, .285, .020, "steel", 8), disc(front - way * .012, way, .262, "glass", .02), cord(even(base[:-1] + (base[:-1] - [c[0], c[1], 0]) * [.02, .02, 0] + V(0, 0, .012), .03, True), .030, "leather", "head", 8, closed=True)]
    for b in np.arange(6) / 6 * 2 * np.pi:                                 # the holes that let the damp out
        q = c + way * .20 + .315 * (np.cos(b) * x + np.sin(b) * y)
        cup.append(lathe([(.022, .012), (.034, .010), (.036, -.01)], q, unit(q - (c + way * .2)), "steel", "head", 10))
    cup.append(slab(ring_of(20, .055, .10, 5.), .03, "steel", .008, (c + V(.345, .02, -.02), V(.5, 0, -.86), V(0, 1, 0), unit(V(.86, 0, .5)))))
    made = pair(cup)
    made.append(cord(smooth([(-.10, 7.36, .84), (0, 7.40, .88), (.10, 7.36, .84)], 12), .040, "leather", "head", 8, .5))
    made.append(band(7.32, 7.50, -.10, .10, .030, "strap", (.80, 2 * np.pi - .80)))
    return made


def headband(y0, y1, tilt, gap, slot):
    """A strap round the head with a steel slide on either side."""
    made = [band(y0, y1, tilt, gap, .034, slot)]
    from director.sculpt import head_round
    for a in (1.95, -1.95):
        y = (y0 + y1) / 2 - tilt * (1 - np.cos(a)) / 2
        r = head_round(a, y) + gap + .045
        out_ = V(np.sin(a), 0, np.cos(a))
        made.append(slab(ring_of(24, .085, (y1 - y0) / 2 + .035, 8.), .02, "steel", .007, (out_ * r + V(0, y, BACK), np.cross(V(0, 1, 0), out_), V(0, 1, 0), out_)))
    return made


def lamp():
    """A doctor's lamp on a leather band: a bulb in a mirror, on a bent stem."""
    made = headband(7.98, 8.24, .55, .15, "leather")
    foot = V(.10, 8.11, .93)
    made.append(slab(ring_of(28, .15, .17, 6.), .035, "steel", .010, (foot, V(1, 0, -.1), V(0, 1, .1), V(.1, -.1, 1))))
    for y in (-.11, .11):
        made.append(lathe([(1e-3, .02), (.018, .016), (.024, 0)], foot + V(0, y, .004), V(0, 0, 1), "brass", "head", 10))
    c, way = V(.13, 8.80, 1.20), unit(V(-.05, -.16, 1))
    stem = smooth([foot, foot + V(.0, .0, .16), foot + V(.01, .06, .26), foot + V(.02, .22, .24), c - way * .24 + V(0, -.10, 0), c - way * .21], 40)
    made += [cord(even(stem, .03), .026, "steel", "head", 9), lathe([(1e-3, -.27), (.05, -.265), (.075, -.22), (.08, -.15), (.13, -.10), (.235, .02), (.30, .115), (.305, .12)], c, way, "shell", "head", 48)]
    bowl = skin_of(around_dish(c, way, [(.302, .125), (.27, .06), (.22, -.005), (.15, -.06), (.08, -.09), (.002, -.10)]), "mirror", flip=False)
    if (normals(bowl.p, bowl.f) @ way).sum() < 0:                          # it shines ahead
        bowl.f = bowl.f[:, ::-1]
    made += [bowl, hoop(c + way * .125, way, .303, .022, "steel", 9), lathe([(1e-3, .11), (.035, .105), (.060, .075), (.066, .04), (.05, -.01), (.035, -.09)], c, way, "bulb", "head", 24)]
    return made


def around_dish(c, way, rows, m=65):
    x = unit(np.cross(V(0, 1, 0), way))
    y = np.cross(way, x)
    a = np.linspace(0, 2 * np.pi, m)
    r = np.array(rows, float)
    return np.stack([np.asarray(c) + k * (np.cos(a)[:, None] * x + np.sin(a)[:, None] * y) + way * h for k, h in smooth(r, 24)])


def lens():
    """A big reading lens on a jointed arm, before one eye."""
    made = headband(7.95, 8.20, .50, .15, "leather")
    plate_ = V(-.26, 8.09, .90)
    out_ = unit(V(-.30, .12, 1))
    made.append(slab(ring_of(28, .15, .16, 7.), .04, "steel", .010, (plate_, unit(np.cross(V(0, 1, 0), out_)), V(0, 1, 0), out_)))
    c, way = V(-.42, 7.33, 1.24), unit(V(-.12, .02, 1))
    joint = V(-.36, 8.04, 1.20)
    made += [cord(smooth([plate_, plate_ + out_ * .14, joint + V(.05, .04, -.10), joint], 20), .026, "steel", "head", 9), lathe([(1e-3, -.085), (.05, -.08), (.062, -.05), (.062, .05), (.05, .08), (1e-3, .085)], joint, V(1, 0, .2), "brass", "head", 18),
             lathe([(1e-3, .16), (.06, .15), (.07, .12), (.07, .09), (.02, .085), (.02, .0)], joint + V(-.07, 0, 0), V(-1, 0, -.2), "brass", "head", 16),
             cord(smooth([joint, joint + V(-.02, -.10, .03), c + V(-.01, .50, .0)], 12), .028, "steel", "head", 9)]
    made += [hoop(c, way, .485, .036, "steel", 10, 1.3), hoop(c + way * .035, way, .470, .016, "steel", 7), disc(c, way, .475, "glass", .05, 64, 12)]
    return made
