"""Clothes of the nineteen-fifties, cut on the forms of tailor.py. Each function gives sheets and solids in the rest pose."""

import numpy as np
from scipy.interpolate import PchipInterpolator
from scipy.spatial import cKDTree

from director.tailor import CHEST, SOLE, Sheet, Solid, V, ball, bodice, cast, cord, drape, grid_net, join, lathe, limb, normals, smin, ss, tube, unit

TAU = 2 * np.pi
MIRROR = V(-1, 1, 1)


def mirrored(piece):
    """The same for his other side."""
    if isinstance(piece, list):
        return [mirrored(p) for p in piece]
    if isinstance(piece, Sheet):
        return Sheet(piece.p * MIRROR, piece.slot, piece.closed, piece.uv, piece.skin, not piece.flip, piece.play)
    return Solid(piece.p * MIRROR, piece.f[:, ::-1], piece.slot, piece.n * MIRROR, piece.uv, piece.skin)


def clear(sdf, p, d, rounds=4):
    """Move what is nearer to the form than `d` out to there."""
    e = .02
    for _ in range(rounds):
        g = sdf(p)
        n = unit(np.stack([sdf(p + e * a) - sdf(p - e * a) for a in np.eye(3)], -1))
        p = p + n * np.maximum(0, d - g)[..., None]
    return p


def tuck(piece, *over, d=.03, reach=.55):
    """Move what comes through the cloth of `over` in to `d` under it. The open edges of that cloth hold nothing in."""
    at, n = solid(*over)
    inner = np.concatenate([np.pad(np.ones((s.shape[0] - 2, s.shape[1] - 2 * (not s.closed)), bool), ((1, 1), (0, 0) if s.closed else (1, 1))).ravel() for s in over])
    tree = cKDTree(at)
    p = piece.p.reshape(-1, 3)
    for _ in range(2):
        far, k = tree.query(p, 3, workers=-1)
        g = ((p[:, None] - at[k]) * n[k]).sum(2)
        i = g.argmax(1)[:, None]
        push = np.maximum(0, g.max(1) + d) * inner[k].all(1) * (far[:, 0] < reach)
        p = p - np.take_along_axis(n[k], i[..., None], 1)[:, 0] * push[:, None]
    piece.p = p.reshape(piece.p.shape)
    if isinstance(piece, Solid):
        piece.n = normals(piece.p, piece.f)
    return piece


def solid(*pieces):
    """What a cloth over these cannot go into: points and normals."""
    at, n = [], []
    for s in pieces:
        if isinstance(s, tuple):
            at.append(s[0]), n.append(s[1])
        elif isinstance(s, Sheet):
            at.append(s.p.reshape(-1, 3)), n.append(s.normals().reshape(-1, 3))
        else:
            at.append(s.p), n.append(s.n)
    return np.concatenate(at), np.concatenate(n)


def calm(sheet, rounds=8, across=0):
    """Take out the small ripples that the threads of the drape leave along it. Its edges stay."""
    for _ in range(rounds):
        p = sheet.p
        q = p.copy()
        q[1:-1] = .5 * p[1:-1] + .25 * (p[:-2] + p[2:])
        sheet.p = q
    for _ in range(across):
        sheet.p = .5 * sheet.p + .25 * (np.roll(sheet.p, 1, 1) + np.roll(sheet.p, -1, 1))
    return sheet


def turned(sheet, edge, deep=.30, thick=.030, slot=None):
    """The cloth turned in along an edge ("hem", "top", "start" or "end"), so that it has a thickness."""
    p, n = sheet.p, sheet.normals()
    if edge in ("start", "end"):
        p, n = p.transpose(1, 0, 2), n.transpose(1, 0, 2)
    if edge in ("top", "end"):
        p, n = p[::-1], n[::-1]
    run = np.r_[0, np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=2).mean(1))]
    at = lambda d: np.stack([np.stack([np.interp(d, run, a[:, i, k]) for i in range(a.shape[1])]) for k in range(3) for a in (p,)], -1)
    way = unit(at(.12) - p[0])
    rows = [p[0], p[0] - n[0] * thick * .5 - way * .012, p[0] - n[0] * thick, at(deep * .5) - n[0] * thick * 1.1, at(deep) - n[0] * thick * 1.2]
    closed = sheet.closed and edge in ("hem", "top")
    flip = (edge in ("hem", "end")) != sheet.flip
    return Sheet(np.stack(rows), slot or sheet.slot, closed, skin=sheet if sheet.play else sheet.skin, flip=not flip)


def patch(sheet, outline, slot=None, off=.045, n=(14, 10), puff=0.):
    """A piece laid on a sheet: a pocket, a flap, a welt. `outline(a, b)` for a, b in 0..1 gives its place (u, v) on it."""
    a, b = np.meshgrid(np.linspace(0, 1, n[0]), np.linspace(0, 1, n[1]))
    u, v = outline(a, b)
    lift = off * np.minimum(1, 6 * np.minimum(np.minimum(a, 1 - a), np.minimum(b, 1 - b)) + .15) + puff * np.sin(np.pi * a) * np.sin(np.pi * b)
    p = sheet.at(u, v, lift)
    s = Sheet(p, slot or sheet.slot, skin=sheet)
    s.flip = (s.normals() * (p - sheet.at(u, v, -.5))).sum() < 0
    return s


def strip(sheet, path, wide, slot, off=.03, n=5, thick=.025):
    """A band along the places (u, v) of `path` on a sheet, `wide` across."""
    path = np.array(path, float)
    mid = sheet.at(path[:, 0], path[:, 1], off)
    nor = unit(sheet.at(path[:, 0], path[:, 1], off + .2) - mid)
    return band(mid, nor, wide, slot, n, thick, sheet)


def band(mid, nor, wide, slot, n=5, thick=.03, skin="trunk", closed=False):
    d = np.roll(mid, -1, 0) - np.roll(mid, 1, 0) if closed else np.gradient(mid, axis=0)
    side = unit(np.cross(unit(nor), unit(d)))
    wide = np.broadcast_to(wide, len(mid))
    prof = [(-1, -thick)] + [(k, thick * (0 if abs(k) == 1 else .35)) for k in np.linspace(-1, 1, n)] + [(1, -thick)]
    p = np.stack([mid + side * (wide * .5 * a)[:, None] + nor * b for a, b in prof], 0)
    s = Sheet(p, slot, closed, skin=skin)
    s.flip = (s.normals()[1:-1] * nor).sum() < 0
    return s


def button(at, normal, r=.085, slot="button", skin="trunk", holes=True):
    prof = [(1e-3, 0), (r, 0), (r * 1.02, r * .18), (r * .92, r * .34), (r * .72, r * .22), (1e-3, r * .20)]
    out = [lathe(prof, at, normal, slot, skin, 14)]
    if holes:
        x = unit(np.cross(normal, V(0, 1, 0)))
        y = np.cross(x, normal)
        for a, b in ((1, 1), (1, -1), (-1, 1), (-1, -1)):
            c = np.asarray(at) + (x * a + y * b) * r * .22 + unit(normal) * r * .17
            out.append(cord([c, c + unit(normal) * r * .10], r * .075, "thread", skin, 5))
    return out


# ---- On the legs ---------------------------------------------------------------------------------------------------

def leg_axis(form, y):
    k = np.array(sorted([(q[1], q[0], q[2]) for q in form.legs] + [(.6, .82, -.38), (2., .66, -.30), (-9.4, form.legs[-1][0], form.legs[-1][2] - .02)]))
    return np.interp(y, k[:, 0], k[:, 1]), np.interp(y, k[:, 0], k[:, 2])


def trousers(form, slot, waist=1.55, hem=-9.02, knee=.92, foot=.76, ease=.10, seat=.10, m=44, n=74, crease=.05, pleat=0., longer=1.014, stiff=.30, shoes=(), wear=1., rise=.50, fuller=2):
    """Both legs of a pair of trousers, his left one first. Each is a closed tube whose inner side, above the crotch, lies on the middle of him."""
    low = -1.55
    y = np.r_[np.linspace(hem, low, n - 24, endpoint=False), np.linspace(low, waist, 24)][:, None]
    a = np.arange(m)[None] / m * TAU
    cx, cz = leg_axis(form, y)
    cz = cz + .16 * ss(-6.5, hem, y) * (knee > .7)
    o = np.stack(np.broadcast_arrays(cx, y, cz), -1) + np.zeros((n, m, 1))
    d = np.broadcast_to(np.stack(np.broadcast_arrays(np.sin(a), 0 * a, np.cos(a)), -1), (n, m, 3))
    slack = ease + (seat - ease) * ss(-1.4, .2, y) - (seat - .05) * ss(.7, waist, y)
    skin = cast(lambda p: np.maximum(form.lower(p), -p[..., 0] - .07), o, d, np.where(d[..., 0] * 0 + y < 9, slack, 0), 3.4)
    wide = PchipInterpolator([hem, hem + 1.5, -4.3, -1.6, 9], [foot, foot + .05 * (knee - foot) + .02, knee, 1.12, 1.12])(y)
    cut = wide * (1 + .10 * np.cos(a) ** 2)
    cut = np.minimum(cut, np.where(np.sin(a) < 0, np.maximum(cx - .03, .1) / np.maximum(-np.sin(a), .02), 9))
    if knee > .7:
        r = np.maximum(skin, cut) * ss(-1.1, -1.9, y) + skin * (1 - ss(-1.1, -1.9, y))
    else:
        r = np.maximum(skin, cut * ss(-4.6, -7., y))                       # cut close to her
    if knee > .7:
        r = np.minimum(r, np.where(np.sin(a) < 0, np.maximum(cx - .0, .1) / np.maximum(-np.sin(a), .02), 9))
    p = o + d * r[..., None]
    p[..., 1] += rise * ss(-.9, .8, np.cos(a)) * ss(hem + 3, hem, y)       # the hem lies on the instep and falls to the heel
    leg = Sheet(p, slot, True, skin="leg")
    held = (ss(.9, 1.2, p[..., 1]) + (p[..., 0] < .02) * (p[..., 1] > -1.45)).clip(0, 1)
    give = (.02 + .30 * wear * ss(.6, -1.6, p[..., 1])) * np.where((p[..., 0] < .14) & (p[..., 1] > -1.45), .15, 1)
    drape(leg, solid((form.p, form.n), *shoes), .035, 1.0, (1.0, longer), stiff, pins=held, soft=give)
    calm(leg, 1 if knee > .7 else 5)
    if fuller > 1:
        leg.finer(fuller)
    m2 = leg.shape[1]
    b = np.arange(m2) / m2 * TAU
    if crease:                                                             # pressed in, front and back
        near = lambda c: np.exp(-(np.angle(np.exp(1j * (b - c))) / .10) ** 2)
        out = leg.normals()
        leg.p += out * (crease * (near(0) * ss(.5, -1.0, leg.p[..., 1]) + near(np.pi) * ss(-1.8, -3., leg.p[..., 1])))[..., None]
    if pleat:
        out = leg.normals()
        for c, k in ((0., 1.), (.42, .8)):
            q = np.angle(np.exp(1j * (b - c)))
            fold = np.where((q > -.02) & (q < .22), np.exp(-(q + .02) / .07), 0) - .35 * np.exp(-((q + .06) / .05) ** 2)
            leg.p += out * (pleat * k * fold * ss(-1.6, .9, leg.p[..., 1]))[..., None]
    tight = .22 if knee < .6 else .75 if knee < .8 else 1.
    leg.play = 1, lambda q: tight * (.05 + .36 * ss(-.6, -4.2, q[..., 1])) * ss(waist - .15, waist - .9, q[..., 1]) * np.where((abs(q[..., 0]) < .14) & (q[..., 1] > -1.6), .1, 1)
    return [leg, mirrored(leg)]


def turnups(legs, high=.42, slot=None):
    out = []
    for leg in legs:
        n = leg.normals()
        run = np.r_[0, np.cumsum(np.linalg.norm(np.diff(leg.p, axis=0), axis=2).mean(1))]
        at = lambda d, off: np.stack([[np.interp(d, run, (leg.p + n * off)[:, i, k]) for i in range(leg.shape[1])] for k in range(3)], -1)
        rows = [at(.10, -.02), at(0, -.02), at(0, .035), *(at(high * k, .065) for k in np.linspace(.04, .97, max(3, int(high * 16)))), at(high, .045), at(high - .04, .0)]
        out.append(Sheet(np.stack(rows), slot or leg.slot, True, skin=leg, flip=leg.flip))
    return out


def waistband(form, slot, y=1.55, high=.34, off=.085, n=96, skin="trunk", dip=.0):
    a = np.arange(n) / n * TAU
    rows = []
    for k, o in ((0, 0), (0, .02), (.2, .03), (.8, .03), (1, .02), (1, -.03), (.9, -.05)):
        h = y + (k - .5) * high - dip * np.cos(a)
        c = np.stack([0 * a, h, np.full(n, -.42)], -1)
        d = np.stack([np.sin(a), 0 * a, np.cos(a)], -1)
        rows.append(c + d * cast(form.trunk, c, d, off + o)[:, None])
    return Sheet(np.stack(rows), slot, True, skin=skin, play=(8, None))


def belt(form, slot, y=1.55, high=.26, off=.13, metal="metal", buckle=(.24, .19), loops=None):
    b = waistband(form, slot, y, high, off)
    out = [b]
    f = b.at(0, .5, .02)
    w, h = buckle
    q = np.linspace(0, TAU, 25)[:-1]
    sq = lambda c, k: np.sign(c) * abs(c) ** k
    ring = f + np.stack([w * sq(np.cos(q), .45), h * sq(np.sin(q), .45), .03 + 0 * q], -1)
    out.append(cord(ring, .032, metal, b, 6, closed=True))
    out.append(cord([f + V(-w, 0, .05), f + V(0, 0, .075), f + V(w, 0, .05)], .018, metal, b, 5))
    if loops:
        for t in (.09, .27, .42, .58, .73, .91):
            m = np.stack([b.at(t, k, .035) for k in (.0, .25, .5, .75, 1.)]) + np.array([[0, -.07, 0], [0, 0, 0], [0, 0, 0], [0, 0, 0], [0, .06, 0]])
            out.append(band(m, np.stack([unit(b.at(t, .5, .3) - b.at(t, .5, 0))] * 5), .10, loops, 3, .02, b))
    return out


# ---- Feet ----------------------------------------------------------------------------------------------------------

def foot_frame(form):
    """Where a foot stands: from the middle of its heel along the sole. Hers are shorter."""
    heel, toe = V(1.36, -SOLE, -1.52), V(1.84, -SOLE, 1.46)
    if form.w:
        toe = heel + (toe - heel) * .86
        heel, toe = heel + V(-.06, 0, .06), toe + V(-.06, 0, .06)
    ahead = toe - heel
    return heel, ahead / np.linalg.norm(ahead), np.linalg.norm(ahead)


def shoe(form, upper, sole="sole", heel_slot="sole", keys=None, heel=.26, thick=.085, open_=(.10, .52), top=None, lace="lace", laces=4, cap=True, topline=.62, tongue=True, m=40, sole_out=.05):
    """A man's shoe or boot, or a woman's flat one. `keys` along it from heel (0) to toe (1): half width, height of the upper."""
    at, d, long = foot_frame(form)
    side = np.cross(V(0, 1, 0), d)                                         # to his left
    k = np.array(keys or [(0, .10, .30), (.02, .30, .80), (.08, .39, 1.0), (.2, .41, 1.02), (.33, .40, 1.0), (.45, .43, .86), (.58, .50, .68), (.7, .53, .55), (.82, .49, .47), (.92, .37, .40), (.98, .19, .29), (1.0, .04, .16)])
    t = np.r_[0, .008, .02, .05, np.linspace(.09, .9, 26), .93, .953, .972, .985, .994, 1.]
    w, h = PchipInterpolator(k[:, 0], k[:, 1:], axis=0)(t).T
    lift = np.interp(t, [0, .3, .55, .75, 1], [heel, heel * .92, heel * .2, 0, .06])
    bend = .05 * np.sin(np.pi * t) ** 2                                    # a foot is not straight
    c = at + d * (t * long)[:, None] - side * bend[:, None] + V(0, 1, 0) * (lift + thick)[:, None]
    a = np.linspace(0, np.pi, m // 2 + 1)
    x, y = np.cos(a), np.sin(a)
    sq = lambda v, e: np.sign(v) * abs(v) ** e
    p = c[:, None] + side * (w[:, None] * sq(x, .72))[..., None] + V(0, 1, 0) * (h[:, None] * sq(y, .80))[..., None]
    p = np.concatenate([p[:1] * 0 + c[0], p, p[-1:] * 0 + c[-1]])      # closed down to the sole
    up = Sheet(p, upper, skin="foot", play=(9, None))                       # trousers lie on it
    up.flip = (up.normals() * (p - p.mean(1, keepdims=True))).sum() < 0
    out = [up]
    # The sole, a welt wider, and the heel under it.
    ring = np.r_[t, t[::-1][1:-1]]
    half = np.r_[np.ones(len(t)), -np.ones(len(t) - 2)]
    ww = np.interp(ring, t, w) + sole_out * np.interp(ring, [0, .03, .97, 1], [.6, 1, 1, .3])
    cc = np.stack([np.interp(ring, t, c[:, i]) for i in range(3)], -1)
    edge = cc + side * (ww * half)[:, None]
    ext = d * (np.interp(ring, [0, .05, .95, 1], [-1, 0, 0, 1]) * sole_out)[:, None]
    edge = edge + ext
    r0, r1 = edge + V(0, .012, 0), edge - V(0, thick, 0)
    s = Sheet(np.stack([cc, cc + (r0 - cc) * .8 + V(0, .012, 0), r0, r0 - V(0, thick * .5, 0) + (r0 - cc) * .02, r1, cc - V(0, thick, 0)]), sole, True, skin="foot", flip=False)
    s.flip = (s.normals()[2:5] * (s.p[2:5] - cc)).sum() < 0
    out.append(s)
    if heel > .08:
        sel = ring <= .30
        hw = ww[sel] * half[sel]
        order = np.argsort(np.arctan2(hw, ring[sel] - .15))
        e = r1[sel][order]
        floor = e.copy()
        floor[:, 1] = -SOLE
        mid = e.mean(0)
        g = Sheet(np.stack([e, e + (mid - e) * .02 + (floor - e) * .5, floor + (mid * [1, 0, 1] - floor * [1, 0, 1]) * .04, np.broadcast_to(mid * [1, 0, 1] + V(0, -SOLE, 0), e.shape)]), heel_slot, True, skin="foot")
        g.flip = (g.normals()[1] * (g.p[1] - mid)).sum() < 0
        out.append(g)
    face = up.at
    if cap:                                                                # the seam of the toe cap, and the facing's
        q = np.linspace(.0, 1, 24)
        for e in (.0, .012):
            out.append(cord(face(q, np.full(24, .835 + e) - .0 * np.sin(np.pi * q), .008), .010, "thread", "foot", 5))
    if laces:
        for i in range(laces):
            v = .36 + .055 * i
            q = np.linspace(.38, .62, 9)
            out.append(cord(face(q, np.full(9, v), .03 + .01 * np.sin(np.pi * (q - .38) / .24)), .024, lace, "foot", 6))
        bow = face(.5, .355, .05)
        for e in (-1, 1):
            q = np.linspace(0, 1, 12)
            loop = bow + side * (e * (.26 * np.sin(np.pi * q) ** .8 + .10 * q))[:, None] + V(0, -1, 0) * (.10 * np.sin(np.pi * q * .9) + .10 * q)[:, None] + d * (.10 * np.sin(TAU * q))[:, None]
            out.append(cord(loop, .02, lace, "foot", 5))
        for e in (0, 1):
            q = np.linspace(.33, .58, 16)
            out.append(cord(face(np.full(16, .345 + .31 * e), q, .010), .012, "thread", "foot", 5))
    return out


# ---- On the trunk --------------------------------------------------------------------------------------------------

def neck_ring(form, a, r=(.60, .60), y=(5.44, 5.74), z=-.52):
    """The seam a collar stands on, at the turn `a` round the neck: low in front, high behind."""
    k = (1 - np.cos(a)) / 2
    lean = -.30 * k
    return np.stack([r[0] * np.sin(a), y[0] + (y[1] - y[0]) * k, z + lean + r[1] * np.cos(a)], -1)


def stand_collar(form, slot, ring, leaf, stand=.36, points=.52, spread=.50, m=61, off=.07, gap=.025, sdf=None, tight=.0):
    """A shirt collar: a stand round the neck and the leaf that falls over it, with its two points."""
    a = np.linspace(gap, TAU - gap, m)
    base = ring(a)
    out = unit(np.stack([np.sin(a), 0 * a, np.cos(a)], -1))
    up = unit(V(0, 1, 0) + out * -.10)
    front = np.minimum(a, TAU - a)                                         # from the middle of the front
    fall = leaf + points * np.exp(-(front / .32) ** 2)
    way = np.where(a < np.pi, 1, -1) * spread * np.exp(-(front / .45) ** 2)
    side = np.stack([np.cos(a), 0 * a, -np.sin(a)], -1)
    prof = [(0, 0, 0), (.02, .35, 0), (.0, .8, 0), (.01, 1.0, 0), (.03, 1.07, 0), (.06, 1.02, 0)]
    rows = [base + out * r + up * (h * stand) for r, h, _ in prof]
    top = rows[-1]
    for k in np.linspace(.12, 1, 9):
        q = top - up * (fall * k)[:, None] + side * (way * fall * k)[:, None] + out * (.03 * np.sin(np.pi * k) + .05 * k)
        rows.append(q)
    p = np.stack(rows)
    p[6:] = clear(sdf or form.trunk, p[6:], off)
    s = Sheet(p, slot, skin="trunk")
    s.flip = (s.normals()[6:] * out).sum() < 0
    e = turned(s, "top", .12, .03)
    return [s, e]


def tie(form, slot, over, knot_y=5.46, end=1.4, wide=.62, narrow=.30, off=.05):
    """A four-in-hand: the knot, and the blade down the front of `over`, a function of (x, y) that gives the shirt."""
    n = 40
    y = np.linspace(knot_y - .16, end, n)
    half = np.interp(y, [end, end + .45, knot_y - .4, knot_y], [wide * .5, wide * .5, narrow * .42, narrow * .34])
    x = np.linspace(-1, 1, 11)
    half = np.minimum(half, 9)
    X = half[:, None] * x[None]
    tip = np.maximum(0, abs(x)[None]) * ss(end + .6, end, y)[:, None] * .34    # it ends in a point
    Y = y[:, None] + tip
    p = over(X, Y)
    dimple = -.05 * np.exp(-(x[None] / .22) ** 2) * ss(knot_y - 1.2, knot_y - .3, y)[:, None]
    p[..., 2] += off + .05 * (1 - x[None] ** 4) + dimple + .03 * ss(knot_y - .9, knot_y - .2, y)[:, None]
    blade = Sheet(p, slot, skin="trunk")
    blade.flip = blade.normals()[..., 2].sum() < 0
    a = np.arange(20) / 20 * TAU
    top = over(np.zeros(1), np.full(1, knot_y))[0]
    rows = []
    for k, w, dp in ((-.24, .02, .02), (-.23, narrow * .33, .10), (-.12, narrow * .44, .15), (.05, narrow * .60, .18), (.18, narrow * .70, .17), (.25, narrow * .60, .12), (.27, .02, .03)):
        e = lambda c: np.sign(c) * abs(c) ** .75
        rows.append(top + np.stack([w * e(np.sin(a)) + .02 * k, k + .015 * np.sin(a + 1), .10 + dp * e(np.cos(a))], -1))
    knot = Sheet(np.stack(rows), slot, True, skin="trunk", flip=False)
    knot.flip = (knot.normals() * (knot.p - top - V(0, 0, .1))).sum() < 0
    s = np.linspace(0, 1, 11)
    fold = over(-.10 + .22 * s, knot_y + .20 - .36 * s)
    fold[:, 2] = top[2] + .285 - .02 * s
    return [blade, knot, turned(blade, "start", .1), turned(blade, "end", .1)]


def sleeve(form, slot, start=(1.56, 4.46, -1.0), wide=(.76, .72), wrist=.44, elbow=.58, upto=1., m=36, n=46, longer=1.018, stiff=.15, ease=.05, cap=.16, wear=.6, under=(), hold=.93, pins=None, fuller=2):
    """His left sleeve, from inside the armhole. `upto` is how much of the arm it covers."""
    arm = np.array([k[:3] for k in form.arm])
    r = np.array([k[3] for k in form.arm])
    x = -.38 * form.w
    s = V(*start) + V(x, 0, 0)
    path = [s, s + (arm[0] - s) * .55 + V(.02, -.02, 0), arm[0] + V(.10, -.38, -.01), *arm[1:]]
    run = np.r_[0, np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))]
    whole = run[-1]
    full = [wide[0], wide[0] * .99, wide[0] * .90, r[1] + .17, elbow + .06, elbow, elbow * .97, wrist + .03, wrist]
    if upto < 1:
        at = np.linspace(0, whole * upto, 9)
        path = np.stack([np.interp(at, run, np.array(path)[:, k]) for k in range(3)], -1)
        full = np.interp(at, run, full[:len(run)])
        full[-3:] = np.maximum(full[-3:], wrist)
    else:
        full = full[:len(path)]
    deep = np.array(full) * np.interp(np.linspace(0, 1, len(full)), [0, .3, 1], [wide[1] / wide[0], .98, 1.])
    p, mid, d = tube(path, full, deep, m, steps=n, ahead=V(0, 0, 1))
    k = np.linspace(0, 1, n)
    p[..., 1] += cap * (ss(.0, .10, k) * ss(.30, .10, k))[:, None] * np.maximum(0, p[..., 0] - mid[:, None, 0]) / wide[0]          # the head of the sleeve
    g = Sheet(p, slot, True, skin="arm")
    g.flip = (g.normals() * (p - mid[:, None])).sum() < 0
    held = np.broadcast_to((ss(.16, .08, k) + ss(hold, 1., k))[:, None], (n, m)).clip(0, 1) if pins is None else pins
    give = np.broadcast_to((.03 + .26 * wear * ss(.12, .35, k))[:, None], (n, m))
    drape(g, solid((form.p, form.n), *under), ease, .8, (1.0, longer), stiff, pins=held, soft=give)
    loose = lambda q: np.broadcast_to(((.05 + .24 * min(1, wear + .3) * ss(.16, .40, np.linspace(0, 1, len(q)))) * ss(.07, .16, np.linspace(0, 1, len(q))) * (1 if upto < .8 else 1 - .96 * ss(.84, .97, np.linspace(0, 1, len(q)))))[:, None], q.shape[:2])
    g.play = 4, loose
    return g.finer(fuller) if fuller > 1 else g


def cuff(sleeve_, slot, high=.55, wide=1.04, skin=None, buttons=None):
    """A band round the end of a sleeve."""
    p = sleeve_.p
    c0, c1 = p[-1].mean(0), p[-5].mean(0)
    d = unit(c0 - c1)
    rim = (p[-1] - c0)
    rows = [c0 + rim * (.96 if wide > 1 else wide - .05) - d * high * .5, c0 + rim * wide - d * high * .5, c0 + rim * wide * 1.02, c0 + rim * wide * 1.02 + d * high * .46, c0 + rim * wide + d * high * .5, c0 + rim * (wide - .10) + d * high * .5, c0 + rim * (wide - .12) + d * high * .2]
    s = Sheet(np.stack(rows), slot, True, skin=skin or sleeve_)
    s.flip = (s.normals()[1:4] * rim).sum() < 0
    return s


def around(form, sdf, x, y, off):
    """The front of a trunk at (x, y), `off` out."""
    x, y = np.broadcast_arrays(np.asarray(x, float), np.asarray(y, float))
    o = np.stack([x, y, np.full(x.shape, -.6)], -1)
    d = np.broadcast_to(V(0, 0, 1), o.shape)
    o = o.copy()
    o[..., 2] += cast(sdf, o, d, off)
    return o


def jacket(form, slot, hem=-2.05, button_y=1.75, vee=.62, ease=(.20, .26, .30), lap=.055, cutaway=.42, m=97, rows=(44, 26), pad=(.06, .06), gorge=5.36, ring=None, drape_=True, solid_=(), flare=0., waist_y=1.7, stiff=.30, longer=1.01, round_=.30, open_=None):
    """The body of a jacket, open in front above its button. `ease` at the chest, the waist and the hip. Rows go up from the hem,
    columns from his left front edge round his back to the right one."""
    sdf = form.block(*pad)
    ring = ring or (lambda a: neck_ring(form, a, (.69, .70), (gorge, 5.76)) if not form.w else neck_ring(form, a, (.66, .62), (5.10, 5.46), -.55))

    def edge(s):
        """The turn of the front edge at each row."""
        k = np.arange(len(s))
        low, high = rows
        y = hem + (CHEST - hem) * np.minimum(k / low, 1)
        t = np.clip((k - low) / (high - 1), 0, 1)
        e = np.interp(y, [hem, hem + .7, button_y - .5, button_y, CHEST], [cutaway, cutaway * .45, -lap, -lap, .20 * vee / .62])
        up = np.interp(t, [0, .3, .6, .85, 1], np.array([.20, .30, .46, .66, .86]) * vee / .62)
        return np.where(k < low, e, up) if open_ is None else np.interp(np.where(k < low, y, CHEST + 1.86 * t), *open_)

    def turns(s):
        e = edge(s)[:, None]
        return e + (TAU - 2 * e) * np.linspace(0, 1, m)[None]

    def slack(a, y):
        c, w, h = ease
        o = np.interp(y, [hem, waist_y - 1.6, waist_y, 3.2, 4.4, 5.4], [h, h, w, c, c * .8, c * .42])
        front = np.minimum(a % TAU, TAU - a % TAU)
        return o + .035 * np.where(a < np.pi, 1, -1) * ss(.35, .10, front) * (y < button_y + .3)
    p = bodice(form, turns, hem, ring, slack, rows, sdf, .997 + flare)
    u = np.linspace(0, 1, m)
    corner = round_ * np.exp(-(np.minimum(u, 1 - u) * 6 / .42) ** 2)       # the fronts are cut away round
    p[..., 1] += corner[None] * ss(hem + 1.2, hem, p[..., 1])
    g = Sheet(p, slot, skin="trunk", play=(8, None))                       # a jacket lies on it
    g.flip = (g.normals() * (p - V(0, 2, -.42)) * [1, 0, 1]).sum() < 0
    if drape_:
        y = p[..., 1]
        held = ss(3.7, 4.3, y)
        give = .02 + .16 * ss(4.2, 2.6, y)
        give = give * (.35 + .65 * ss(0, .12, np.minimum(u, 1 - u)))[None]
        drape(g, solid((form.p, form.n), *solid_), .06, .8, (1.0, longer), stiff, pins=held, soft=give)
    g.edge = edge

    def loose(q):
        """Sewn on at the shoulders, buttoned in front, free below."""
        x, y, z = q[..., 0], q[..., 1], q[..., 2]
        r = np.interp(y, [min(hem, waist_y - 1.2), waist_y - .4, waist_y + .5, 3.2, 4.1], [.9, .30, .16, .10, 0]) * (1 - ss(1.1, 1.6, abs(x)) * ss(2.9, 3.5, y))
        shut = (abs(x) < .6) & (z > 0) & (y < button_y + .2) & (y > waist_y - .9 if hem < .9 else True) if open_ is None else False
        belted = ss(hem + .30, hem + .75, y) if .9 < hem else 1.                 # what ends under a belt stays there
        return r * np.where(shut, .15 + .85 * ss(.15, .6, abs(x)), 1) * belted
    g.play = 3, loose
    return g.finer(2)


def along_row(sheet, w, v, right=False):
    """`w` decimetres in from the front edge along the row at height fraction `v`: its (u, v)."""
    long = np.linalg.norm(np.diff(sheet.p, axis=1), axis=2).sum(1)
    u = np.asarray(w, float) / np.interp(np.asarray(v, float) * (len(long) - 1), np.arange(len(long)), long)
    return (1 - u if right else u), v


def row_at(sheet, y, column=0):
    """The height fraction at which a front edge passes `y`."""
    h = sheet.p[:, column, 1]
    k = np.argmax(h >= y)
    return (k - 1 + (y - h[k - 1]) / (h[k] - h[k - 1])) / (len(h) - 1) if k else 0.


def lapels(coat, slot, low, high=.965, shape=((0, 0), (.12, .24), (.35, .52), (.62, .74), (.86, .88)), notch=.30, off=.055, roll=.075, n=(46, 13), shawl=False):
    """Both lapels, folded back from the front edges between the heights `low` and `high` (fractions) of the coat. `shape`: how
    wide, along the fold; the last place is its point, from where the top runs in to the gorge."""
    out = []
    k = np.linspace(0, 1, n[0])
    b = np.linspace(0, 1, n[1])
    s = np.array(shape, float)
    peak = s[-1, 0]
    width = np.where(k <= peak, PchipInterpolator(s[:, 0], s[:, 1])(np.minimum(k, peak)), np.interp(k, [peak, 1], [s[-1, 1], notch if not shawl else s[-1, 1]]))
    for right in (False, True):
        v = low + (high - low) * k
        W = width[:, None] * b[None]
        Vv = np.broadcast_to(v[:, None], W.shape)
        u, w = along_row(coat, W, Vv, right)
        lift = off * (.55 + .45 * b)[None] + roll * np.exp(-((W - .05) / .09) ** 2) * ss(0, .03, W) * ss(0, .1, k)[:, None]
        lift = lift * np.where(b == 0, 0, 1)[None]
        lift[:, -1] -= .018
        p = coat.at(u, w, lift)
        g = Sheet(p, slot, skin=coat)
        g.flip = (g.normals() * (p - coat.at(u, w, lift - .2))).sum() < 0
        out += [g, turned(g, "end", .14, .028)] + ([] if shawl else [turned(g, "top", .14, .028)])
    return out


def coat_collar(coat, slot, wide=(.46, .74), stand=.26, reach=.60, start=.05, off=.075, n=81, slant=.30, shawl=False):
    """The collar of a jacket: up from the neck seam, over, and down on the coat. `wide` behind and in front, `start` how far from the front edge it begins."""
    top = coat.p[-1]
    m = len(top)
    u = np.linspace(start, 1 - start, n)
    front = np.minimum(u, 1 - u)
    seam = coat.at(u, 1.)
    middle = seam.mean(0)
    out = unit((seam - middle) * [1, 0, 1])
    rise = stand * ss(0, .16, front - start + .02)
    fall = np.interp(front, [start, start + .16, .5], [wide[1], (wide[0] + wide[1]) / 2, wide[0]])
    side = ss(start, start + .22, front)[:, None] * .07                       # it leans on the neck
    rows = [seam - out * .03 - V(0, .10, 0), seam - out * (.035 + side * .6) + V(0, 1, 0) * (rise * .55)[:, None], seam - out * (.03 + side) + V(0, 1, 0) * (rise * .92)[:, None], seam + out * (.02 - side) + V(0, 1, 0) * (rise * 1.04)[:, None],
            seam + out * (.075 - side * .7) + V(0, 1, 0) * (rise * .88)[:, None]]
    long = np.linalg.norm(np.diff(coat.p, axis=0), axis=2)
    runs = np.concatenate([np.zeros((1, m)), np.cumsum(long[::-1], 0)])      # from the seam down each column
    for k in np.linspace(0, 1, 9):
        d = fall * k
        lead = slant * k * np.where(u < .5, 1, -1) * ss(start + .10, start, front)
        uu = u - lead * .1
        c = np.clip(uu * (m - 1), 0, m - 1)
        ci = np.rint(c).astype(int)
        v = 1 - np.array([np.interp(q, runs[:, i], np.arange(len(runs))) for q, i in zip(d, ci)]) / (len(runs) - 1)
        q = coat.at(uu, v, off + .035 * np.sin(np.pi * k) - .02 * (k == 1))
        rows.append(q)
    p = np.stack(rows)
    g = Sheet(p, slot, skin=coat)
    g.flip = (g.normals()[6:] * out).sum() < 0
    return [g, turned(g, "top", .14, .028), turned(g, "start", .14, .028), turned(g, "end", .14, .028)]


def shirt(form, slot, off=.05, low=.9, m=33, rows=(20, 22), span=1.35, ring=None):
    """The front of a shirt, as much as a jacket leaves open."""
    ring = ring or (lambda a: neck_ring(form, a))
    t = lambda s: np.broadcast_to(np.linspace(-span, span, m)[None], (len(s), m))
    p = bodice(form, t, np.full(m, low), ring, lambda a, y: np.full(np.broadcast(a, y).shape, off), rows)
    g = Sheet(p, slot, skin="trunk", play=(8, None))                       # a jacket lies on it
    g.flip = g.normals()[..., 2].sum() < 0
    return g


# ---- Hers ----------------------------------------------------------------------------------------------------------

def closed_top(form, slot, hem, ring, ease=.05, m=96, rows=(24, 24), sdf=None, drape_=.0, longer=1.0, stiff=.1, hang=0., finer=2, skin="trunk"):
    """A bodice, a pullover or a singlet: shut all round. `ease(turn, y)` or a number."""
    e = ease if callable(ease) else (lambda a, y: np.full(np.broadcast(a, y).shape, ease))
    t = lambda s: np.broadcast_to((np.arange(m) / m * TAU)[None], (len(s), m))
    p = bodice(form, t, hem, ring, e, rows, sdf, hang)
    g = Sheet(p, slot, True, skin=skin)
    g.flip = (g.normals() * (p - V(0, 2, -.42)) * [1, 0, 1]).sum() < 0
    if drape_:
        y = p[..., 1]
        drape(g, solid((form.p, form.n)), .035, .7, (1.0, longer), stiff, pins=ss(3.6, 4.2, y), soft=.01 + drape_ * ss(4.1, 2.8, y))
        g.play = 2, lambda q: (.02 + 1.2 * drape_) * ss(4.1, 2.6, q[..., 1]) * ss(hem, hem + .3, q[..., 1])
    return g.finer(finer) if finer > 1 else g


def hull(r, a):
    """The rounds of radius `r` at the turns `a`, stretched tight, as cloth goes over two legs."""
    c = np.cos(a[None, :] - a[:, None])
    h = np.where(c > 1e-3, 1, 0)
    support = np.max(r[:, None, :] * c[None], axis=2)                      # how far out it reaches each way
    with np.errstate(divide="ignore", invalid="ignore"):
        q = np.where(h[None] > 0, support[:, None, :] / np.where(h > 0, c, 1)[None], 9e9)
    return q.min(2)


def pencil(form, slot, waist=1.6, hem=-5.5, ease=.07, narrow=.92, m=96, n=56, kick=True):
    """A narrow skirt, cut over the hips and in towards the knees."""
    a = np.arange(m) / m * TAU
    y = np.linspace(hem, waist, n)
    o = np.stack([0 * y, y, np.interp(y, [-6, -3, 0, 2], [-.62, -.30, -.42, -.30])], 1)[:, None] + np.zeros((n, m, 3))
    d = np.broadcast_to(np.stack([np.sin(a), 0 * a, np.cos(a)], -1), (n, m, 3))
    r = hull(cast(form.lower, o, d, np.interp(y, [hem, -1, .6, waist], [ease, ease, ease * .8, .045])[:, None], 3.6), a)
    for i in range(n - 2, -1, -1):                                         # it does not follow the thighs in, only a little
        r[i] = np.where(y[i] < -.6, np.maximum(r[i], r[i + 1] * (1 - .0052 / narrow)), r[i])
    if kick:
        q = np.angle(np.exp(1j * (a - np.pi)))
        r += .10 * (np.exp(-((q - .05) / .06) ** 2) - np.exp(-((q + .05) / .05) ** 2)) * ss(hem + 1.7, hem + 1.2, y)[:, None]
    g = Sheet(o + d * r[..., None], slot, True, skin="skirt")
    g.flip = (g.normals() * d).sum() < 0
    held = np.broadcast_to(ss(waist - .7, waist - .3, y)[:, None], (n, m))
    drape(g, solid((form.p, form.n)), .04, .6, (1.0, 1.0), .35, pins=held, soft=np.broadcast_to(.09 * ss(waist - .4, -2, y)[:, None], (n, m)))
    g.play = 2, lambda q: 3.2 * ss(waist - .15, -1.6, q[..., 1]) ** 1.5
    return calm(g, 4).finer(2)


def swing(form, slot, waist=1.6, hem=-5.9, wide=4.3, folds=12, deep=.52, m=240, n=46, seed=3, gather=.045, under=.80, shape=.72, settle=1.5, longer=1.0):
    """A full skirt over a petticoat: a circle of cloth, that falls into folds by itself."""
    rng = np.random.default_rng(seed)
    a = np.arange(m) / m * TAU
    y = np.linspace(hem, waist, n)
    t = (waist - y) / (waist - hem)
    o = np.stack([0 * y, y, np.interp(t, [0, .25, 1], [-.21, -.42, -.42])], 1)[:, None] + np.zeros((n, m, 3))
    d = np.broadcast_to(np.stack([np.sin(a), 0 * a, np.cos(a)], -1), (n, m, 3))
    skin = cast(form.lower, o, d, .06, 3.4)
    r = np.maximum(skin * (y > -1.2)[:, None], skin[-1][None] + (wide - skin[-1][None]) * (t ** shape)[:, None])
    warp = a + sum(rng.uniform(.10, .30) / k * np.sin(k * a + rng.uniform(0, TAU)) for k in (2, 3, 5))
    wave = np.cos(folds * warp)
    amp = deep * ss(.10, .9, t)[:, None] * (.75 + .25 * np.sin(3 * a + 1)[None])
    pleats = gather * np.cos(folds * 3 * a + 2 * np.sin(5 * a))[None] * (ss(.55, .05, t) * ss(0, .03, t))[:, None]
    p = o + d * (r + amp * wave[None] + pleats)[..., None]
    g = Sheet(p, slot, True, skin="skirt")
    g.flip = (g.normals() * d).sum() < 0
    petticoat = Sheet(o + d * (np.maximum(skin * (y > -1.2)[:, None], skin[-1][None] + (wide * under - skin[-1][None]) * (t ** shape)[:, None]) - .02)[..., None], slot, True)
    petticoat.flip = g.flip
    held = np.broadcast_to(ss(.035, .0, t)[:, None], (n, m))
    drape(g, solid((form.p, form.n), petticoat), .03, settle, (1.0, longer), .10, pins=held, rounds=8)
    g.play = 2, lambda q: np.where(q[..., 1] > waist - .12, 0, np.where(q[..., 1] < .2, 4.5, .15 + 3 * (waist - q[..., 1])))
    return calm(g, 12, 1).finer(2)


def underskirt(form, waist, hem, wide, folds=17, m=200, n=30, seed=8):
    """Stiff net, layer on layer, that holds a full skirt out: nobody sees more of it than its frill."""
    g = swing(form, "petticoat", waist, hem, wide, folds, .12, m=m, n=n, seed=seed, gather=0., under=.94, settle=.3)
    g.play = 1, lambda q: 1.5 * ss(waist - .1, waist - 1.6, q[..., 1])
    return g


def foot(form, heel):
    """Her bare foot on a heel that high, as a distance."""
    at, d, long = foot_frame(form)
    side = np.cross(V(0, 1, 0), d)
    up = lambda t: np.interp(t, [0, .25, .5, .72, 1], [heel, heel * .95, heel * .45, .06, .07])
    c = lambda t, h, x=0.: at + d * (t * long) + V(0, 1, 0) * (up(t) + h) + side * x
    ankle = V(*form.legs[-1][:3])

    def sdf(p):
        q = np.stack([abs(p[..., 0]), p[..., 1], p[..., 2]], -1)
        g = limb(q, [(*c(.10, .27), .235), (*c(.35, .27), .24), (*c(.62, .20), .20), (*c(.80, .17), .165)], 10)
        g = smin(g, limb(q, [(*ankle, .235), (*c(.30, .52), .27), (*c(.55, .30), .22)], 10), .25)
        g = smin(g, limb(q, [(*(ankle + V(0, .2, 0)), .235), (*c(.12, .45), .22), (*c(.10, .27), .23)], 8), .2)
        local = np.stack([(q - c(.70, .17)) @ side, q[..., 1] - c(.70, .17)[1], (q - c(.70, .17)) @ d], -1)
        g = smin(g, ball(local, V(0, 0, 0), V(.40, .17, .62)), .18)
        local = np.stack([(q - c(.88, .13)) @ side, q[..., 1] - c(.88, .13)[1], (q - c(.88, .13)) @ d], -1)
        return smin(g, ball(local, V(0, 0, 0), V(.31, .13, .36)), .15)
    return sdf, c, side, d, up, long


def pump(form, slot, heel=.62, sole="sole", throat=.66, side_=(66, 50, 22, 24), point=.13, m=112, n=15):
    """A court shoe on her left foot, cut low, with a slender heel; with hardly any `heel` it is a ballet shoe. It is laid on the
    foot by rays: round it from behind the heel by the toe, and up from the sole to the opening, whose height `side_` gives in
    degrees at the back, the ankle, the waist and before the `throat`. From there on it goes over the toes."""
    sdf, c, side, d, up, long = foot(form, heel)
    b = np.linspace(0, 1, m // 2 + 1)
    back, toe = .10, .84
    t = np.interp(b, [0, .20, .74, 1], [back, back, toe, toe])
    turn = np.interp(b, [0, .20, .74, 1], [np.pi, np.pi / 2, np.pi / 2, 0])
    t, turn = np.r_[t, t[-2:0:-1]], np.r_[turn, -turn[-2:0:-1]]
    level = side * np.sin(turn)[:, None] + d * np.cos(turn)[:, None]
    mid = np.stack([c(k, .19) for k in t])
    behind = ss(np.pi / 2, np.pi, abs(turn))
    high = np.interp(t, [back, .30, throat - .18, throat - .10], [side_[1], side_[2], side_[2], side_[3]]) + (side_[0] - side_[1]) * behind
    high = np.radians(high + (90 - high) * ss(throat - .15, throat, t) * (abs(turn) < 1.6))
    low = np.radians(-30)
    rows = []
    for k in np.linspace(0, 1, n):
        a = low + (high - low) * k
        aim = level * np.cos(a)[:, None] + V(0, 1, 0) * np.sin(a)[:, None]
        q = mid + aim * cast(sdf, mid, aim, .035, 1.5, 60)[:, None]
        rows.append(q + d * (point * np.maximum(0, np.cos(turn)) ** 3 * np.cos(np.clip(a, 0, 2)))[:, None])
    base = rows[0].copy()
    floor = np.stack([c(k, -.02) for k in np.clip(((rows[0] - at_heel(form)) @ d) / long, 0, 1.0)])
    base[:, 1] = floor[:, 1]
    p = np.stack([base, *rows])
    g = Sheet(p, slot, True, skin="foot", play=(9, None))
    g.flip = (g.normals()[2:6] * (p[2:6] - mid)).sum() < 0
    cc = base * .5 + np.roll(base[::-1], 1, 0) * .5                        # the middle of the sole, column by column
    out_ = unit((base - cc) + 1e-9)
    s = Sheet(np.stack([cc, cc + (base - cc) * .7, base + out_ * .02, base + out_ * .02 - V(0, .045, 0), cc - V(0, .05, 0)]), sole, True, skin="foot")
    s.flip = (s.normals()[2:4] * (s.p[2:4] - cc)).sum() < 0
    out = [g, turned(g, "top", .10, .03), s]
    if heel > .15:
        a = np.arange(20) / 20 * TAU
        rows = []
        for k in np.linspace(0, 1, 12):
            mid_ = c(.105 + .035 * k, -.04) * [1, 0, 1] + V(0, -SOLE + (heel - .01) * (1 - k), 0)
            r = .205 * (1 - k) ** 2.2 + .058 + .018 * k ** 6
            rows.append(mid_ + (side[None] * np.sin(a)[:, None] * r) + d[None] * (np.cos(a) * (r * 1.02 + .05 * (1 - k) ** 2))[:, None])
        rows.append(np.broadcast_to(rows[-1].mean(0), rows[-1].shape))
        h = Sheet(np.stack(rows), slot, True, skin="foot")
        h.flip = (h.normals()[2:8] * (h.p[2:8] - h.p[2:8].mean(1, keepdims=True))).sum() < 0
        out.append(h)
    return out


def at_heel(form):
    return foot_frame(form)[0]


def bare_legs(form, slot, heel, top=-3.6, seam=None, h=.075):
    """Her legs and feet below a skirt."""
    f = foot(form, heel)[0] if heel is not None else form.leg
    p, n, faces = grid_net(lambda q: np.maximum(smin(form.leg(q), f(q), .10) if heel is not None else form.leg(q), q[..., 1] - top), (.35, -9.5, -2.2), (2.6, top + .3, 1.5), h)
    if heel is not None:                                                   # her foot stands on the sole, not in it
        at, d, long = foot_frame(form)
        t = np.clip(((p - at) @ d) / long, 0, 1)
        p[:, 1] = np.maximum(p[:, 1], np.stack([foot(form, heel)[1](k, .045)[1] for k in np.linspace(0, 1, 65)])[np.rint(t * 64).astype(int)])
    a = Solid(p, faces, slot, n, None, "foot")
    out = [a, mirrored(a)]
    if seam:
        y = np.linspace(-8.9, top - .1, 60)
        cx, cz = np.interp(y, [k[1] for k in form.legs[::-1]], [k[0] for k in form.legs[::-1]]), np.interp(y, [k[1] for k in form.legs[::-1]], [k[2] for k in form.legs[::-1]])
        o = np.stack([cx, y, cz], 1)
        d = np.broadcast_to(V(0, 0, -1), o.shape)
        s = cord(o + d * cast(lambda q: np.minimum(form.leg(q), f(q)), o, d, .0, 1.2)[:, None], .010, seam, "foot", 5)
        out += [s, mirrored(s)]
    return out


def pearls(form, ring, slot="pearl", r=.05, off=.05, skin="trunk", sdf=None):
    """Beads along a closed curve that lies on her."""
    p = clear(sdf or form.trunk, ring, off)
    run = np.r_[0, np.cumsum(np.linalg.norm(np.diff(np.r_[p, p[:1]], axis=0), axis=1))]
    k = int(run[-1] / (r * 2.06))
    at = np.stack([np.interp(np.arange(k) / k * run[-1], run, np.r_[p, p[:1]][:, i]) for i in range(3)], -1)
    prof = [(1e-3, -1), (.5, -.866), (.866, -.5), (1, 0), (.866, .5), (.5, .866), (1e-3, 1)]
    return join([lathe([(a * r, b * r) for a, b in prof], q, V(0, 1, .2), slot, skin, 10) for q in at])
