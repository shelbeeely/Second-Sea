"""The nine masks of the splicers, made anew after the owner's archive (REF-28): papier-mache, lacquer and gilt, feathers,
a steel shield and a sack. All of them lie on the farther of his face and hers; see sculpt.py."""

import numpy as np
from scipy.interpolate import PchipInterpolator
from scipy.spatial import cKDTree

from director.act_jack import ss, unit
from director.sculpt import (BACK, EYE, ROUND, around, band, both, coloured, creased, dome, even, eye_hole, face, feather, folds, halves, hill, inside, line,
                             loft, lump, on_face, out, pair, plate, ring_of, scroll, shell, smooth, volute)
from director.tailor import Sheet, Solid, V, cord, lathe, normals


def rabbit():
    """A hare of papier-mache, lacquered, with gilded scrolls; its ears stand a foot over the brow."""
    muzzle = both(lambda u, y: .40 * hill(u, y, 0, 6.72, .34, .30) + .10 * hill(u, y, .20, 6.66, .15, .16) + .06 * hill(u, y, 0, 6.93, .085, .06) - .05 * hill(u, y, 0, 6.60, .03, .16)
                  + .07 * hill(u, y, .36, 7.52, .26, .07, .12) - .05 * hill(u, y, .37, 7.31, .20, .13) + .05 * hill(u, y, .62, 7.02, .24, .16, -.5) + .05 * hill(u, y, 0, 7.55, .06, .5))
    plain = on_face(.09, muzzle)
    mid, half = (PchipInterpolator([8.2, 8.7, 9.3, 9.8, 10.35, 10.75], k) for k in ([.72, .72, .74, .74, .67, .48], [.24, .25, .36, .40, .28, .06]))
    lean = PchipInterpolator([8.2, 8.7, 9.4, 10.1, 10.8], [.44, .26, .06, -.03, .05])

    def at(u, y):
        """Over the brow it is two ears: hollow leaves, that lean back and then stand up."""
        u, y = np.broadcast_arrays(np.asarray(u, float), np.asarray(y, float))
        t, a = ss(8.12, 8.72, y), abs(u)
        k = np.clip((a - mid(np.clip(y, 8.2, 10.75))) / half(np.clip(y, 8.2, 10.75)), -1.3, 1.3)
        ear = np.stack([u * .93, y, lean(np.clip(y, 8.2, 10.8)) + .30 * half(np.clip(y, 8.2, 10.75)) * k ** 2], -1)
        return plain(u, y) * (1 - t)[..., None] + ear * t[..., None]
    edge = halves([(0, 8.30), (.28, 8.30), (.49, 8.42), (.47, 8.85), (.38, 9.35), (.35, 9.80), (.42, 10.30), (.45, 10.55), (.40, 10.84), (.70, 10.66), (.96, 10.28), (1.13, 9.75), (1.09, 9.25), (.97, 8.80), (.95, 8.40), (1.02, 7.9), (1.07, 7.4), (1.10, 6.95), (1.05, 6.66), (.78, 6.57),
                   (.42, 6.53), (.17, 6.50), (.05, 6.57), (0, 6.64)], n=460, corners=(2, 8))
    hole, rim = eye_hole(EYE + np.array([(-.185, -.02), (-.11, .105), (.03, .145), (.17, .105), (.215, -.01), (.14, -.115), (.0, -.14), (-.12, -.10)]))
    f = inside(edge)
    made = shell(at, lambda u, y: np.maximum(f(u, y), -hole(u, y)), (-1.25, 1.25, 6.4, 10.95), "lacquer", rim="gilt", r=.030)
    # Scrolls on brow and cheek, lines round the eyes.
    grown = lambda k: EYE + (rim - EYE) * k
    for side_ in (1, -1):
        made.append(line(at, grown(1.24) * [side_, 1], .014, "gilt", closed=True))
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
    for row, (y, long, lift, wide, many) in enumerate(((8.00, 2.05, 1.02, .19, 7), (8.08, 1.55, .72, .17, 8), (8.15, .95, .42, .14, 9))):
        for i in range(many):
            u = (i - (many - 1) / 2) * 1.55 / many
            root = at(np.array([u]), np.array([y]))[0] - V(0, 0, .03 * (2 - row))
            way = V(u * .80, 1.05, -lift + .15 * abs(u)) + rng.normal(0, .06, 3)
            number += 1
            made.append(feather(root, way, V(u * .8, .35, 1), long * (1 - .38 * abs(u)) * rng.uniform(.84, 1.08), wide, .20 - .20 * (row == 0), rng=rng, number=number, twist=rng.normal(0, .18), sway=u * .12, sharp=True))
    for side_ in (1, -1):
        for row, (u0, long, many) in enumerate(((1.02, 1.45, 6), (.95, .90, 6))):
            for i in range(many):
                y = 7.92 - i * .20
                root = at(np.array([side_ * (u0 - .03 * i * row)]), np.array([y]))[0]
                way = V(side_ * .50, .62 - .27 * i, -1.0) + rng.normal(0, .04, 3)
                number += 1
                made.append(feather(root, way, V(side_ * 1, .1, .55), long * (1 - .05 * i) * rng.uniform(.88, 1.08), .165, .12, rng=rng, number=number, twist=side_ * .2, sharp=True))
    return made


def cat():
    """A Venetian cat: short ears, scrolls that run round the eyes, whiskers of wire that end in curls."""
    muzzle = both(lambda u, y: .26 * hill(u, y, 0, 6.90, .26, .20) + .10 * hill(u, y, .17, 6.84, .13, .12) + .07 * hill(u, y, 0, 7.03, .07, .05) - .06 * hill(u, y, 0, 6.76, .03, .13)
                  + .07 * hill(u, y, .36, 7.55, .25, .07, .25) - .05 * hill(u, y, .37, 7.31, .2, .14) - .10 * hill(u, y, .74, 8.22, .15, .22, -.3))
    at = on_face(.09, muzzle, lean=.30)
    edge = halves([(0, 8.02), (.26, 8.06), (.46, 8.16), (.72, 8.62), (.84, 8.72), (.98, 8.52), (1.06, 8.06), (1.09, 7.5), (1.06, 7.05), (.86, 6.78), (.52, 6.67), (.20, 6.64), (.06, 6.69), (0, 6.74)], n=340, corners=(4,))
    hole, rim = eye_hole(EYE + np.array([(-.20, -.08), (-.12, .075), (.03, .16), (.18, .165), (.27, .115), (.22, -.03), (.07, -.13), (-.08, -.145)]))
    f = inside(edge)
    made = shell(at, lambda u, y: np.maximum(f(u, y), -hole(u, y)), (-1.2, 1.2, 6.5, 8.9), "lacquer", rim="gilt", r=.027)
    grown = lambda k: EYE + (rim - EYE) * (k - .08) + [0, .008]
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
    nose = both(lambda u, y: .08 * hill(u, y, 0, 6.98, .13, .18) + .06 * hill(u, y, .35, 7.50, .26, .07) - .05 * hill(u, y, .37, 7.31, .2, .12))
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
            made.append(feather(root, V(side * (.52 + .10 * t), 1.05 - .30 * t, -.62 - .35 * t), V(side * .35, .25, 1), (1.45 - .55 * abs(t - .30)) * rng.uniform(.92, 1.05), .115, -.12, rng=rng, number=number, sway=-.08 * side, sharp=True))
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
        scale = .022 * (1 - np.clip(np.hypot(w * 1.35, v - .05), 0, 1)) * ss(.45, .95, abs(np.asarray(u)) + .9 * ss(7.6, 8.3, y)) * ss(9.25, 9.0, y)
        lip = .16 * np.exp(-((y - 6.56) / .10) ** 2) * ss(1.1, .5, abs(a)) + .10 * np.exp(-((y - 6.86) / .16) ** 2) * ss(1.0, .3, abs(a)) - .05 * np.exp(-((y - 6.72) / .035) ** 2) * ss(1.1, .6, abs(a))
        gill = .05 * np.exp(-((abs(a) - 1.42 - .22 * np.sin((y - 6.5) * 1.6)) / .06) ** 2) * ss(6.5, 6.8, y) * ss(8.3, 8.0, y)
        return np.stack([(r + scale + lip + gill) * s, np.broadcast_to(y, np.shape(r)), -.38 + (r + scale + lip + gill) * c], -1)
    E = V(.385, 7.36)
    hole, _ = eye_hole(None, .135, .17, E)
    brim = lambda u, y: 6.44 - .10 * np.cos(np.asarray(u) / ROUND * 1.0) + .30 * ss(.62, 0, abs(np.asarray(u))) - y
    gold = lambda u, y: np.clip(.18 + .62 * ss(7.6, 9.1, y) + .42 * ss(.6, 2.4, abs(u)) - .30 * ss(7.2, 6.8, y) - .55 * hill(abs(u), y, .385, 7.36, .34, .40) + .16 * lump(np.stack([u, y], -1), 1.1, 3) + .10 * lump(np.stack([u, y], -1), .35, 4), 0, 1)
    full = np.pi * ROUND
    made = shell(at, lambda u, y: np.maximum(np.maximum(brim(u, y), y - 9.345), -hole(u, y)), (-full, full, 6.2, 9.36), "scales", rim=None, thick=.04, h=.030, paint=gold)
    for side in (1, -1):                                                   # eyes like portholes
        c, n = at(np.array([side * E[0]]), np.array([E[1]]))[0], unit(V(side * .42, .02, 1))
        a = np.arange(48) / 48 * 2 * np.pi
        x, y = unit(np.cross(V(0, 1, 0), n)), V(0, 1, 0)
        for k, (big, h, slot, r) in enumerate(((.225, .05, "white", .062), (.180, .10, "white", .034), (.262, .00, "dark", .022))):
            made.append(cord(c + n * h + np.cos(a)[:, None] * x * big * .86 + np.sin(a)[:, None] * y * big * 1.05, r, slot, "head", 10, closed=True))
        made.append(line(at, smooth([(.05, 7.56), (.16, 7.66), (.42, 7.80), (.72, 7.78), (.86, 7.62)], 40) * [side, 1], [.05, .09, .07, .02], "brow", .02))
    a = np.linspace(-1.25, 1.25, 90)
    for y, r, slot in ((6.60, .070, "lip"), (6.47, .085, "lip")):
        p = at(a * ROUND, y + .28 * ss(.75, 0, abs(a)) - .02) + out(at, a * ROUND, np.full(90, y)) * .02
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


def sack():
    """A jute sack pulled over the head and tied at the neck. Whoever wears it bleeds from the mouth."""
    y_ = [5.42, 5.62, 5.84, 5.96, 6.10, 6.45, 6.95, 7.55, 8.15, 8.60, 8.86, 9.00]
    wide, ahead, behind = (PchipInterpolator(y_, k) for k in ([1.16, 1.04, .84, .76, .84, 1.05, 1.13, 1.13, 1.00, .70, .36, .015], [.86, .70, .46, .36, .56, .92, 1.10, 1.12, .98, .74, .52, .36], [1.72, 1.60, 1.42, 1.34, 1.42, 1.64, 1.78, 1.84, 1.86, 1.80, 1.68, 1.54]))
    y = np.r_[np.linspace(5.42, 8.5, 92), np.linspace(8.5, 9.0, 22)[1:]][:, None]
    a = np.linspace(np.pi, 3 * np.pi, 257)
    s, c = np.sin(a), np.cos(a)
    w, f, b = wide(y), ahead(y), behind(y)
    r = 1 / np.sqrt((s / w) ** 2 + (c / np.where(c > 0, f + .45, b - .45)) ** 2)
    tied = np.exp(-((y - 5.96) / np.where(y > 5.96, .62, .40)) ** 2)
    ridge = np.stack([folds(a + .16 * (h - 5.96) * np.sin(2.3 * a + 1), 24, 4) for h in y[:, 0]])
    place = np.stack(np.broadcast_arrays(r * s, y, -.45 + r * c), -1)
    r = r + .15 * tied * (ridge - .35) + .055 * lump(place, 1.5, 7) * ss(9.0, 8.4, y) + .020 * lump(place, .5, 8) * ss(9.0, 8.6, y)
    sag = .06 * np.sin(6.5 * y + 2.2 * np.cos(a - .7)) * np.exp(-((y - 7.0) / .7) ** 2) * ss(-.2, .8, abs(s))
    x, z = (r + sag) * s, -.45 + (r + sag) * c
    front = np.maximum(face(np.arctan2(x, z - BACK) * ROUND, np.clip(y, 6.2, 8.0)) + .07 - np.hypot(x, z - BACK), 0) * ss(5.9, 6.3, y) * ss(8.6, 8.1, y)
    k = unit(np.stack([x, 0 * x, z - BACK], -1))
    g = np.stack(np.broadcast_arrays(x, y + .20 * ss(8.2, 9.0, y) * np.clip(-(z + .3), -1, 1.2), z), -1) + k * front[..., None]
    q = np.stack(np.broadcast_arrays(a, y), -1)
    wet = 1.15 - np.hypot(((a - 2 * np.pi)) / .95, (y - 6.35) / np.where(y > 6.35, .95, 1.5)) + .30 * lump(q, 1.1, 2) + .22 * lump(q, .33, 5)
    made = plate(g, .03, "sack", "sack", (0, 7.3, -.45), ss(.0, .55, wet))
    # The seam along its top, and the string.
    top = g[-1, 128:][::-1] * [0, 1, 1] + [0, .02, 0]
    made.append(cord(even(top, .05), .035, "seam", "head", 6))
    ring = np.stack([g[np.searchsorted(y[:, 0], 5.96 + .03 * k_), :-1] for k_ in (0,)])[0]
    n = unit((ring - [0, 5.96, -.45]) * [1, 0, 1])
    t = np.arange(len(ring)) / len(ring) * 2 * np.pi
    for k_ in (-.045, .045):
        made.append(cord(even(ring + n * .035 + V(0, 1, 0) * (k_ + .02 * np.sin(t))[:, None], .05, True), .042, "string", "head", 8, closed=True))
    knot = ring[np.argmin(abs(ring[:, 0] - .30) + 9 * (ring[:, 2] < 0))] + V(.02, 0, .09)
    made += [lathe([(1e-3, -.09), (.07, -.07), (.09, 0), (.07, .07), (1e-3, .09)], knot, V(1, .4, .2), "string", "head", 12),
             cord(smooth([knot, knot + V(.10, -.14, .10), knot + V(.13, -.46, .08), knot + V(.09, -.80, .03)], 24), .036, "string", "head", 7), cord(smooth([knot, knot + V(-.08, -.12, .11), knot + V(-.05, -.36, .10), knot + V(-.10, -.58, .05)], 20), .036, "string", "head", 7)]
    return made
