"""Ten people of the nineteen-fifties, five men and five women, on the one rig the film has: what each wears and how their
hair is done.

    python3 -m director.wardrobe [NAME ...]       cuts them (two minutes) and writes local-assets/wardrobe.bin and assets/wardrobe.bin.xz

With names it cuts only those again and keeps the others as they were cut last."""

import lzma
import pickle
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np

from director import garments as G
from director.garments import TAU, mirrored, tuck, turned
from director.tailor import SOLE, Form, Sheet, Solid, V, cast, cord, lathe, ss, unit


def pair(*pieces):
    return [q for p in pieces for q in (p, mirrored(p))]


def edges(coat, *which):
    return [turned(coat, e) for e in which]


def front(coat, y, w, right=False, off=.03):
    """A place on the front of a coat at the height `y`, `w` from its edge, and which way is out."""
    u, v = G.along_row(coat, w, G.row_at(coat, y), right)
    at = coat.at(u, v, off)
    return at, unit(coat.at(u, v, off + .3) - at)


def flap(coat, y, w, wide, high, right=False, slope=0., point=0., off=.05, slot=None, n=(18, 12), puff=0.):
    """A pocket or a flap on the front of a coat: its upper edge at `y`, `w` from the front edge."""
    tall = coat.p[-1, 0, 1] - coat.p[0, 0, 1]

    def outline(a, b):
        v = G.row_at(coat, y) - (high * (1 - b) - slope * a + point * (1 - b) * (1 - abs(2 * a - 1))) / tall
        return G.along_row(coat, w + wide * a, v, right)
    return G.patch(coat, outline, slot, off, n, puff)


def suit(f):
    """The grey flannel suit: three buttons, natural shoulders, a white shirt and a narrow tie."""
    shoes = G.shoe(f, "shoes")
    legs = G.trousers(f, "suit", shoes=[shoes[0]], pleat=.05)
    coat = G.jacket(f, "suit", solid_=legs)
    legs = [tuck(q, coat, d=.05) for q in legs]
    arm = G.sleeve(f, "suit", wrist=.50, elbow=.60, wide=(.82, .88), start=(1.30, 4.42, -1.02), cap=.17, wear=.35)
    low = G.row_at(coat, 1.85)
    out = [*pair(*shoes), *legs, *G.turnups(legs), coat, *edges(coat, "hem", "start", "end"), *pair(arm, turned(arm, "top"), G.cuff(arm, "shirt", .30, .84))]
    out += G.lapels(coat, "suit", low) + G.coat_collar(coat, "suit")
    out += [tuck(G.shirt(f, "shirt"), coat)] + G.stand_collar(f, "shirt", lambda a: G.neck_ring(f, a), .40) + G.tie(f, "tie", lambda x, y: G.around(f, f.trunk, x, y, .06))
    for y in (1.72, .80):
        out += G.button(*front(coat, y, .10), .10, "button", coat)
    out += [flap(coat, -.05, .95, 1.35, .50, r, slope=-.05) for r in (False, True)] + [flap(coat, 3.55, .78, .95, .20, slope=.07, off=.035)]
    kerchief = flap(coat, 3.70, .84, .82, .16, slope=.07, off=.02, slot="shirt")
    for k in range(3):
        for s in arm_buttons(arm, k):
            out += pair(s)
    return out + [kerchief]


def arm_buttons(arm, k, slot="button", r=.06):
    v = 1 - (.030 + .028 * k)
    at = arm.at(.60, v, .02)
    return G.button(at, unit(arm.at(.60, v, .3) - at), r, slot, arm, holes=False)


def dinner(f):
    """Evening: an ivory dinner jacket with a shawl collar, black trousers with a silk stripe, a cummerbund, a bow tie."""
    shoes = G.shoe(f, "patent", cap=False)
    legs = G.trousers(f, "trousers", shoes=[shoes[0]], pleat=.05, foot=.72)
    coat = G.jacket(f, "coat", button_y=1.35, vee=.74, cutaway=.55, solid_=legs)
    legs = [tuck(q, coat, d=.09) for q in legs]
    arm = G.sleeve(f, "coat", wrist=.50, elbow=.60, wide=(.82, .88), start=(1.30, 4.42, -1.02), cap=.17, wear=.35)
    low = G.row_at(coat, 1.50)
    out = [*pair(*shoes), *legs, coat, *edges(coat, "hem", "start", "end"), *pair(arm, turned(arm, "top"), G.cuff(arm, "shirt", .30, .84))]
    out += [turned(q, "hem") for q in legs]
    for q in legs:                                                         # the stripe down the outside
        v = np.linspace(.015, .95, 60)
        out.append(G.strip(q, np.c_[np.full(60, .25), v], .20, "silk", .012, 3, .01))
    out += G.lapels(coat, "silk", low, 1., ((0, 0), (.10, .26), (.30, .60), (.55, .86), (.8, .88), (1., .62)), .62, shawl=True) + G.coat_collar(coat, "silk", (.50, .66), start=.004, slant=0., shawl=True)
    front_ = G.shirt(f, "shirt", low=.4)
    front_.finer(3)                                                        # its pleats
    n, x = front_.normals(), front_.p[..., 0]
    front_.p += n * (.022 * abs(np.sin(x * np.pi / .16)) * ss(.10, .16, abs(x)) * ss(1.0, .9, abs(x)))[..., None]
    out += [tuck(front_, coat)] + G.stand_collar(f, "shirt", lambda a: G.neck_ring(f, a), .30, points=.26)
    out.append(G.waistband(f, "silk", 1.55, .95, .10))
    for y in (4.85, 4.05, 3.25, 2.45):
        at = G.around(f, f.trunk, 0., y, .085)
        out.append(lathe([(1e-3, .05), (.03, .045), (.05, .02), (.05, 0)], at, V(0, .1, 1), "stud", "trunk", 12))
    out += bow_tie(f, "silk") + G.button(*front(coat, 1.40, .10), .10, "button", coat)
    out += [flap(coat, -.05, .95, 1.35, .10, r, slope=-.05, slot="silk", off=.03) for r in (False, True)] + [flap(coat, 3.55, .80, .95, .20, slope=.07, off=.035)]
    out.append(flap(coat, 3.74, .90, .72, .22, slope=.07, off=.03, slot="flower", puff=.05))
    for k in range(3):
        out += pair(*arm_buttons(arm, k))
    return out


def bow_tie(f, slot, y=5.50, wide=.62):
    top = G.around(f, f.trunk, 0., y, .06) + V(0, 0, .16)
    out = []
    t = np.linspace(0, 1, 18)
    for e in (1, -1):
        for back in (0, 1):
            h = .09 + .20 * ss(.05, .75, t) - .03 * ss(.8, 1, t)
            w = np.linspace(-1, 1, 11)
            x = e * (.05 + (wide - .06 * back) * t)
            z = -.05 * back + .06 * np.sin(np.pi * np.clip(t * 1.1, 0, 1)) - .20 * t ** 2
            fold = .035 * np.cos(w * 5)[None] * (1 - ss(.0, .55, t))[:, None]
            p = np.stack(np.broadcast_arrays(x[:, None], (h[:, None] * w[None]) * (1 + .1 * back) - .03 * t[:, None] * e, z[:, None] + fold + .05 * (1 - w[None] ** 2)), -1) + top
            g = Sheet(p, slot, skin="trunk")
            g.flip = g.normals()[..., 2].sum() < 0
            out += [g, turned(g, "top", .1, .03)]
    a = np.arange(16) / 16 * TAU
    k = [top + np.stack([.085 * np.sin(a) * r, np.full(16, h), .085 + .075 * np.cos(a) * r], -1) for h, r in ((-.13, .1), (-.12, .8), (-.05, 1), (.05, 1), (.12, .8), (.13, .1))]
    g = Sheet(np.stack(k), slot, True, skin="trunk")
    g.flip = (g.normals() * (g.p - top - V(0, 0, .085))).sum() < 0
    return out + [g]


def rocker(f):
    """A black leather jacket, open over a white singlet, turned-up jeans and engineer's boots."""
    boots = G.shoe(f, "boots", keys=[(0, .16, .9), (.02, .33, 1.35), (.08, .40, 1.5), (.2, .42, 1.42), (.33, .42, 1.12), (.45, .45, .90), (.58, .52, .70), (.7, .55, .60), (.82, .52, .54), (.92, .41, .47), (.98, .22, .36), (1.0, .05, .2)], heel=.36, thick=.11, laces=0, cap=False)
    legs = G.trousers(f, "denim", waist=1.0, knee=.74, foot=.64, ease=.06, seat=.05, crease=0., longer=1.02, stiff=.12, shoes=[boots[0]], hem=-8.75, rise=.35)
    tee = G.closed_top(f, "tee", 1.02, lambda a: G.neck_ring(f, a, (.70, .70), (5.22, 5.62)), .05, drape_=.10, longer=1.03, stiff=.05)
    rib = tee.p[-1]
    d = unit(tee.p[-1] - tee.p[-4])
    out = [*pair(*boots), *legs, *G.turnups(legs, .95, "denim_back"), tee, Sheet(np.stack([rib - d * .14, rib - d * .13 + tee.normals()[-1] * .03, rib + tee.normals()[-1] * .035, rib + d * .02, rib - d * .05]), "tee", True, skin=tee)]
    out[-1].flip = (out[-1].normals()[1] * tee.normals()[-1]).sum() < 0
    y, e = [.55, 1.6, 3.5, 4.4, 5.36], [.34, .36, .34, .56, .92]
    coat = G.jacket(f, "leather", hem=.45, ease=(.22, .22, .18), open_=(y, e), pad=(.10, .06), rows=(30, 26), round_=0., waist_y=1.3, longer=1.035, stiff=.10, solid_=[tee])
    tuck(tee, coat, d=.05)
    arm = G.sleeve(f, "leather", wrist=.50, elbow=.60, wide=(.84, .90), start=(1.28, 4.42, -1.02), cap=.12, wear=1., longer=1.05, stiff=.06)
    out += [coat, *edges(coat, "hem", "start", "end"), *pair(arm, turned(arm, "top"))]
    out += G.lapels(coat, "leather", .22, .955, ((0, .10), (.12, .55), (.35, .92), (.62, 1.05), (.82, 1.10)), .34, off=.07, roll=.09)
    out += G.coat_collar(coat, "leather", (.62, .92), .34, start=.05, slant=.35)
    out += G.belt(f, "belt", .98, .30, .12, loops="denim")
    for r in (False, True):                                                # the zip, its teeth, and pockets on a slant
        w = np.full(60, .06)
        v = np.linspace(.01, .90, 60)
        u, v = G.along_row(coat, w, v, r)
        out.append(cord(coat.at(u, v, .035), .022, "metal", coat, 5))
        q = np.linspace(0, 1, 20)
        u, v = G.along_row(coat, .75 + .55 * q, G.row_at(coat, 1.35) + .10 * (1 - q), r)
        out.append(G.strip(coat, np.c_[u, v], .13, "leather", .03, 5, .02))
        out.append(cord(coat.at(u, v, .055), .022, "metal", coat, 5))
        end = coat.at(u[-1], v[-1], .05)
        out.append(cord([end, end + V(0, -.12, .03), end + V(0, -.24, .02)], .028, "metal", coat, 6))
    out += straps(coat) + [throat(f)]
    ring = coat.at(np.linspace(.03, .97, 90), .06, .05)                   # the band at its hem
    out.append(G.band(ring, unit(coat.at(np.linspace(.03, .97, 90), .06, .3) - ring), .30, "leather", 5, .03, coat))
    b = boots[0]
    for t, w in ((.42, .14), (.16, .13)):                                  # two straps on each boot
        q = np.linspace(.03, .97, 24)
        s = G.strip(b, np.c_[q, np.full(24, t)], w, "boots", .03, 4, .02)
        out += pair(s)
        c = b.at(.14, t, .06)
        side = unit(b.at(.14, t + .03, .06) - c)
        upw = unit(b.at(.18, t, .06) - c)
        ring = [c + side * x * .09 + upw * y_ * .08 for x, y_ in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        out += pair(cord(ring, .018, "metal", "foot", 5, closed=True))
    return out


def straps(coat):
    """A strap on each shoulder, with its stud."""
    out = []
    for u in (.245, .755):
        v = np.linspace(.80, .965, 14)
        out.append(G.strip(coat, np.c_[np.full(14, u), v], .30, coat.slot, .045, 5, .03))
        at = coat.at(u, .93, .07)
        n = unit(coat.at(u, .93, .3) - at)
        out.append(lathe([(.055, 0), (.05, .03), (.03, .045), (1e-3, .05)], at, n, "metal", coat, 12))
    return out


def sport(f):
    """Off duty, in corduroy: slacks, and a gaucho shirt with short sleeves whose collar and fronts are of the same brown cord, worn out; loafers."""
    shoes = G.shoe(f, "loafers", laces=0, cap=False, heel=.22, keys=[(0, .10, .30), (.02, .30, .66), (.08, .38, .80), (.2, .40, .80), (.33, .41, .82), (.45, .43, .78), (.58, .50, .66), (.7, .53, .55), (.82, .49, .47), (.92, .37, .40), (.98, .19, .29), (1.0, .04, .16)])
    legs = G.trousers(f, "slacks", shoes=[shoes[0]], pleat=.07, foot=.78, knee=.96)
    coat = G.jacket(f, "shirt", hem=-1.15, button_y=4.3, vee=.52, ease=(.16, .24, .20), pad=(0., -.03), lap=.055, cutaway=-.055, round_=.05, longer=1.03, stiff=.06, waist_y=1.4, solid_=legs)
    legs = [tuck(q, coat, d=.05) for q in legs]
    arm = G.sleeve(f, "shirt", upto=.46, wrist=.66, elbow=.66, wide=(.80, .86), start=(1.26, 4.40, -1.0), cap=.08, wear=.8, hold=1.01, longer=1.02, n=30)
    out = [*pair(*shoes), *legs, *G.turnups(legs), coat, *edges(coat, "hem", "start", "end"), *pair(arm, G.cuff(arm, "shirt", .24, 1.02))]
    out += G.lapels(coat, "panel", G.row_at(coat, 4.05), .985, ((0, 0), (.2, .30), (.5, .60), (.8, .86)), .30, off=.045, roll=.06) + G.coat_collar(coat, "panel", (.62, .90), .22, start=.04, slant=.42)
    for r in (False, True):                                                # the panels down the front, piped
        tall = coat.p[-1, 0, 1] - coat.p[0, 0, 1]
        a, b = .34, 1.28
        out.append(G.patch(coat, lambda s, t, r=r: G.along_row(coat, a + (b - a) * s, .012 + .97 * t, r), "panel", .032, (22, 90)))
        for w in (a, b):
            v = np.linspace(.012, .97, 90)
            u, v = G.along_row(coat, np.full(90, w), v, r)
            out.append(cord(coat.at(u, v, .036), .016, "piping", coat, 5))
    for y in (3.75, 2.75, 1.75, .75, -.25):
        out += G.button(*front(coat, y, .11), .085, "button", coat)
    out += [tuck(tee_front(f), coat), throat(f)]
    out += bare_arms(f, "skin", -9, 3.2, arm) + watch(f)
    s = shoes[0]                                                           # the saddle and the apron of a loafer
    q = np.linspace(.20, .80, 24)
    out += pair(G.strip(s, np.c_[q, np.full(24, .50)], .22, "loafers", .03, 5, .025))
    t = np.linspace(0, 1, 40)
    out += pair(cord(s.at(.5 + .20 * np.cos(np.pi * t) * (1 - .35 * np.sin(np.pi * t)), .56 + .30 * np.sin(np.pi * t), .012), .022, "loafers", "foot", 6))
    return out


def tee_front(f, slot="tee"):
    """What shows of a singlet in an open collar."""
    return G.shirt(f, slot, .02, 2.0, span=1.0, ring=lambda a: G.neck_ring(f, a, (.72, .72), (5.16, 5.60)))


def bare_arms(f, slot, low, high, *sleeves):
    """His or her own arms as far up as the sleeve hides them."""
    x = 2.05 - .38 * f.w
    keep = (abs(f.p[:, 0]) > x - .35 * ss(3.8, 4.6, f.p[:, 1])) & (f.p[:, 1] < high) & (f.p[:, 1] > max(low, -.62)) & (abs(f.p[:, 0]) > np.where(f.p[:, 1] < 1.5, 2.6, 1.9 * (f.p[:, 1] < 2.6)))
    a = part(f, keep, slot, "arm")
    return [tuck(a, *pair(*sleeves)) if sleeves else a]


def part(f, keep, slot, skin):
    """Some of a form, as it is."""
    faces = f.f[keep[f.f].all(1)]
    used, faces = np.unique(faces, return_inverse=True)
    return Solid(f.p[used], faces.reshape(-1, 3), slot, f.n[used], None, skin)


def watch(f, left=True, strap="belt"):
    a, b = V(*f.arm[-2][:3]), V(*f.arm[-1][:3])
    c, d = a + (b - a) * .30, unit(b - a)
    x = unit(np.cross(d, V(0, 0, 1)))
    z = np.cross(x, d)
    q = np.arange(32) / 32 * TAU
    aim = np.sin(q)[:, None] * x + np.cos(q)[:, None] * z
    p = c + aim * cast(f.arms, np.broadcast_to(c, aim.shape), aim, .025, 1.0, 50)[:, None]
    out = [G.band(p, aim, .17, strap, 4, .025, "arm", True)]
    face = unit(x * -1 + z * .25)
    face = face if (face @ V(1, 0, .2)) > 0 else -face
    at = c + face * (cast(f.arms, c[None], face[None], .03, 1.0, 50)[0])
    out.append(lathe([(1e-3, .055), (.15, .055), (.165, .07), (.175, .05), (.175, 0)], at, face, "metal", "arm", 24))
    out.append(lathe([(1e-3, .060), (.150, .058)], at, face, "dial", "arm", 24))
    return out


def worker(f):
    """A fitter of the city's works: a boiler suit with the sleeves rolled, patch pockets, a belt, and boots laced high."""
    keys = [(0, .15, .85), (.02, .33, 1.30), (.08, .40, 1.42), (.2, .42, 1.36), (.33, .42, 1.16), (.45, .45, .92), (.58, .53, .72), (.7, .56, .64), (.82, .54, .60), (.92, .44, .54), (.98, .24, .42), (1.0, .05, .24)]
    boots = G.shoe(f, "boots", keys=keys, heel=.30, thick=.14, laces=7)
    legs = G.trousers(f, "overall", waist=1.62, knee=.94, foot=.74, ease=.16, seat=.18, crease=0., longer=1.035, stiff=.07, wear=1.3, shoes=[boots[0]], hem=-8.80, rise=.45)
    coat = G.jacket(f, "overall", hem=1.10, button_y=4.45, vee=.55, ease=(.24, .30, .30), pad=(.02, .0), lap=.06, cutaway=-.06, round_=0., rows=(26, 28), longer=1.06, stiff=.05, waist_y=1.5)
    arm = G.sleeve(f, "overall", upto=.60, wrist=.60, elbow=.62, wide=(.86, .90), start=(1.28, 4.40, -1.0), cap=.06, wear=1.2, hold=1.01, longer=1.05, stiff=.05, n=36)
    out = [*pair(*boots), *legs, *[turned(q, "hem") for q in legs], coat, *edges(coat, "start", "end"), *pair(arm, G.cuff(arm, "overall_back", .42, 1.08), G.cuff(arm, "overall_back", .30, 1.13))]
    out += G.lapels(coat, "overall", G.row_at(coat, 4.25), .985, ((0, 0), (.25, .30), (.6, .55), (.85, .74)), .28, off=.045, roll=.06) + G.coat_collar(coat, "overall", (.60, .84), .28, start=.04, slant=.38)
    for r in (False, True):
        out += [flap(coat, 3.55, .42, 1.05, 1.20, r, off=.05, puff=.05, n=(20, 20)), flap(coat, 3.62, .40, 1.09, .36, r, off=.085, point=.12)]
        out += G.button(*front(coat, 3.36, .945, r, .12), .075, "metal", coat, holes=False)
        out += stitches(coat, 3.55, .42, 1.05, 1.20, r)
    for y in (3.9, 3.1, 2.3):
        out += G.button(*front(coat, y, .12), .08, "metal", coat, holes=False)
    out += G.belt(f, "belt", 1.52, .34, .32, loops="overall")
    for q in legs:                                                         # a rule pocket and a patch on the knee
        out.append(G.patch(q, lambda a, b: (.17 + .16 * a, .60 + .12 * b), "overall", .05, (18, 16), .03))
    out += [tuck(tee_front(f), coat), throat(f)] + bare_arms(f, "skin", -9, 2.6, arm) + watch(f)
    return out + neckerchief(f, "scarf", (.66, .66), (5.34, 5.66), .17)


def stitches(coat, y, w, wide, high, right):
    tall = coat.p[-1, 0, 1] - coat.p[0, 0, 1]
    v0 = G.row_at(coat, y)
    q = np.linspace(0, 1, 16)
    u, v = G.along_row(coat, np.r_[np.full(16, w + .05), w + .05 + (wide - .10) * q, np.full(16, w + wide - .05)], v0 - np.r_[high * q, np.full(16, high), high * (1 - q)] * .955 / tall, right)
    return [cord(coat.at(u, v, .062), .009, "thread", coat, 4)]


def neckerchief(f, slot, r, y, thick, ends=.75, side=0.):
    """A scarf knotted at the throat, or, by `side`, beside it."""
    a = np.arange(72) / 72 * TAU
    ring = G.neck_ring(f, a, r, y)
    out_ = unit(np.stack([np.sin(a), 0 * a, np.cos(a)], -1))
    rows = []
    for k in np.linspace(0, TAU, 17)[:-1]:
        fold = 1 + .13 * np.sin(3 * k + 6 * np.sin(a) + 2) + .07 * np.sin(5 * k - 9 * np.cos(a))
        rows.append(ring + (out_ * (np.cos(k) * thick * .62)[..., None] if np.ndim(k) else out_ * np.cos(k) * thick * .62) * fold[:, None] + V(0, 1, 0) * (np.sin(k) * thick * fold)[:, None])
    rows.append(rows[0])
    s = Sheet(np.stack(rows), slot, True, skin="trunk")
    s.flip = (s.normals() * (s.p - ring)).sum() < 0
    at = G.neck_ring(f, np.array([side]), r, y)[0] + out_[0] * thick * .7
    knot = lathe([(1e-3, -.13), (.09, -.12), (.13, -.03), (.12, .06), (.08, .12), (1e-3, .13)], at + V(0, 0, .02), V(.3, 1, .1), slot, "trunk", 14)
    res = [s, knot]
    for e in (-1, 1):
        t = np.linspace(0, 1, 16)
        w = np.linspace(-1, 1, 11)
        half = .05 + .24 * t ** .8
        x = e * (.03 + .26 * t)[:, None] + half[:, None] * w[None]
        y_ = -(ends * (.9 if e > 0 else .75) * t)[:, None] + .10 * e * w[None] * t[:, None]
        p = np.stack([x, y_, .05 * np.sin(4 * w)[None] * (1 - .4 * t)[:, None] + .05 * np.sin(5 * t)[:, None]], -1) + at + V(0, -.02, .06)
        p = G.clear(f.trunk, p, .10)
        g = Sheet(p, slot, skin="trunk")
        g.flip = g.normals()[..., 2].sum() < 0
        res += [g, turned(g, "top", .06, .02), turned(g, "start", .06, .02), turned(g, "end", .06, .02)]
    return res


# ---- Hers ----------------------------------------------------------------------------------------------------------

def scoop(f, r=(.62, .62), front_=5.10, back=5.46, z=-.52, point=0.):
    """A neckline: how low it is before and behind, and by `point` how much of a V."""
    def ring(a):
        k = (1 - np.cos(a)) / 2
        c = np.maximum(0, np.cos(a))
        return np.stack([r[0] * np.sin(a), front_ + (back - front_) * k - point * c ** 3, z - .30 * k + r[1] * np.cos(a)], -1)
    return ring


def chest(f, *over, slot="skin", low=3.4, sides=1.45):
    """What a neckline shows of her."""
    p = f.p
    a = part(f, (p[:, 1] > low) & (abs(p[:, 0]) < sides) & (p[:, 1] < 6.2), slot, "trunk")
    return tuck(a, *over) if over else a


def throat(f):
    """What an open collar shows of him."""
    p = f.p
    out = part(f, (p[:, 1] > 4.6) & (abs(p[:, 0]) < .95) & (p[:, 1] < 6.1), "skin", "trunk")
    out.p = out.p - out.n * (.15 * ss(4.95, 6.10, out.p[:, 1]))[:, None]     # the neck of his head comes out of it without a step
    return out


def shirtwaist(f):
    """A shirtwaist dress in red with white spots: a buttoned bodice, short cuffed sleeves, a belt, and a circle of skirt over a petticoat."""
    shoes = G.pump(f, "shoes", .62)
    top = G.jacket(f, "dress", hem=1.45, button_y=4.35, vee=.50, ease=(.055, .05, .05), pad=(-.02, .0), lap=.06, cutaway=-.06, round_=0., rows=(24, 30), waist_y=1.6, longer=1.0, drape_=False)
    arm = G.sleeve(f, "dress", upto=.40, wrist=.52, elbow=.52, wide=(.60, .68), start=(1.34, 4.42, -.98), cap=.12, wear=.3, hold=1.01, n=26, longer=1.0)
    skirt = G.swing(f, "dress", 1.52, -5.95, 4.2, 13, .52)
    lace = G.underskirt(f, 1.3, -6.00, 3.55)
    out = [*pair(*shoes), *stockings(f, .62, shoes[0]), top, *edges(top, "start", "end"), *pair(arm, G.cuff(arm, "collar", .26, 1.05)), skirt, turned(skirt, "hem", .25, .03), lace]
    out += G.lapels(top, "collar", G.row_at(top, 4.15), .985, ((0, 0), (.25, .24), (.6, .46), (.85, .64)), .22, off=.04, roll=.05) + G.coat_collar(top, "collar", (.44, .72), .16, start=.04, slant=.36)
    for y in (3.85, 3.25, 2.65, 2.05):
        out += G.button(*front(top, y, .10), .065, "button", top)
    out += G.belt(f, "belt", 1.55, .36, .12, metal="buckle", buckle=(.20, .22))
    tuck(lace, skirt, d=.05)
    return out + [chest(f, top)] + bare_arms(f, "skin", -9, 3.9, arm) + earrings("pearl")


def stockings(f, heel, shoe, top=-2.0):
    """Her legs in nylons, with a seam behind, in that shoe, as far up as a skirt may fly."""
    a, b, *seams = G.bare_legs(f, "nylon", heel, top=top, seam="seam")
    return [tuck(a, shoe, d=.02), tuck(b, mirrored(shoe), d=.02), *seams]


def earrings(slot, r=.07, drop=0.):
    """At the lobes of her ears, which come from the head."""
    prof = [(1e-3, -1), (.5, -.866), (.866, -.5), (1, 0), (.866, .5), (.5, .866), (1e-3, 1)]
    out = []
    for e in (1, -1):
        out.append(lathe([(a * r, b * r) for a, b in prof], V(e * EAR[0], EAR[1], EAR[2]), V(0, 1, 0), slot, "head", 12))
        if drop:
            out.append(lathe([(a * r * 1.3, b * r * 1.9) for a, b in prof], V(e * EAR[0], EAR[1] - drop, EAR[2]), V(0, 1, 0), slot, "head", 12))
    return out


EAR = V(.862, 6.81, -.27)


def gown(f):
    """For the opera: a gown of green satin, off the shoulder, with a long full skirt, white gloves over the elbow, and pearls."""
    ring = lambda a: np.stack([1.62 * np.sin(a), 4.16 + .20 * abs(np.sin(a)) - .10 * np.maximum(0, np.cos(a)), -.62 + 1.25 * np.cos(a)], -1)
    top = G.closed_top(f, "satin", 1.40, ring, .035, sdf=f.block(-.02, -.05), rows=(26, 14))
    skirt = G.swing(f, "satin", 1.52, -9.05, 4.4, 11, .62, m=240, n=60, seed=11, gather=.06, shape=.66, under=.84, settle=1.6)
    net = tuck(G.underskirt(f, 1.3, -8.7, 3.6), skirt, d=.05)
    out = [*pair(*G.pump(f, "shoes", .62)), top, skirt, turned(skirt, "hem", .3, .03), net]
    # The fold of cloth round her shoulders.
    a = np.arange(120) / 120 * TAU
    arms = lambda p: np.minimum(f.block(-.02, 0.)(p), f.arms(p))
    c = np.stack([0 * a, np.full(120, 4.02), np.full(120, -.62)], -1)
    d = np.stack([np.sin(a), 0 * a, np.cos(a)], -1)
    rows = []
    for k in np.linspace(0, 1, 15):
        h = c + V(0, 1, 0) * ((-.42 + .86 * k) + .10 * np.sin(a) ** 2 - .10 * np.exp(-(np.angle(np.exp(1j * a)) / .35) ** 2) * (k - .2))[:, None]
        off = .05 + .15 * np.sin(np.pi * np.clip(k, 0, 1)) ** .7 + .030 * np.sin(k * 15 + 2 * np.sin(3 * a)) * np.sin(np.pi * k)
        rows.append(h + d * cast(arms, h, d, off, 3.4)[:, None])
    fold = Sheet(np.stack(rows), "satin", True, skin="trunk")
    fold.flip = (fold.normals() * d).sum() < 0
    fold.finer(2)
    out += [fold, turned(fold, "top", .2, .03)]
    out.append(G.waistband(f, "satin", 1.56, .22, .07))
    q = np.arange(200) / 200 * TAU
    for k, (low, wide) in enumerate(((4.86, .66), (4.66, .78))):
        out.append(G.pearls(f, np.stack([wide * np.sin(q), low + (5.42 - low) * ((1 - np.cos(q)) / 2) ** .7, -.55 + .62 * np.cos(q) - .15 * (1 - np.cos(q)) / 2], -1), r=.052))
    long = gloves(f, "glove", 2.35)
    out += long + bare_arms(f, "skin", 1.95, 4.9, long[0]) + [chest(f, top, low=3.6, sides=2.2)] + earrings("pearl", .065, .19)
    return out


def gloves(f, slot, top, m=30, n=40):
    """Long gloves to the height `top`; the hands themselves wear the same cloth."""
    arm = np.array([k[:3] for k in f.arm])
    y = np.linspace(top, -.36, n)
    c = np.stack([np.interp(-y, -arm[:, 1], arm[:, k]) for k in range(3)], -1)
    d = unit(np.gradient(c, axis=0))
    x = unit(np.cross(d, V(0, 0, 1)))
    z = np.cross(x, d)
    a = np.arange(m) / m * TAU
    aim = np.sin(a)[None, :, None] * x[:, None] + np.cos(a)[None, :, None] * z[:, None]
    crumple = .018 * np.sin(y * 9 + 0)[:, None] * np.sin(a * 2 + 3 * y[:, None]) + .012 * np.sin(17 * y)[:, None]
    p = c[:, None] + aim * cast(f.arms, np.broadcast_to(c[:, None], aim.shape), aim, .003 + (.027 + crumple) * ss(-.36, .10, y)[:, None], 1.0, 50)[..., None]
    g = Sheet(p, slot, True, skin="arm")
    g.flip = (g.normals() * aim).sum() < 0
    g.finer(2)
    return pair(g, turned(g, "hem", .1, .03))


def costume(f):
    """Town wear after the New Look: a jacket nipped at the waist with a spring over the hips, a pencil skirt, short gloves, a brooch."""
    skirt = G.pencil(f, "tweed", 1.55, -5.6, ease=.10)
    coat = G.jacket(f, "tweed", hem=-.25, button_y=3.55, vee=.55, ease=(.10, .075, .16), pad=(.02, .03), lap=.06, cutaway=.12, round_=.18, rows=(38, 30), flare=.034, waist_y=1.62, longer=1.0, drape_=False)
    arm = G.sleeve(f, "tweed", upto=.86, wrist=.40, elbow=.44, wide=(.63, .70), start=(1.34, 4.44, -1.0), cap=.16, wear=.35, hold=.95)
    shoes = G.pump(f, "shoes", .66)
    out = [*pair(*shoes), *(tuck(q, skirt, d=.07) if len(q.p) > 1000 else q for q in stockings(f, .66, shoes[0])), skirt, turned(skirt, "hem"), coat, *edges(coat, "hem", "start", "end"), *pair(arm, G.cuff(arm, "collar", .40, 1.12))]
    out += G.lapels(coat, "tweed", G.row_at(coat, 3.55), .985, ((0, 0), (.2, .32), (.5, .56), (.8, .74)), .25, off=.05, roll=.06) + G.coat_collar(coat, "collar", (.46, .82), .16, start=.04, slant=.40)
    for y in (3.35, 2.7, 2.05, 1.4):
        out += G.button(*front(coat, y, .11), .085, "button", coat, holes=False)
    out += [flap(coat, .62, .55, .95, .26, r, slope=-.10, slot="collar", off=.05) for r in (False, True)]
    at, n = front(coat, 4.05, 1.02, off=.09)
    out += brooch(at, n, coat) + [chest(f, coat)] + earrings("pearl")
    q = np.arange(160) / 160 * TAU
    out.append(G.pearls(f, np.stack([.60 * np.sin(q), 5.02 + .46 * ((1 - np.cos(q)) / 2) ** .8, -.55 + .60 * np.cos(q)], -1), r=.045))
    return out + gloves(f, "glove", .30, n=14)


def brooch(at, n, skin):
    x = unit(np.cross(V(0, 1, 0), n))
    y = np.cross(n, x)
    out = [lathe([(.07, 0), (.06, .04), (1e-3, .06)], at, n, "jewel", skin, 12)]
    for k in range(9):                                                     # a rising sun
        a = np.pi * k / 8
        d = x * np.cos(a) + y * np.sin(a)
        out.append(cord([at + d * .08, at + d * .15 + n * .02, at + d * (.23 if k % 2 else .30)], np.array([.022, .024, .008]), "metal", skin, 5))
    return out


def bobbysoxer(f):
    """Seventeen: a short-sleeved pullover, a felt circle skirt with a whale on it, a scarf, white socks and saddle shoes."""
    keys = [(0, .10, .30), (.02, .27, .62), (.08, .34, .74), (.2, .36, .76), (.33, .37, .80), (.45, .38, .74), (.58, .44, .62), (.7, .46, .52), (.82, .43, .45), (.92, .33, .38), (.98, .17, .28), (1.0, .04, .16)]
    shoes = G.shoe(f, "shoes", keys=keys, heel=.18, laces=4, cap=False)
    top = G.closed_top(f, "knit", 1.15, scoop(f, (.56, .56), 5.24, 5.44), lambda a, y: .07 + .05 * ss(2.6, 1.9, y) * ss(1.1, 1.6, y), sdf=f.block(), drape_=.03, longer=1.01)
    arm = G.sleeve(f, "knit", upto=.36, wrist=.47, elbow=.47, wide=(.60, .68), start=(1.34, 4.42, -.98), cap=.06, wear=.25, hold=1.01, n=26, longer=1.0)
    skirt = G.swing(f, "felt", 1.55, -5.7, 4.35, 10, .55, seed=21, gather=0.)
    out = [*pair(*shoes), *G.bare_legs(f, "skin", None, top=-2.0), *pair(*sock(f)), top, skirt, turned(skirt, "hem", .2, .04), tuck(G.underskirt(f, 1.3, -5.3, 3.7), skirt, d=.05), *pair(arm, G.cuff(arm, "rib", .22, 1.0))]
    rib = top.p[-1]
    d, n = unit(top.p[-1] - top.p[-4]), top.normals()[-1]
    g = Sheet(np.stack([rib - d * .10, rib - d * .09 + n * .03, rib + d * .02 + n * .04, rib + d * .08 + n * .01, rib - d * .02 - n * .02]), "rib", True, skin=top)
    g.flip = (g.normals()[1] * n).sum() < 0
    out += [g, *G.belt(f, "belt", 1.50, .34, .13, metal="buckle", buckle=(.17, .20))]
    s = shoes[0]
    out += pair(G.patch(s, lambda a, b: (.04 + .92 * a, .30 + .30 * b), "saddle", .018, (40, 14)))
    out += whale(skirt)
    return out + neckerchief(f, "scarf", (.53, .52), (5.44, 5.62), .13, .55) + bare_arms(f, "skin", -9, 3.9, arm) + [chest(f, top, low=4.4)]


def sock(f, slot="sock"):
    """Turned down at the ankle."""
    y = np.r_[-9.0, -8.75, -8.5, -8.3, -8.1, -7.95, -7.93, -8.05, -8.25, -8.38, -8.36]
    off = np.r_[.03, .03, .035, .035, .04, .045, .07, .09, .095, .085, .05]
    a = np.arange(28) / 28 * TAU
    k = np.array(f.legs)
    c = np.stack([np.interp(y, k[::-1, 1], k[::-1, 0]), y, np.interp(y, k[::-1, 1], k[::-1, 2])], -1)
    d = np.stack([np.sin(a), 0 * a, np.cos(a)], -1)
    aim = np.broadcast_to(d, (len(y), 28, 3))
    p = c[:, None] + aim * cast(lambda q: np.minimum(f.leg(q), G.foot(f, .18)[0](q)), np.broadcast_to(c[:, None], aim.shape), aim, off[:, None] + .012 * np.sin(5 * a)[None], 1.2, 50)[..., None]
    g = Sheet(p, slot, True, skin="foot")
    g.flip = (g.normals()[:5] * aim[:5]).sum() < 0
    return [g.finer(2)]


def whale(skirt):
    """The badge on her skirt, cut from felt: our whale in place of a poodle, with a spout of beads."""
    long = np.linalg.norm(np.diff(skirt.p, axis=1), axis=2).sum(1)
    tall = np.linalg.norm(np.diff(skirt.p, axis=0), axis=2).mean(1).sum()
    u0, v0 = .075, .20
    row = lambda v: np.interp(v * (len(long) - 1), np.arange(len(long)), long)
    place = lambda x, y: (u0 + x / row(v0), v0 + y / tall)
    q = np.linspace(0, 1, 40)

    def body(a, b):
        x = -1.35 + 2.55 * a
        mid = .10 * np.sin(np.pi * a) + .55 * ss(.72, 1., a) ** 1.5
        half = .46 * np.maximum(1e-3, np.sin(np.pi * np.clip(a, 0, 1) ** .62)) ** .75 * (1 - .82 * ss(.45, .98, a)) + .03
        return place(x, mid + half * (2 * b - 1))
    out = [G.patch(skirt, body, "badge", .055, (48, 16))]
    for e in (-1, 1):
        out.append(G.patch(skirt, lambda a, b, e=e: place(1.17 + e * .42 * a + .02, .62 + .34 * a + .16 * np.sin(np.pi * np.clip(a, 0, 1)) * (2 * b - 1) + .05 * (2 * b - 1) * (1 - a)), "badge", .055, (14, 8)))
    out.append(G.patch(skirt, lambda a, b: place(-.45 + .30 * a + .16 * b, -.34 - .34 * a + .05 * b), "badge", .065, (10, 6)))
    u, v = place(-1.02, .10)
    at = skirt.at(u, v, .07)
    out.append(lathe([(1e-3, .03), (.035, .02), (.04, 0)], at, unit(skirt.at(u, v, .3) - at), "pearl", skirt, 10))
    for x, y in ((-.72, .72), (-.72, .90), (-.62, 1.06), (-.48, 1.12), (-.84, 1.06), (-.98, 1.10)):
        u, v = place(x, y)
        at = skirt.at(u, v, .03)
        out.append(lathe([(1e-3, .05), (.03, .04), (.045, 0)], at, unit(skirt.at(u, v, .3) - at), "pearl", skirt, 10))
    return out


def capri(f):
    """A day by the sea: a checked blouse knotted at the waist, black capri trousers and flat shoes."""
    shoes = G.pump(f, "shoes", .10, throat=.76, side_=(52, 34, 16, 18), point=.05)
    legs = G.trousers(f, "capri", waist=1.60, hem=-6.95, knee=.45, foot=.45, ease=.045, seat=.045, crease=0., longer=1.01, stiff=.10, wear=.12, rise=0.)
    top = G.jacket(f, "gingham", hem=1.35, button_y=3.95, vee=.62, ease=(.075, .085, .07), pad=(-.02, 0.), lap=.06, cutaway=-.05, round_=0., rows=(26, 30), waist_y=1.5, longer=1.02, stiff=.08)
    legs = [tuck(q, top, d=.05) for q in legs]
    arm = G.sleeve(f, "gingham", upto=.42, wrist=.50, elbow=.50, wide=(.61, .70), start=(1.34, 4.42, -.98), cap=.08, wear=.5, hold=1.01, n=26, longer=1.01)
    out = [*pair(*shoes), *(tuck(q, *pair(shoes[0]), d=.02) for q in G.bare_legs(f, "skin", .10, top=-6.3)), *legs, *[turned(q, "hem", .2) for q in legs], top, *edges(top, "hem", "start", "end"), *pair(arm, G.cuff(arm, "gingham", .30, 1.06))]
    out += G.lapels(top, "gingham", G.row_at(top, 3.75), .985, ((0, 0), (.2, .30), (.5, .54), (.82, .76)), .24, off=.04, roll=.05) + G.coat_collar(top, "gingham", (.48, .84), .20, start=.04, slant=.42)
    for y in (3.45, 2.80, 2.15):
        out += G.button(*front(top, y, .10), .06, "button", top)
    # The knot at her waist, and its two ends.
    at = G.around(f, f.trunk, 0., 1.52, .16)
    out.append(lathe([(1e-3, -.16), (.11, -.14), (.155, -.03), (.145, .07), (.09, .14), (1e-3, .16)], at, V(1, .25, .1), "gingham", "trunk", 16))
    for e in (-1, 1):
        t, w = np.linspace(0, 1, 18), np.linspace(-1, 1, 9)
        half = .07 + .20 * t ** .8
        p = np.stack([e * (.08 + .55 * t)[:, None] + .25 * half[:, None] * w[None], -(.62 * t ** 1.3)[:, None] + half[:, None] * w[None], .04 * np.sin(4 * w + e)[None] * (1 - .5 * t)[:, None] + .07 * np.sin(4 * t)[:, None]], -1) + at + V(0, 0, .04)
        g = Sheet(G.clear(f.trunk, p, .11), "gingham", skin="trunk")
        g.flip = g.normals()[..., 2].sum() < 0
        out += [g, turned(g, "top", .06, .02), turned(g, "start", .06, .02), turned(g, "end", .06, .02)]
    a = np.arange(96) / 96 * TAU
    c = np.stack([0 * a, 1.48 + .05 * np.sin(2 * a), np.full(96, -.42)], -1)
    d = np.stack([np.sin(a), 0 * a, np.cos(a)], -1)
    roll = c + d * cast(f.trunk, c, d, .12)[:, None]
    out.append(cord(roll, .10 + .022 * np.sin(7 * a), "gingham", "trunk", 10, 1.25, closed=True))
    u = .25
    for q in legs:                                                         # a slit at the calf
        out.append(cord(q.at(np.full(10, u), np.linspace(.0, .10, 10), .008), .012, "thread", q, 4))
    return out + [chest(f, top, low=3.2)] + bare_arms(f, "skin", -9, 3.9, arm) + earrings("hoop", .055)


LOOKS = dict(suit=("m", suit), dinner=("m", dinner), rocker=("m", rocker), sport=("m", sport), worker=("m", worker),
             shirtwaist=("f", shirtwaist), gown=("f", gown), costume=("f", costume), bobbysoxer=("f", bobbysoxer), capri=("f", capri))


def cut(name):
    sex, make = LOOKS[name]
    return make(Form(sex))


# ---- What it is all made of ----------------------------------------------------------------------------------------

KINDS = ("wool", "leather", "polish", "satin", "denim", "knit", "felt", "gingham", "dots", "tweed", "cotton", "metal", "pearl", "skin", "nylon",
         "rubber", "jewel", "terry", "lace", "eye", "scalp", "hair", "dial", "face", "hand", "lash", "cord")           # as Wardrobe::Kind in src/wardrobe.h
BLACK, WHITE = "17181a", "efebe2"
# Of each material its kind, its colour, a second one, and how large its pattern is.
STUFF = dict(
    shirt=("cotton", WHITE), tee=("knit", WHITE, WHITE, .5), collar=("cotton", "f1ede4"), petticoat=("lace", "f4f1ea"), glove=("cotton", "efebe3"), sock=("terry", "f0eee8"),
    button=("rubber", "2a2320"), stud=("jewel", "101114"), thread=("cotton", "9c8a6c"), lace=("cotton", "1c1917"), sole=("rubber", "211a16"), belt=("leather", "3a2419"),
    metal=("metal", "c3c2be"), buckle=("metal", "c9a65e"), hoop=("metal", "d3ab58"), pearl=("pearl", "efe6da"), jewel=("jewel", "20408c"), dial=("dial", "ece6d6", "20201e"),
    nylon=("nylon", "a57d63", "5b3d2d"), seam=("cotton", "4a3024"), skin=("skin", "ffffff"), glovehand=("cotton", "efebe3"))
# Then of each of them: skin, lips and how much beard or paint; eyes; hair and where the light catches it; and their clothes.
WORN = dict(
    suit=dict(face=("ffffff", "b0706a", .25), eye="5a7486", hair=("3b271b", "7d5a3f"), suit=("wool", "55565c", "6c6d73"), tie=("satin", "6b1f2a", "d9c7a0", 1.), shoes=("polish", "35190f")),
    dinner=dict(face=("f3dcc8", "a5665c", .35), eye="4a3020", hair=("120f0e", "4a4440"), coat=("wool", "ece3cd", "ece3cd", 2.), trousers=("wool", "1a1b1f", "1a1b1f", 2.), silk=("satin", "131317", "131317"),
                patent=("polish", "0d0d0f"), flower=("felt", "a3182a")),
    rocker=dict(face=("fff4ec", "ab6d66", .55), eye="42546a", hair=("1b1310", "5a4436"), leather=("leather", "17171a"), denim=("denim", "2c4468", "8ea3bd"), denim_back=("denim", "8fa2b8", "b9c5d2"), boots=("leather", "211c19")),
    sport=dict(face=("f7d9bd", "a8685a", .15), eye="6b8a99", hair=("9a7440", "d9b878"), shirt=("cotton", "f3efe4"), panel=("cord", "6a432a"), piping=("cotton", "2e1c12"), slacks=("cord", "5e3b26"),
               loafers=("polish", "6a2d18"), tee=("knit", WHITE, WHITE, .5)),
    worker=dict(face=("ffe6d8", "ab6a60", .75), eye="5f7f5c", hair=("6b2f17", "c0713c"), overall=("denim", "3c5068", "93a6b8", 2.), overall_back=("denim", "8496a8", "a7b5c2", 2.), scarf=("cotton", "9c2a22"), boots=("leather", "38271b")),
    shirtwaist=dict(face=("fff1ea", "b3212c", 1.), eye="4d6a4a", hair=("40210f", "96603a"), dress=("dots", "a81722", "f6efe6", .34), shoes=("polish", "8e1520"), belt=("leather", "f0ebe0")),
    gown=dict(face=("8c7264", "8f1d2c", 1.), eye="2c1a11", hair=("110d0c", "4e3d36"), satin=("satin", "0f5c3d", "0f5c3d"), shoes=("satin", "0f5c3d", "0f5c3d"), glove=("satin", "f2eee4", "f2eee4"), glovehand=("satin", "f2eee4", "f2eee4")),
    costume=dict(face=("f1d3bb", "a92836", 1.), eye="3a2416", hair=("1a1210", "5d463a"), tweed=("tweed", "6f8cae", "c4d2e2"), shoes=("polish", "1d2433"), button=("pearl", "e9e4da")),
    bobbysoxer=dict(face=("fff0e8", "bf4a50", .7), eye="566f84", hair=("a8743a", "e8c48a"), knit=("knit", "efcf72", "efcf72", 1.), rib=("knit", "efcf72", "efcf72", 2.), felt=("felt", "146a70"), badge=("felt", "f1ece0"),
                    scarf=("satin", "b3232c", "b3232c"), ribbon=("satin", "146a70", "146a70"), saddle=("polish", "23201f"), shoes=("polish", "efe9dc"), lace=("cotton", "efe9dc"), belt=("leather", "2a1c15")),
    capri=dict(face=("ffece2", "bb2a30", 1.), eye="4c626c", hair=("7e2c14", "d07a42"), gingham=("gingham", "b8202e", "f6f1e8", .16), bandana=("dots", "b8202e", "f6f1e8", .30), capri=("cotton", "1b1b1f"), shoes=("polish", "1a1a1d")))


def number(c):
    """A colour as the film has it: linear, by the square."""
    return [(int(c[i:i + 2], 16) / 255) ** 2 for i in (0, 2, 4)]


def material(name, slot):
    own = WORN[name]
    if slot in ("face", "hand"):
        tint, lips, beard = own["face"]
        return slot, tint, lips, beard
    if slot == "skin":
        return "skin", own["face"][0], own["face"][0], 1.
    if slot == "nylon":
        return "nylon", own["face"][0], "4a2f22", 1.
    if slot == "eye":
        return "eye", own["eye"], own["eye"], 1.
    if slot in ("hair", "scalp"):
        return (slot, *own["hair"], 1.)
    if slot == "lash":
        return "lash", "0b0807", "0b0807", 1.
    kind, a, *more = own.get(slot) or STUFF[slot]
    b, scale = (*more, a, 1.)[:2] if more else (a, 1.)
    return kind, a, b, scale if isinstance(scale, float) else 1.


def gather(pieces):
    """Small things of one stuff on one bone go together."""
    from director.tailor import join
    out, sets = [], {}
    for p in pieces:
        if isinstance(p, Solid) and p.skin == "head" and len(p.p) < 400:
            sets.setdefault(p.slot, []).append(p)
        else:
            out.append(p)
    return out + [join(v) for v in sets.values()]


def finished(name):
    """One of them, packed."""
    from director import fit, heads
    from director.act_jack import Hand
    from director.jack_rig import Rig
    rig = Rig("local-assets/jack.bin")
    sex = LOOKS[name][0]
    dressed, locks, wide = heads.dress_hair(rig, name)
    pieces = gather(cut(name) + [p for p in dressed if p.slot != "face"])
    for p in pieces:                                                       # the seam goes where a tailor has it: behind, or on the inside of a sleeve and a leg
        if isinstance(p, Sheet) and p.closed and p.shape[1] >= 60 and p.skin in ("trunk", "skirt", "arm", "leg"):
            p.p = np.roll(p.p, -(p.shape[1] * (2 if p.skin in ("trunk", "skirt") else 3) // 4), 1)
    if sex == "f":                                                         # her neck is shorter than his
        for p in pieces:
            if isinstance(p.skin, str) and p.skin == "head":
                p.p = p.p - [0, heads.NECK, 0]
        locks = locks - [0, heads.NECK, 0]
    slots = ["face", "hand", "hair", "lash", "eye"]                          # src/wardrobe.h counts on these
    if name in ("gown", "costume"):
        slots[1] = "glovehand"
    twins, seen = [], []
    for p in pieces:
        if any(fit.pair(q, p) for q in seen):
            continue
        twins.append(any(fit.pair(p, q) for q in pieces if q is not p))
        seen.append(p)
        if p.slot not in slots:
            slots.append(p.slot)
    k = fit.Packet()
    k.text(name)
    k.put(sex == "f")
    k.real(.62 if name in ("shirtwaist", "gown") else .66 if name == "costume" else 0.)
    q, t = fit.stance(Hand(rig), name, sex == "f")
    k.put(q * 32767, t * 1000)
    k.put(len(slots))
    for s in slots:
        kind, a, b, scale = material(name, s)
        k.put(KINDS.index(kind))
        k.real(*number(a), *number(b), scale)
    weigher = fit.Weigher(fit.Skin(rig, sex == "f"))
    k.put(len(seen))
    for p, twin in zip(seen, twins):
        fit.put_piece(k, p, slots.index(p.slot), weigher, twin, *fit.parent(p, seen))
    fit.put_hair(k, locks, wide)
    return k.out


def bodies():
    """The heads and hands of a man and a woman: which triangles of the rig, and where their corners are at rest."""
    from director import fit, heads
    from director.dress_jack import parts
    from director.jack_rig import ARM, HEAD, SKIN, Rig
    rig = Rig("local-assets/jack.bin")
    size = np.bincount(parts(rig))[parts(rig)][rig.faces[:, 0]]
    head = (rig.flags & HEAD > 0) & (size > 1000)
    hand = (rig.flags & (ARM | SKIN) == ARM | SKIN)
    k = fit.Packet()
    k.put(head.sum(), hand.sum())
    k.line(np.flatnonzero(head)), k.line(np.flatnonzero(hand))
    for sex in "mf":
        p = np.zeros_like(rig.p)
        at = np.unique(rig.faces[head])
        p[at] = heads.hers(rig.p[at]) - np.outer(ss(5.45, 6.35, rig.p[at, 1]), [0, heads.NECK, 0]) if sex == "f" else rig.p[at]
        at = np.unique(rig.faces[hand])
        p[at] = heads.wristed(rig.p[at], sex, Form(sex).arms)
        k.line(p * fit.FINE)
    for sex in "mf":
        fit.put_body(k, Form(sex), fit.Skin(rig, sex == "f"))
    return k.out


def main():
    from director.fit import Packet
    kept = Path("build/cache/wardrobe.pickle")
    names = sys.argv[1:] or list(LOOKS)
    done = pickle.loads(kept.read_bytes()) if kept.exists() else {}
    with ProcessPoolExecutor(4) as pool:
        for name, out in zip(names, pool.map(finished, names)):
            done[name] = out
            print(f"{name}: {sum(map(len, out)) * 2 / 1e6:.1f} MB before packing", flush=True)
    kept.parent.mkdir(parents=True, exist_ok=True)
    kept.write_bytes(pickle.dumps(done))
    k = Packet()
    k.out = bodies()
    k.put(len(LOOKS))
    for name in LOOKS:
        k.out += done[name]
    data = k.bytes()
    Path("local-assets/wardrobe.bin").write_bytes(data)
    small = lzma.compress(data, preset=9 | lzma.PRESET_EXTREME)
    Path("assets/wardrobe.bin.xz").write_bytes(small)
    print(f"assets/wardrobe.bin.xz: {len(small) / 1e6:.2f} MB")


if __name__ == "__main__":
    main()
