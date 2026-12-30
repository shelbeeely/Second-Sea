"""What the splicers carry and what lies about in Rapture, made anew after the owner's archive (REF-28); see sculpt.py.
A thing that is worn on the body comes in units, one stick of dynamite or one flower: each knows its place on the body and
the way out there, and src/things.h moves it onto whatever cloth somebody has on."""

import numpy as np

from director.act_jack import ss, unit
from director.sculpt import (BACK, around_rows, coloured, creased, even, face, grid_normals, head_round, lump, petals, plate, ring_of, skin_of, slab, smooth,
                             turning, turns)
from director.tailor import Form, Solid, V, cast, cord, lathe, normals, on_trunk


def moved(solids, turn=np.eye(3), to=(0, 0, 0)):
    for s in solids:
        s.p = s.p @ np.asarray(turn).T + np.asarray(to, float)
        if np.linalg.det(turn) < 0:
            s.f = s.f[:, ::-1]
    return solids


# ---- On the body ---------------------------------------------------------------------------------------------------------

def flower(sex):
    """A red silk dahlia for the lapel. One unit."""
    f, rng = Form(sex), np.random.default_rng(8)
    at = V(.95 - .10 * (sex == "f"), 4.30, 0)
    turn = .62
    p = on_trunk(f, turn, at[1], .05)
    n = unit(V(np.sin(.45), .16, np.cos(.45)))
    layers = [(4, .20, .11, .10, .10), (5, .26, .14, .35, .07), (6, .33, .165, .62, .045), (7, .39, .18, .88, .02), (8, .44, .19, 1.12, .0), (8, .46, .19, 1.38, -.02)]
    made = petals(p + n * .05, n, layers, "petal", rng, .85)
    made += petals(p + n * .03, n, [(3, .50, .12, 1.5, -.03)], "leaf", rng, .8)
    return [(made, p, n)]


def stick(rng, high=.52, r=.125):
    """One of dynamite, upright: red paper, a printed band, both ends crimped, a fuse."""
    half = np.array([0, .080, .092, .130, .142, .200, .212, high - .03, high - .012, high])
    y = np.r_[-half[:0:-1], half]
    k = np.interp(abs(y), [0, high - .03, high - .012, high], [1, 1, .93, .72])
    a = np.linspace(0, 2 * np.pi, 15)
    g = np.stack(np.broadcast_arrays(r * k[:, None] * np.sin(a), y[:, None], r * k[:, None] * np.cos(a)), -1)
    g = g + .004 * lump(g + rng.normal(size=3) * 5, .2, 1)[..., None] * [1, 0, 1]
    band_ = np.where((abs(y) < .085) | (abs(abs(y) - .171) < .03), 1., 0)[:, None]
    made = [skin_of(g, "paper", (0, 0, 0), band_)]
    for e in (-1, 1):
        made.append(lathe([(r * .74, e * high), (r * .5, e * (high - .012)), (1e-3, e * (high - .015))], V(0, 0, 0), V(0, 1, 0), "end", "head", 14))
        m = made[-1]
        if (normals(m.p, m.f)[:, 1].sum() > 0) != (e > 0):
            m.f = m.f[:, ::-1]
    b = rng.uniform(0, 6)
    made.append(cord(smooth([(0, high - .02, 0), (0, high + .07, 0), (.05 * np.sin(b), high + .16, .05 * np.cos(b)), (.13 * np.sin(b + .8), high + .20 * rng.uniform(.7, 1.2), .10 * np.cos(b + .8))], 12), .016, "fuse", "head", 6))
    return made


def dynamite(sex):
    """A belt of it, and a strap of it over each shoulder."""
    f, rng = Form(sex), np.random.default_rng(6)
    units, gap = [], .285

    def along(path, up=None):
        """Sticks across a line on the body, the webbing they are sewn to in pieces under them."""
        fine = even(path, .02)
        n = f_out(fine)
        s = np.arange(0, len(fine), int(round(gap / .02)))[1:-1]
        for i in s:
            d = unit(fine[min(i + 4, len(fine) - 1)] - fine[i - 4])
            z = unit(n[i] - d * (n[i] @ d))
            y = np.cross(z, d)
            y = -y if (y[1] < -.3 or (abs(y[1]) < .3 and y[0] * np.sign(fine[i, 0] + 1e-6) < 0)) else y
            x = np.cross(y, z)
            t = np.stack([x, y, z], 1)
            made = moved(stick(rng), t @ turning((0, 0, 1), rng.normal(0, .03)) @ turning((0, 1, 0), rng.uniform(0, 6)), fine[i] + z * .17)
            for h in (-.30, .30):                                          # two loops of webbing hold each, and lie on those next to it
                b = np.linspace(-1, 1, 21)
                loop = np.stack([b * (gap / 2 + .012), 0 * b + h, .02 + .285 * np.clip(1 - (b * 1.12) ** 2, 0, 1) ** .5], 1)
                g = np.stack([loop + [0, e, 0] for e in (-.055, .055)])
                made += moved(plate(g, .014, "web", "web", (0, h, -1)), t, fine[i])
            b = slab(np.array([(-gap / 2 - .015, -.44), (gap / 2 + .015, -.44), (gap / 2 + .015, .44), (-gap / 2 - .015, .44)]), .03, "web", .004)
            made += moved([b], t, fine[i] + z * .025)
            units.append((made, fine[i], z))

    def f_out(p, e=.02):
        return unit(np.stack([f.trunk(p + e * d) - f.trunk(p - e * d) for d in np.eye(3)], -1))
    waist = 1.45
    a = np.linspace(0, 2 * np.pi, 200)
    along(on_trunk(f, a + .05, waist + .10 * np.cos(a), .06))
    for side in (1, -1):                                                   # up from the belt, over the shoulder by the neck, and down behind
        x0, x1 = (.98, 1.02) if sex == "m" else (.86, .92)
        s = np.linspace(-1, 1, 160)
        o = V(0, 3.3, -.50)
        b = s * 2.55                                                       # round the shoulder from front to back
        d = np.stack([0 * b, np.cos(b), -np.sin(b)], -1)
        c = np.stack([side * np.interp(abs(s), [0, 1], [x1, x0]), 0 * s + o[1], 0 * s + o[2]], -1)
        p = c + d * cast(f.trunk, c, d, .06)[:, None]
        along(p[(p[:, 1] > waist + .85)])
    return units


# ---- Clothes that nobody wears -------------------------------------------------------------------------------------------

def hanger(wide, y=0., wood="wood"):
    """A wooden hanger, its hook over a rail."""
    t = np.linspace(-1, 1, 41)
    bar = np.stack([wide * t, y + .10 - .42 * abs(t) ** 1.5, .10 * t ** 2], 1)
    hook = smooth([(0, y + .06, 0), (0, y + .42, 0), (.03, y + .55, 0), (.20, y + .70, 0), (.16, y + .93, 0), (-.04, y + .98, 0), (-.17, y + .86, 0)], 40)
    return [cord(bar, .10 * (1 - .35 * abs(t)), wood, "head", 12, 1.5, np.broadcast_to(V(0, 1, 0), bar.shape)), cord(even(hook, .03), .026, "steel", "head", 8), lathe([(.05, .02), (.06, 0), (.04, -.02)], V(0, y + .17, 0), V(0, 1, 0), "steel", "head", 14)]


def tube_down(path, wide, deep, n=44, m=61, crease=.04, seed=1):
    """An empty sleeve that hangs."""
    path = smooth(path, n)
    t = np.linspace(0, 1, n)
    w, d = np.interp(t, np.linspace(0, 1, len(wide)), wide), np.interp(t, np.linspace(0, 1, len(deep)), deep)
    a = np.linspace(0, 2 * np.pi, m)
    g = path[:, None] + np.stack([w[:, None] * np.sign(np.sin(a)) * abs(np.sin(a)) ** .8, 0 * np.sin(a) * t[:, None], d[:, None] * np.sign(np.cos(a)) * abs(np.cos(a)) ** .8], -1)
    return g + crease * np.stack([lump(g, 1.6, seed), 0 * g[..., 0], 1.3 * lump(g, .9, seed + 1)], -1) * ss(0, .25, t)[:, None, None]


def dress():
    """A long blue dress on a hanger, with short sleeves, a collar and a seam at the waist."""
    a = np.linspace(np.pi, 3 * np.pi, 193)
    rows = [(.62, -.02, .20, 0), (1.05, -.16, .21, 0), (1.72, -.36, .20, 0), (1.92, -.62, .24, .02), (1.80, -1.10, .36, .05), (1.62, -1.9, .46, .08), (1.42, -2.9, .42, .05), (1.24, -3.75, .33, .02), (1.24, -3.95, .33, .02), (1.42, -5.0, .42, 0), (1.62, -7.0, .50, 0), (1.80, -9.5, .56, 0), (1.95, -12.4, .62, 0)]
    g, a = around_rows(rows, 90, 193, a)
    y = g[..., 1]
    down = ss(-3.8, -6.0, y)
    pleat = np.sin(15 * a + .8 * np.sin(2 * a) + .25 * y) * (.7 + .3 * np.sin(4 * a + 1))
    way = unit(g - np.stack([.55 * g[..., 0], y, 0 * y], -1))
    g = g + way * (.11 * down * pleat + .035 * lump(g, 1.2, 3) + .030 * ss(-3.0, -3.8, y) * ss(-5.2, -4.0, y) * np.sin(31 * a))[..., None]
    neck = np.exp(-(((a - 2 * np.pi)) / .55) ** 2) * ss(-1.2, -.1, y)
    g[..., 1] -= .72 * neck
    g[-8:, :, 1] += .05 * lump(g[-8:], 1.0, 9)
    made = plate(g, .02, "cloth", "cloth", (0, -6, 0))
    for side in (1, -1):
        s = tube_down([(1.62, -.50, 0), (1.98, -.95, .02), (2.16, -1.60, .03), (2.24, -2.15, .03)], [.36, .50, .55, .56], [.22, .26, .24, .22], 34, 49, .03, 4 + side)
        s = s * [side, 1, 1]
        made += plate(s, .02, "cloth", "cloth", (side * 2.05, -1.3, 0))
        cuff = s[-5:] + unit(s[-5:] - s[-5:].mean((0, 1))) * [1, 0, 1] * .025
        made += plate(cuff, .02, "trim", "trim", (side * 2.2, -2, 0))
        # The collar: a leaf on either side of the opening.
        t, k = np.linspace(0, 1, 30), np.linspace(0, 1, 9)[:, None]
        edge = g[2, 96:][(t * 80).astype(int)] if side > 0 else g[2, :97][::-1][(t * 80).astype(int)]
        n = unit(edge * [1, 0, 1] + [0, 0, .15])
        leaf = edge + V(0, .10, 0) + n * .05 + k[..., None] * (unit(edge * [1, 0, 1.6]) * (.30 + .16 * np.exp(-(t / .2) ** 2))[:, None] + V(0, -.30, 0)) + n * (.05 * np.sin(np.pi * k))[..., None]
        made += plate(leaf, .016, "trim", "trim", (0, -.5, 0))
    belt = g[np.argmin(abs(y[:, 48] + 3.70)):np.argmin(abs(y[:, 48] + 4.02))]
    made += plate(belt + unit(belt * [1, 0, 1]) * .045, .02, "trim", "trim", (0, -3.9, 0))
    for h in np.linspace(-1.05, -3.45, 5):                                 # buttons down to the waist
        i = np.argmin(abs(y[:, 96] - h))
        made.append(lathe([(1e-3, .03), (.06, .028), (.075, .012), (.075, -.02)], g[i, 96] + V(0, 0, .02), V(0, 0, 1), "button", "head", 16))
    return made + hanger(1.50, -.30)


def jacket():
    """A tan jacket with a brown collar on its hanger, buttoned once."""
    n, m = 90, 201
    v = np.linspace(-1, 1, m)
    rows = np.array([(.66, .02, .30, -.03), (1.10, -.10, .30, -.02), (1.85, -.34, .30, 0), (2.22, -.62, .34, .02), (2.16, -1.30, .46, .03), (2.02, -2.4, .52, .03), (1.86, -3.8, .46, .02), (1.92, -5.2, .46, 0), (2.02, -7.3, .46, 0)])
    y = np.interp(np.linspace(0, 1, n), np.linspace(0, 1, 9), rows[:, 1])
    open_ = np.where(y > -3.7, .06 + .62 * ((y + 3.7) / 3.7) ** 1.0, -.07 + .30 * np.maximum(0, (-4.6 - y) / 2.7) ** 1.6)
    a = np.pi + v[None] * (np.pi - open_[:, None])                         # from one front edge round the back to the other
    k = [np.interp(y, rows[::-1, 1], rows[::-1, c])[:, None] for c in (0, 2, 3)]
    g = np.stack(np.broadcast_arrays(k[0] * np.sign(np.sin(a)) * abs(np.sin(a)) ** .85, y[:, None], k[2] + k[1] * np.cos(a)), -1)
    lap = ss(.80, 1., v)[None] * ss(-3.2, -3.9, y)[:, None]
    g = g + unit(g * [.4, 0, 1] + [0, 0, 1e-6]) * (.045 * lump(g, 1.7, 3) + .030 * lump(g, .7, 5) * ss(-.6, -1.6, g[..., 1]))[..., None] + np.stack([0 * lap, 0 * lap, .05 * lap], -1)
    vent = np.exp(-((v - 0) / .012) ** 2)[None] * ss(-5.0, -5.4, y)[:, None]
    g[..., 2] += .10 * vent
    made = plate(g, .035, "cloth", "lining", (0, -3.5, 0))
    for side in (1, -1):
        s = tube_down([(1.86, -.56, .02), (2.16, -.86, .03), (2.36, -1.6, .05), (2.50, -2.9, .09), (2.56, -4.5, .16), (2.54, -5.9, .20)], [.20, .36, .46, .46, .42, .38], [.24, .36, .40, .38, .33, .28], 60, 57, .05, 12 + side) * [side, 1, 1]
        made += plate(s, .03, "cloth", "lining", (side * 2.4, -3, .1))
        for i in range(3):
            q = s[-6 - 3 * i, 29 + 9 * side]
            made.append(lathe([(1e-3, .03), (.05, .026), (.06, .01), (.06, -.02)], q, unit(q - s[-6 - 3 * i].mean(0)), "button", "head", 14))
        # Lapel and collar.
        rows_ = np.flatnonzero((y > -3.75) & (y < -.10))
        edge = g[rows_, -1 if side < 0 else 0]
        inner = g[rows_, -34 if side < 0 else 33]
        t = np.linspace(0, 1, len(rows_))                                  # from the neck to the button
        w = .80 * np.interp(t, [0, .14, .30, .34, 1], [.45, .62, .95, .72, .03])
        x = np.linspace(0, 1, 12)[:, None]
        out_ = unit(inner - edge)
        leaf = edge + out_ * (x * w)[..., None] + V(0, 0, 1) * (.055 + .06 * np.sin(np.pi * np.clip(x * 1.2, 0, 1)) - .02 * x)[..., None]
        made += plate(leaf, .03, "cloth", "cloth", (0, -2, -3))
        # The collar stands up from the neck, folds over and lies on the shoulders and the lapel's upper end.
        cols = np.arange(m // 2, m) if side < 0 else np.arange(m // 2, -1, -1)
        c, k = np.linspace(0, 1, len(cols)), np.linspace(0, 1, 16)
        n_ = grid_normals(g, (0, -3.5, 0))
        leaf = np.empty((16, len(cols), 3))
        for q, col in enumerate(cols):
            far = np.r_[0, np.cumsum(np.linalg.norm(np.diff(g[:, col], axis=0), axis=1))]
            long = .46 + .62 * ss(.55, 1, c[q])
            down = np.maximum(0, (k - .12) / .88) * long
            leaf[:, q] = np.stack([np.interp(down, far, g[:, col, e]) for e in range(3)], 1) + np.stack([np.interp(down, far, n_[:, col, e]) for e in range(3)], 1) * (.05 + .05 * k)[:, None] + V(0, .17, 0) * (1 - ss(.10, .55, k))[:, None] * (1 - .7 * ss(.7, 1, c[q]))
            leaf[:, q] += V(0, 0, 1) * .13 * ss(.6, .85, c[q])
        made += plate(leaf, .03, "trim", "trim", (0, -1.6, 0))
        f_ = g[np.argmin(abs(y + 4.9)), 24 if side > 0 else -25]           # the flap of a pocket
        nrm = unit(f_ * [.35, 0, 1])
        made.append(slab(np.c_[ring_of(28, .52, .16, 7.)], .03, "cloth", .01, (f_ + nrm * .06, np.cross(V(0, 1, 0), nrm), V(0, 1, 0), nrm)))
    i = np.argmin(abs(y + 3.95))
    for h in (0, 9):
        made.append(lathe([(1e-3, .035), (.085, .03), (.105, .012), (.105, -.02)], g[i + h, -5] + V(0, 0, .05), V(0, 0, 1), "button", "head", 18))
    return made + hanger(1.72, -.34)


def folded(wide, deep, thick, y, seed, slot, power=9., n=22, m=161, paint=None, sag=.03):
    """One fold of cloth lying flat: a cushion with a square plan, thicker on the fold."""
    a = np.linspace(0, 2 * np.pi, m)
    plan = ring_of(m - 1, wide, deep, power)
    plan = np.r_[plan, plan[:1]]
    s = np.linspace(-1, 1, n)[:, None]
    k = np.where(abs(s) > .35, 1 - (np.maximum(abs(s) - .35, 0) / .65) ** 3, 1)
    in_ = np.where(abs(s) < .35, np.sqrt(np.maximum(0, 1 - (s / .35) ** 2)) * thick * .5, -(abs(s) - .35) * 1.0)
    r = np.where(abs(s) < .35, 1, 1 - ((abs(s) - .35) / .65))
    r = np.maximum(r, 1e-3)
    size = np.hypot(plan[:, 0], plan[:, 1])
    g = np.stack(np.broadcast_arrays(plan[:, 0] * r * (1 + in_ * (abs(s) < .35) / size), y + np.where(abs(s) < .35, thick * .5 * np.sin(np.pi / 2 * s / .35), thick * .5 * np.sign(s)), plan[:, 1] * r * (1 + in_ * (abs(s) < .35) / size)), -1)
    g[..., 1] += (sag * lump(g, 1.6, seed) + .4 * sag * lump(g, .6, seed + 1)) * ss(-.9, .4, s)
    return skin_of(g, slot, (0, y, 0), paint)


def shirt():
    """A cream shirt as it comes from the laundry."""
    made = [folded(2.02, 2.85, .13, .07 + .125 * i, 5 + i, "cloth", 18., sag=.020 + .006 * i) for i in range(3)]
    top = .07 + .125 * 2 + .07
    t = np.linspace(-1, 1, 60)
    front = np.stack([np.stack([x + 0 * t, top + .035 + .010 * np.sin(5 * t), 2.80 * t * 1.0 - .02], 1) for x in np.linspace(-.17, .17, 5)])[:, :45]
    made += plate(front, .02, "cloth", "cloth", (0, -9, 0))
    for z in np.linspace(-2.3, 1.1, 6):
        made.append(lathe([(1e-3, .02), (.05, .02), (.065, .008), (.065, -.01)], V(0, top + .05, z), V(0, 1, 0), "button", "head", 16))
    made.append(slab(ring_of(32, .52, .60, 9.) , .025, "cloth", .008, (V(1.10, top + .035, .55), V(1, 0, 0), V(0, 0, -1), V(0, 1, 0))))
    # The collar is pressed flat towards the front: high behind the neck, its points down on the shirt beside the buttons.
    a = np.linspace(-2.95, 2.95, 161)
    c = V(0, top + .02, 2.02)
    wide, deep = .92, .56
    k = np.linspace(0, 1, 7)[:, None]
    front = ss(1.1, 2.9, abs(a))
    hi = .40 * (1 - front) + .10 * front
    stand = c + np.stack(np.broadcast_arrays((wide - .06 * k) * np.sin(a), hi * k, (deep - .05 * k) * np.cos(a) + .10 * k), -1)
    made += plate(stand, .02, "cloth", "cloth", c + V(0, .2, 0))
    k = np.linspace(0, 1, 14)[:, None]
    long = .30 + .62 * ss(1.6, 2.9, abs(a))
    out_ = np.stack([np.sin(a) * (1 - .35 * front), 0 * a, np.cos(a) - .9 * front], 1)
    drop = np.minimum(1, k * 1.5)
    leaf = c + np.stack(np.broadcast_arrays((wide - .06) * np.sin(a), hi + .05 * np.sin(np.pi * np.minimum(1, 2.2 * k)) - (hi - .09) * drop ** 1.4, (deep - .05) * np.cos(a) + .10), -1) + (k * long)[..., None] * out_
    made.append(cord(even(leaf[-2] + V(0, .012, 0), .05), .010, "button", "head", 5))
    return made + plate(leaf, .040, "cloth", "cloth", c + V(0, -.8, 0))


def trousers():
    """Dark trousers, folded in three."""
    made = []
    for i, (z, d) in enumerate(((.10, 2.10), (-.06, 1.98), (.02, 1.92), (-.10, 1.80))):
        s = folded(1.18 - .02 * i, d, .155, .08 + .15 * i, 21 + i, "cloth", 14., sag=.028)
        s.p[:, 2] += z
        made.append(s)
    top = .08 + .15 * 3 + .08
    for x in np.linspace(-.95, .95, 5):                                    # the loops of the waistband
        made.append(slab(ring_of(16, .055, .20, 8.), .03, "cloth", .006, (V(x, top + .03, 1.42), V(1, 0, 0), V(0, 0, -1), V(0, 1, 0))))
    t = np.linspace(-1.12, 1.12, 50)
    for z in (1.18, 1.66):
        made.append(cord(np.stack([t, top + .012 + .006 * np.sin(7 * t), 0 * t + z], 1), .010, "cloth", "head", 5))
    return made + [cord(np.stack([0 * t + .02, top + .006 + .006 * np.sin(5 * t), t * 1.35 - .35], 1), .014, "cloth", "head", 6)]


def shoes():
    """A pair for dancing: white, with a dark brown cap, facing and heel."""
    from director.garments import foot_frame, shoe
    f = Form("m")
    at, d, long = foot_frame(f)
    up, *rest = shoe(f, "upper", heel=.30, laces=4, cap=False)
    made = [cord(up.at(u, np.full(len(u), v), .008), .010, "thread", "head", 5) for u in (np.linspace(0, 1, 30), ) for v in (.722, .735)]
    made += [cord(up.at(u, .265 + .06 * np.sin(np.pi * u), .008), .010, "thread", "head", 5) for u in (np.linspace(0, .36, 14), np.linspace(.64, 1, 14))]
    n, m = up.shape
    up = up.finer(4)
    v, u = np.meshgrid(np.linspace(0, 1, up.shape[0]), np.linspace(0, 1, up.shape[1]), indexing="ij")
    long_ = ((up.p - at) @ d) / long
    e = np.hypot((long_ - .185) / .155, (u - .5) / .26)                    # the foot goes in there
    inside = ss(1.0, .84, e)
    rim = up.p.copy()
    up.p[..., 1] -= inside * (up.p[..., 1] - .30 - up.p[..., 1].min())
    dark = np.maximum.reduce([ss(.724, .732, v), ss(.03, .02, abs(u - .5) - .16) * ss(.60, .59, v), ss(.01, 0, v - .265 - .06 * np.sin(np.pi * u)), inside])
    s = skin_of(up.p, "upper", flip=False)
    if (up.normals().reshape(-1, 3) * normals(s.p, s.f)).sum() < 0:
        s.f = s.f[:, ::-1]
    made.append(coloured(s, 1 - dark.ravel()))
    b = np.linspace(0, 2 * np.pi, 90, endpoint=False)                      # its rim is bound
    where = lambda b: np.array([np.unravel_index(np.argmin((long_ - .185 - .155 * np.sin(t)) ** 2 + (.6 * (u - .5 - .26 * np.cos(t))) ** 2), u.shape) for t in b])
    ring = rim[tuple(where(b).T)]
    for _ in range(4):
        ring = .5 * ring + .25 * (np.roll(ring, 1, 0) + np.roll(ring, -1, 0))
    made.append(cord(even(ring, .05, True), .030, "sole", "head", 7, closed=True))
    for piece in rest:
        if isinstance(piece, Solid):
            made.append(Solid(piece.p, piece.f, piece.slot, None, piece.uv, "head"))
            continue
        s = skin_of(np.concatenate([piece.p, piece.p[:, :1]], 1), piece.slot, flip=False)
        if piece.flip:
            s.f = s.f[:, ::-1]
        made.append(s)
    mid = s.p.mean(0) * [1, 0, 1]
    one = moved(made, turning((0, 1, 0), .10), -mid + V(.62, 0, 0))
    two = []
    for s in one:
        two.append(Solid(s.p * [-1, 1, 1], s.f[:, ::-1], s.slot, None, s.uv, "head"))
        if hasattr(s, "paint"):
            two[-1].paint = s.paint
    return one + moved(two, turning((0, 1, 0), -.35), V(-.35, 0, .55))


# ---- Iron, wood and paper --------------------------------------------------------------------------------------------------

def cuff(slot="steel"):
    """One half of a pair of handcuffs, in its own plane: the bow above, the lock below, its swivel at (0, -.62)."""
    a = np.linspace(-.72, np.pi + .72, 60)
    r = .335
    bow = np.stack([r * np.cos(a), .10 + r * 1.04 * np.sin(a), 0 * a], 1)
    made = [cord(even(bow, .03), .052, slot, "head", 10, .62, np.broadcast_to(V(0, 0, 1), even(bow, .03).shape))]
    t = np.linspace(.2, 1.35, 15)                                          # the ratchet on the one side of it
    for k in t:
        c = V((r + .045) * np.cos(k), .10 + (r + .045) * 1.04 * np.sin(k), 0)
        made.append(slab([(-.018, -.012), (.018, -.012), (0, .022)], .05, slot, .003, (c + V(0, 0, .025), V(-np.sin(k), np.cos(k), 0), V(np.cos(k), np.sin(k), 0), V(0, 0, 1))))
    body = smooth([(-.33, -.13), (-.20, -.17), (0, -.20), (.20, -.17), (.33, -.13), (.345, -.30), (.24, -.44), (.10, -.55), (-.10, -.55), (-.24, -.44), (-.345, -.30)], 80, True)[:-1]
    made += [creased(slab(body, .15, slot, .022, (V(0, 0, .075), V(1, 0, 0), V(0, 1, 0), V(0, 0, 1))), 50)]
    for z in (1, -1):
        for x, y in ((-.23, -.24), (.23, -.24), (0, -.47)):
            made.append(lathe([(1e-3, .012), (.022, .010), (.030, 0)], V(x, y, z * .075), V(0, 0, z), slot, "head", 12))
        made += [lathe([(.050, .006), (.042, .008), (.036, -.02), (1e-3, -.02)], V(.02, -.32, z * .076), V(0, 0, z), "dark", "head", 18)]
    made += [lathe([(1e-3, .10), (.045, .095), (.055, .07), (.055, -.02), (.035, -.05), (1e-3, -.05)], V(0, -.60, 0), V(0, -1, 0), slot, "head", 16)]
    return made


def link(at, way, up, long=.135, wide=.075, r=.026):
    a = np.arange(28) / 28 * 2 * np.pi
    way, up = unit(np.asarray(way, float)), unit(np.asarray(up, float))
    side = unit(np.cross(way, up))
    p = np.asarray(at) + (np.sign(np.cos(a)) * abs(np.cos(a)) ** .8 * long)[:, None] * way + (np.sign(np.sin(a)) * abs(np.sin(a)) ** .8 * wide)[:, None] * side
    return cord(p, r, "steel", "head", 8, closed=True)


def chain(path, first=0):
    """Links along a line, every other one on its side."""
    p = even(path, .185)
    d = unit(np.gradient(p, axis=0))
    ref = V(0, 0, 1)
    return [link(q, w, ref if (i + first) % 2 else np.cross(w, ref)) for i, (q, w) in enumerate(zip(p, d))]


def handcuffs():
    """Dropped on the floor."""
    flat = turning((1, 0, 0), -np.pi / 2)
    one = moved(moved(cuff(), turning((0, 0, 1), 1.95), (-1.35, .10, 0)), flat, (0, .08, 0))
    two = moved(moved(cuff(), turning((0, 0, 1), -1.10), (1.25, -.05, 0)), flat, (0, .08, 0))
    ends = [flat @ (turning((0, 0, 1), t) @ V(0, -.72, 0) + V(*o)) + V(0, .06, 0) for t, o in ((1.95, (-1.35, .10, 0)), (-1.10, (1.25, -.05, 0)))]
    return one + two + chain(smooth([ends[0], ends[0] * .45 + V(0, 0, .42), ends[1] * .4 + V(0, 0, -.18), ends[1]], 40))


def handcuffs_open():
    """As they hang from two hooks, the chain between them."""
    one = moved(cuff(), turning((0, 0, 1), -.42), (-.78, 1.40, 0))
    two = moved(cuff(), turning((0, 0, 1), .42), (.78, 1.40, 0))
    a, b = (turning((0, 0, 1), t) @ V(0, -.72, 0) + V(x, 1.40, 0) for t, x in ((-.42, -.78), (.42, .78)))
    return one + two + chain(smooth([a, a + V(.05, -.18, 0), V(0, .24, 0), b + V(-.05, -.18, 0), b], 40))


def tray(w, d, high, slot, lining, round_=.55, top=False, bulge=0.):
    """Half a suitcase: an open box with round corners, its floor at 0. `top`: it is the lid, and opens downwards."""
    m = 145
    t = np.linspace(0, 2 * np.pi, m - 1, endpoint=False)
    c = np.stack([np.sign(np.cos(t)) * (w - round_) * (abs(np.cos(t)) > 1e-9), np.sign(np.sin(t)) * (d - round_) * (abs(np.sin(t)) > 1e-9)], 1) + round_ * np.stack([np.cos(t), np.sin(t)], 1)
    c = even(np.r_[c, c[:1]], (4 * (w + d) - 1.7 * round_) / (m - 1) * .97)
    c = np.r_[c[:-1], c[:1]]
    m = len(c)
    rows = [(1e-3, 0), (.15, 0), (.30, 0), (.45, 0), (.60, 0), (.75, 0), (.88, 0), (.965, .006), (.985, .030), (1., .075), (1., high * .35), (1., high * .65), (1., high)]
    g = np.stack([np.stack([c[:, 0] * k, 0 * c[:, 0] + h - bulge * (1 - (c[:, 0] * k / w) ** 2) * (1 - (c[:, 1] * k / d) ** 2) * (k < .99), c[:, 1] * k], 1) for k, h in rows])
    shut = plate(g, .06, slot, lining, (0, high, 0))
    way = unit(c - np.clip(c, [-w + round_, -d + round_], [w - round_, d - round_]))
    flat = np.stack([c * min(k, 1) + way * h for k, h in rows]).reshape(-1, 2)
    for q in shut[:2]:
        q.uv = flat.copy()
    edge = lambda k, h, r, s: cord(even(np.stack([c[:-1, 0] * k, 0 * c[:-1, 0] + h, c[:-1, 1] * k], 1), .05, True), r, s, "head", 9, closed=True)
    made = shut + [edge(.995, .055, .062, "trim"), edge(1.004, high - .045, .058, "trim"), edge(1.012, .115, .010, "thread"), edge(1.016, high - .105, .010, "thread")]
    return (moved(made, np.diag([1., -1, 1])) if top else made), c


def suitcase(open_=False):
    """A case of canvas and leather, 56 by 42 centimetres."""
    w, d, low, lid = 2.8, 2.1, 1.02, .70
    made, c = tray(w, d, low, "shell", "lining")
    cover, _ = tray(w, d, lid, "shell", "lining", top=True, bulge=.05)
    hinge = V(0, low + .02, -d + .05)
    cover = moved(cover, to=(0, low + lid + .01, 0))
    front = d + .03
    for x in (-1.45, 1.45):                                                # latches
        made += [creased(slab(ring_of(24, .17, .15, 6.), .05, "metal", .012, (V(x, low - .22, front + .035), V(1, 0, 0), V(0, 1, 0), V(0, 0, 1))), 50), lathe([(1e-3, .05), (.05, .045), (.06, .02), (.06, -.02)], V(x, low - .27, front + .04), V(0, 0, 1), "metal", "head", 16)]
        cover += [creased(slab(ring_of(24, .11, .17, 5.), .045, "metal", .012, (V(x, low + .07, front + .075), V(1, 0, 0), V(0, 1, 0), V(0, 0, 1))), 50)]
        made += [cord([(x - .16, low, -d - .04), (x + .16, low, -d - .04)], .045, "metal", "head", 10)]
    t = np.linspace(-1, 1, 40)
    grip = np.stack([.72 * np.sign(t) * abs(t) ** .7, low - .44 + 0 * t, front + .05 + .34 * np.maximum(0, 1 - t ** 6) ** .8], 1)
    made += [cord(even(grip, .04), .075, "trim", "head", 10, 1.25, np.broadcast_to(V(0, 1, 0), even(grip, .04).shape))]
    for x in (-.72, .72):
        made += [creased(slab(ring_of(20, .12, .15, 5.), .05, "metal", .010, (V(x, low - .44, front + .04), V(1, 0, 0), V(0, 1, 0), V(0, 0, 1))), 50), cord([(x, low - .56, front + .09), (x, low - .32, front + .09)], .03, "metal", "head", 8)]
    made.append(slab(ring_of(24, .22, .11, 6.), .02, "metal", .006, (V(0, low - .17, front + .012), V(1, 0, 0), V(0, 1, 0), V(0, 0, 1))))
    if open_:
        turn = turning((1, 0, 0), -1.78)
        cover = moved(moved(cover, to=-hinge), turn, hinge)
        for x in (-w + .16, w - .16):                                      # the stays
            a = V(x, low - .10, .10)
            b = turn @ (V(x, low + .12, .20) - hinge) + hinge
            q = np.stack([a + (b - a) * k for k in np.linspace(0, 1, 6)])
            made.append(cord(q, .05, "metal", "head", 8, .25, np.broadcast_to(V(1, 0, 0), q.shape)))
        for z in (-.9, .75):                                               # straps that hold what is in it
            s = np.linspace(-1, 1, 50)
            q = np.stack([s * (w - .10), .10 + .10 * np.sin(np.pi * (s + 1) / 2) + .02 * np.sin(6 * s) + (low - .3) * ss(.94, 1, abs(s)), 0 * s + z + .06 * np.sin(2 * s)], 1)
            made.append(cord(even(q, .06), .13, "trim", "head", 8, .14, np.broadcast_to(V(0, 1, 0), even(q, .06).shape)))
    return made + cover


def party(flat=False):
    """A cone of white paper with a green spiral, crepe round its rim and a tuft of foil on top."""
    rng, high = np.random.default_rng(4), 2.35
    t, a = np.linspace(0, 1, 111)[:, None], turns(97)
    r = .64 * (1 - t) + .006
    g = np.stack(np.broadcast_arrays(r * np.sin(a), high * t, r * np.cos(a)), -1)
    turn_ = (5.6 * t ** .92 + (a - np.pi) / (2 * np.pi)) % 1
    paint = ss(.17, .135, abs(turn_ - .5))

    def shape(q):
        if not flat:
            return q + .012 * lump(q, .9, 3)[..., None] * [1, 0, 1]
        y = q[..., 1] / high                                               # somebody has stood on it
        side = q[..., 0] * 1.42
        up = np.sqrt(np.maximum(0, 1 - (q[..., 0] / (.66 * (1 - y) + .02)) ** 2)) * np.sign(q[..., 2])
        thick = (.10 + .12 * np.exp(-((y - .05) / .10) ** 2)) * (1 - .55 * y)
        x = np.stack([high * y - 1.1, .13 + thick * up + .045 * lump(q, .7, 7) * (1 - .5 * y) + .05 * np.sin(9 * y + 3 * side) * (1 - y), side + .22 * np.sin(2.6 * y) * y], -1)
        return x
    made = plate(shape(g), .012, "paper", "paper", V(0, .3, 0) if not flat else V(-.6, .13, 0), paint)
    b = np.linspace(0, 2 * np.pi, 241)
    k = np.linspace(0, 1, 9)[:, None]
    rim = np.stack(np.broadcast_arrays((.655 + .085 * np.sin(np.pi * k) + .018 * np.sin(44 * b + 3 * k)) * np.sin(b), -.10 + .24 * k + .012 * np.sin(31 * b), (.655 + .085 * np.sin(np.pi * k) + .018 * np.sin(44 * b + 3 * k)) * np.cos(b)), -1)
    if flat:
        rim = np.stack([rim[..., 1] - 1.1, .15 + .20 * rim[..., 2] / .74 + .02 * lump(rim, .5, 2), rim[..., 0] * 1.42], -1)
    made += plate(rim, .012, "crepe", "crepe", rim.reshape(-1, 3).mean(0))
    tip = shape(np.array([[[0, high, 1e-3]]]))[0, 0]
    for i in range(26):
        d = unit(rng.normal(size=3) * [1, .7, 1] + (V(0, .7, 0) if not flat else V(1.2, .25, 0)))
        s = np.linspace(0, 1, 9)[:, None]
        long = rng.uniform(.25, .48)
        p = tip + d * s * long + V(0, -.32 if not flat else -.10, 0) * s ** 2 * long + .03 * np.sin(8 * s + i)
        if flat:
            p[:, 1] = np.maximum(p[:, 1], .02)
        w = unit(np.cross(d, rng.normal(size=3)))
        made += plate(np.stack([p - w * .018, p + w * .018]), .003, "foil", "foil", tip - V(0, 1, 0))
    if flat:
        return made
    from director.hats import put, seat
    made += [cord(smooth([(.62, .0, .05), (.86, -.65, .30), (.80, -1.30, .55), (.42, -1.98, .72), (0, -2.12, .78)], 40), .012, "string", "head", 5), cord(smooth([(-.62, .0, .05), (-.86, -.65, .30), (-.80, -1.30, .55), (-.42, -1.98, .72), (0, -2.12, .78)], 40), .012, "string", "head", 5)]
    return put(made, seat((.06, 8.50, -.38), .06, .10))


def mannequin():
    """A dressmaker's form of grey jersey on a cage of wire, on a wooden foot with three legs."""
    f = Form("f")
    a = turns(145)
    low, n = -1.05, 90
    y = np.linspace(low, 4.05, 60)
    g = on_trunk(f, a[None] % (2 * np.pi), y[:, None], .03)
    o = V(0, 3.4, -.55)                                                    # over the shoulders up to the neck, from one place
    first = g[-1] - o
    neck = o + np.stack([.47 * np.sin(a), 0 * a + 2.55, .02 + .47 * np.cos(a)], -1) - o
    k = np.linspace(0, 1, n - 59)[1:, None, None]
    d = unit(unit(first) * (1 - k) + unit(neck) * k * 1.0)
    up = o + d * cast(f.trunk, np.broadcast_to(o, d.shape), d, .03)[..., None]
    up[..., 1] = np.minimum(up[..., 1], 5.75)
    g = np.concatenate([g, up])
    top = g[-1]
    made = [skin_of(g, "cloth", (0, 1.5, -.42))]
    ring = np.stack([.43 * np.sin(a), 0 * a, .43 * np.cos(a)], -1) + top.mean(0)
    made += [skin_of(np.stack([top, (top + ring) / 2 + V(0, .10, 0), ring + V(0, .16, 0), ring * [1, 0, 1] * .0 + ring.mean(0) + V(0, .165, 0)]), "wood", top.mean(0) - V(0, .5, 0)),
             lathe([(.30, .10), (.31, .20), (.10, .26), (.075, .42), (.13, .50), (.15, .60), (.10, .70), (.06, .74), (.09, .82), (.06, .92), (1e-3, .95)], top.mean(0) + V(0, .02, 0), V(0, 1, 0), "wood", "head", 36)]
    for t in (0, .50, -.50, np.pi, np.pi - .55, np.pi + .55, np.pi / 2, -np.pi / 2):          # its seams
        i = np.argmin(abs((a - t + np.pi) % (2 * np.pi) - np.pi))
        q = g[:-1, i]
        made.append(cord(even(q, .06), .014, "seam", "head", 5))
    made.append(cord(even(on_trunk(f, a[:-1], 1.6, .035), .05, True), .020, "seam", "head", 6, closed=True))
    hip = g[0]
    made += [cord(even(hip[:-1], .06, True), .055, "seam", "head", 8, closed=True), skin_of(np.stack([hip, hip * .0 + hip.mean(0)]), "wood", hip.mean(0) + V(0, 2, 0))]
    c = hip.mean(0) * [1, 0, 1]
    foot = -6.6
    ring_at = lambda h: c + V(0, h, 0) + (hip[:-1] - hip.mean(0)) * (1 + .62 * ((low - h) / (low - foot)) ** .9) * [1, 0, 1]
    for h in (-2.85, -4.15, -5.45, foot):
        made.append(cord(even(ring_at(h), .10, True), .030, "wire", "head", 7, closed=True))
    for i in range(0, 144, 12):
        made.append(cord(np.stack([ring_at(h)[i] for h in np.linspace(low, foot, 14)]), .024, "wire", "head", 6))
    base = -9.0
    made += [lathe([(.075, low - base), (.075, .95), (.10, .90), (.18, .84), (.20, .62), (.16, .45), (.10, .38), (1e-3, .36)], c + V(0, base, 0), V(0, 1, 0), "wood", "head", 28)]
    for i in range(3):
        b = 2 * np.pi * i / 3 + .5
        d = V(np.sin(b), 0, np.cos(b))
        leg = smooth([c + V(0, base + .62, 0) + d * .10, c + V(0, base + .74, 0) + d * .55, c + V(0, base + .48, 0) + d * 1.15, c + V(0, base + .14, 0) + d * 1.62, c + V(0, base + .09, 0) + d * 1.95], 40)
        s = np.linspace(0, 1, 40)
        made += [cord(leg, .13 - .05 * np.sin(np.pi * s) + .02 * s, "wood", "head", 12, 1.3, np.broadcast_to(V(0, 1, 0), leg.shape)), lathe([(1e-3, .11), (.09, .09), (.115, 0), (.09, -.09), (1e-3, -.10)], leg[-1] + V(0, .01, 0), V(0, 1, 0), "wood", "head", 18)]
    return made


def dummy():
    """A head for hats: canvas over a block, sewn down the middle, on a turned foot."""
    y = np.linspace(5.50, 8.0, 84)
    a = turns(161)
    from director.sculpt import ROUND
    r = face(a[None] % (2 * np.pi) * ROUND - 2 * np.pi * ROUND * ((a[None] % (2 * np.pi)) > np.pi), y[:, None])
    over = np.linspace(8.0, 8.668, 26)[1:]
    k = r[-1] / head_round(a, 8.0)
    top = head_round(a[None], over[:, None]) * (1 + (k - 1) * ss(8.6, 8.0, over)[:, None])
    top[-1] = 1e-3
    r = np.concatenate([r, top])
    y = np.r_[y, over]
    g = np.stack(np.broadcast_arrays(r * np.sin(a), y[:, None], BACK + r * np.cos(a)), -1)
    for _ in range(5):                                                     # a face as cloth over a block has it
        g[1:-1] = .5 * g[1:-1] + .25 * (g[:-2] + g[2:])
        h = g[:, :-1]
        h = .5 * h + .25 * (np.roll(h, 1, 1) + np.roll(h, -1, 1))
        g = np.concatenate([h, h[:, :1]], 1)
    made = [skin_of(g, "cloth", (0, 7.2, BACK))]
    for q in (g[:, 80], g[:, 0], ):
        made.append(cord(even(q[2:-1], .05), .016, "seam", "head", 6))
    made.append(cord(even(g[np.argmin(abs(y - 7.95)), :-1], .05, True), .014, "seam", "head", 6, closed=True))
    c = g[0].mean(0)
    made += [cord(even(g[1, :-1], .05, True), .05, "seam", "head", 8, closed=True), lathe([(.75, .06), (.86, .0), (.88, -.10), (.80, -.17), (.95, -.24), (1.10, -.30), (1.12, -.42), (1.06, -.46), (1e-3, -.46)], c, V(0, 1, 0), "wood", "head", 64)]
    return made
