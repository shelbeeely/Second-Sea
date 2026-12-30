"""How the clothes of wardrobe.py hang on the 69 bones of the one rig, and the packet that src/wardrobe.h reads.
Bone weights come from the mesh the film already has: a coat moves as his own clothes do in the same place."""

import struct

import numpy as np
from scipy.spatial import cKDTree

from director.dress_jack import parts
from director.jack_rig import JOINTS
from director.tailor import ARM, NARROW, Sheet, grid_net, ss, unit

SWAP = np.arange(JOINTS)                                                 # the same bone on his other side
SWAP[3:7], SWAP[7:11], SWAP[15:41], SWAP[41:67] = np.arange(7, 11), np.arange(3, 7), np.arange(41, 67), np.arange(15, 41)
FLIP = np.array([-1., 1, 1])
PELVIS, THIGH, CALF, HEAD = 2, (3, 7), (4, 8), 68
FINE = 2000                                                              # steps of a place in a decimetre
SHARE = 4000                                                             # and of a weight in one


class Skin:
    """The weights of a place on somebody. `w`: she is narrower over the shoulders than the rig."""

    def __init__(self, rig, w):
        self.w = w
        size = np.bincount(parts(rig))[parts(rig)]
        dense = np.zeros((len(rig.p), JOINTS))
        np.add.at(dense, (np.arange(len(rig.p))[:, None], rig.j), rig.w)
        p = rig.p
        shirt, trousers, arm = size == 755, size == 484, np.isin(size, [590, 70, 949])
        foot = np.isin(size, [142, 14, 11])
        neck = (size == 1964) & (p[:, 1] < 6.3)
        sets = dict(trunk=shirt | neck | trousers & (p[:, 1] > -5), leg=trousers | foot, arm=arm | shirt & (p[:, 1] > 3.7) & (abs(p[:, 0]) > 1.25), foot=foot | trousers & (p[:, 1] < -5.5))
        self.source = {}
        for name, k in sets.items():                                     # both ways round, so that his two sides are alike
            self.source[name] = cKDTree(np.concatenate([p[k], p[k] * FLIP])), np.concatenate([dense[k], dense[k][:, SWAP]])

    def at(self, p, label):
        p = np.asarray(p, float).reshape(-1, 3)
        if label == "head":
            out = np.zeros((len(p), JOINTS))
            out[:, HEAD] = 1
            return out
        if label == "skirt":
            return self.skirt(p)
        if label == "bare":                                                # an arm with nothing on it creases where it bends, and not a hand's breadth round about
            out = self.at(p, "arm")
            arm = [np.array(k[:3]) - [NARROW * self.w, 0, 0] for k in ARM["f" if self.w else "m"]]
            bend = unit(unit(arm[3] - arm[1]) + unit(arm[5] - arm[3]))
            q = p * np.where(p[:, :1] < 0, FLIP, 1)
            low, hand = ss(-.30, .30, (q - arm[3]) @ bend), ss(-.32, .34, (q - arm[-1]) @ unit(arm[-1] - arm[-2]))
            for a in (15, 41):
                upper, lower = np.arange(a, a + 3), np.arange(a + 3, a + 6)
                all_, one = out[:, a:a + 6].sum(1), lambda k: out[:, k] / np.maximum(out[:, k].sum(1, keepdims=True), 1e-9)
                up, down = one(upper), one(lower)
                up[out[:, upper].sum(1) < .02] = [0, 0, 1]
                down[out[:, lower].sum(1) < .02] = [1, 0, 0]
                all_ += out[:, a + 6:a + 26].sum(1)                        # and the wrist goes into the hand evenly
                out[:, a + 6:a + 26] = 0
                down = np.c_[down[:, :2] / np.maximum(down[:, :2].sum(1, keepdims=True), 1e-9) * (1 - hand[:, None]), hand]
                out[:, a:a + 3], out[:, a + 3:a + 6] = up * (all_ * (1 - low))[:, None], down * (all_ * low)[:, None]
            return out
        if label == "foot" and p[:, 1].max() > -5.2:                       # a bare leg goes on up from the foot, over the knee
            f = ss(-5.6, -4.8, p[:, 1])[:, None]
            low = np.minimum(p, [np.inf, -5.2, np.inf])
            return self.at(low, "foot") * (1 - f) + self.at(p, "leg") * f
        q = p.copy()
        if self.w:
            q[:, 0] += np.sign(q[:, 0]) * NARROW * (1 if label == "arm" else ss(.7, 1.5, abs(q[:, 0])) * ss(2.8, 4., q[:, 1]))
        tree, dense = self.source[label]
        far, k = tree.query(q, 12, workers=-1)
        w = 1 / (far ** 2 + .0025)
        out = (dense[k] * (w / w.sum(1, keepdims=True))[..., None]).sum(1)
        if label in ("leg", "foot"):                                     # below the fork a leg has nothing of the other one
            f = ss(-2.0, -1.1, p[:, 1])[:, None]
            for mine, other, here in ((slice(3, 7), slice(7, 11), p[:, 0] >= 0), (slice(7, 11), slice(3, 7), p[:, 0] < 0)):
                gone = out[here][:, other] * (1 - f[here])
                out[np.ix_(here, np.arange(JOINTS)[mine])] += gone
                out[np.ix_(here, np.arange(JOINTS)[other])] -= gone
        return out

    def skirt(self, p):
        """A skirt hangs from her hips and lies over both her legs."""
        x, y = p[:, 0], p[:, 1]
        out = self.at(np.stack([np.clip(x, -1.6, 1.6), np.maximum(y, .3), np.clip(p[:, 2], -1.6, .8)], 1), "trunk")
        wide = np.hypot(x, p[:, 2] + .4)
        left = ss(-1, 1, x / (.45 + .45 * wide))
        thigh = .92 * ss(.5, -2.4, y)
        tight = ss(2.6, 1.8, wide)                                       # a narrow hem goes with the calves in it
        calf = .80 * ss(-3.6, -6.0, y) * (1 - tight) + ss(-3.7, -4.9, y) * tight
        thigh += (1 - thigh) * calf * tight
        out *= (1 - thigh)[:, None]
        for k, share in enumerate((left, 1 - left)):
            out[:, THIGH[k]] += thigh * share * (1 - calf)
            out[:, CALF[k]] += thigh * share * calf
        return out


def knots(n):
    """Which rows of a sheet have weights of their own. Between them they run evenly."""
    return np.arange(n) if n < 9 else np.unique(np.rint(np.linspace(0, n - 1, (n - 1) // 3 + 1)).astype(int))


def spread(w, n, m, closed):
    """From the knots to every point of a sheet, as src/wardrobe.h does it."""
    r, c = knots(n), knots(m)
    if closed:
        w, c = np.concatenate([w, w[:, :1]], 1), np.r_[c, m]
    a = np.interp(np.arange(n), r, np.arange(len(r)))
    b = np.interp(np.arange(m), c, np.arange(len(c)))
    i, j = np.minimum(a.astype(int), max(len(r) - 2, 0)), np.minimum(b.astype(int), max(len(c) - 2, 0))
    a, b = (a - i)[:, None, None], (b - j)[None, :, None]
    i1, j1 = np.minimum(i + 1, len(r) - 1), np.minimum(j + 1, len(c) - 1)
    return (w[i][:, j] * (1 - b) + w[i][:, j1] * b) * (1 - a) + (w[i1][:, j] * (1 - b) + w[i1][:, j1] * b) * a


class Weigher:
    """Weights of every piece of one look. A pocket goes as the coat under it."""

    def __init__(self, skin):
        self.skin, self.done = skin, {}

    def follow(self, p, piece):
        self.of(piece)
        at, w = self.done[id(piece)][1:]
        far, k = cKDTree(at).query(p, 4, workers=-1)
        s = 1 / (far ** 2 + 1e-4)
        return (w[k] * (s / s.sum(1, keepdims=True))[..., None]).sum(1)

    def of(self, piece):
        """At the knots of a sheet [row, column, bone], at the points of a solid [point, bone], or [1, bone] where all of it goes with one place."""
        if id(piece) in self.done:
            return self.done[id(piece)][0]
        p = piece.p.reshape(-1, 3)
        label = piece.skin
        find = (lambda q: self.follow(q, label)) if not isinstance(label, str) else (lambda q: self.skin.at(q, label))
        small = np.ptp(p, axis=0).max() < .42
        if small or label == "head":
            w = np.rint(tidy(find(p.mean(0)[None])) * SHARE) / SHARE
            full = np.broadcast_to(w, (len(p), JOINTS))
        elif isinstance(piece, Sheet):
            n, m = piece.shape
            r, c = knots(n), knots(m)
            if piece.closed:
                c = c[c < m]
            g = piece.p[np.ix_(r, c)]
            w = find(g.reshape(-1, 3)).reshape(len(r), len(c), JOINTS)
            if isinstance(label, str) and label != "bare" and min(len(r), len(c)) > 5:
                for _ in range(3):
                    side = (np.roll(w, 1, 1) + np.roll(w, -1, 1)) if piece.closed else np.concatenate([w[:, :1], w[:, :-1]], 1) + np.concatenate([w[:, 1:], w[:, -1:]], 1)
                    w = .5 * w + .25 * side
                    w = .5 * w + .25 * (np.concatenate([w[:1], w[:-1]]) + np.concatenate([w[1:], w[-1:]]))
            w = np.rint(tidy(w) * SHARE) / SHARE
            full = spread(w, n, m, piece.closed).reshape(-1, JOINTS)
        else:
            w = np.rint(tidy(find(p)) * SHARE) / SHARE
            full = w
        self.done[id(piece)] = w, p, full
        return w


def tidy(w):
    """Without the crumbs, and one in all."""
    w = np.where(w < .015, 0, w)
    return w / w.sum(-1, keepdims=True)


class Packet:
    """Whole numbers of 16 bits, each told from its neighbours, low and high bytes apart: that packs small."""

    def __init__(self):
        self.out = []

    def put(self, *v):
        for a in v:
            a = np.asarray(a)
            b = np.rint(a).astype(np.int64)
            if not np.isfinite(a).all():
                raise ValueError("The wardrobe has a number that is none")
            self.out.append((b.ravel() & 0xffff).astype("<u2"))

    def real(self, *v):
        self.out.append(np.frombuffer(np.array(v, "<f4").tobytes(), "<u2"))

    def grid(self, g):
        """[row, column]: what is left when three neighbours have foretold it."""
        g = np.rint(g).astype(np.int64)
        if abs(g).max(initial=0) > 32767:
            raise ValueError("The wardrobe has a number that is too large")
        a = np.pad(g, ((1, 0), (1, 0)))
        self.put(a[1:, 1:] - a[:-1, 1:] - a[1:, :-1] + a[:-1, :-1])

    def line(self, v, order=1):
        v = np.rint(np.asarray(v)).astype(np.int64)
        for _ in range(order):
            v = np.diff(v, axis=0, prepend=np.zeros((1, *v.shape[1:]), np.int64))
        self.put(v.T)

    def text(self, s, n=12):
        self.put(np.frombuffer(s.encode().ljust(n, b"\0"), "u1"))

    def bytes(self):
        v = np.concatenate(self.out)
        return b"SSW3" + struct.pack("<I", len(v)) + (v & 255).astype("u1").tobytes() + (v >> 8).astype("u1").tobytes()


def alike(a, b):
    """Whether `b` is `a` on the other side."""
    return type(a) is type(b) and a.slot == b.slot and a.p.shape == b.p.shape and np.abs(a.p * FLIP - b.p).max() < 1e-6


def cloth_of(piece):
    """The cloth in motion that a piece is sewn on: of a pocket, the coat."""
    on = piece.skin
    while isinstance(on, Sheet) and not (on.play and on.play[1]):
        on = on.skin
    return on if isinstance(on, Sheet) else None


def pair(a, b):
    """Whether one of the two can be kept for both: they are alike, and what they are sewn on is one cloth or alike too."""
    on, other = cloth_of(a), cloth_of(b)
    return alike(a, b) and (on is other or on is not None and other is not None and alike(on, other))


def parent(piece, seen):
    """That cloth as its number, and whether the piece is on the other side of it. -1 for none."""
    on = cloth_of(piece)
    for i, q in enumerate(seen if on is not None else ()):
        if q is on or isinstance(q, Sheet) and q.play and alike(q, on):
            return i, q is not on and q.p[..., 0].mean() * on.p[..., 0].mean() < 0
    return -1, False


def put_body(k, form, skin):
    """What cloth in motion lies on: the form it was cut on, with the weights of all that is near."""
    p, _, f = grid_net(form.whole, (-4.4, -9.2, -2.4), (4.4, 6.3, 1.7), .17)
    share = np.exp(-np.stack([form.trunk(p), form.arms(p), form.leg(p)], 1) / .12)
    share /= share.sum(1, keepdims=True)
    put_solid(k, p, f, np.rint(tidy(sum(skin.at(p, name) * share[:, i:i + 1] for i, name in enumerate(("trunk", "arm", "leg")))) * SHARE) / SHARE)


def put_solid(k, p, f, w):
    k.put(len(p) & 0xffff, len(f) & 0xffff, len(f) >> 16)
    k.line(p * FINE)
    k.line(f)
    k.put(len(w))
    bones = np.flatnonzero(w.max(0) > 0)
    k.put(len(bones), *([v] for v in bones))
    for j in bones:
        k.line(w[:, j] * SHARE)


def put_piece(k, piece, slot, weigher, twin, on=-1, crossed=False):
    """One piece: kind, material, what it is like, the bones it goes by, its places, its weights."""
    sheet = isinstance(piece, Sheet)
    w = weigher.of(piece)
    w = w.reshape(-1, JOINTS) if not sheet or w.ndim == 2 else w
    bones = np.flatnonzero(w.reshape(-1, JOINTS).max(0) > 0)
    round_ = sheet and piece.skin == "skirt" and piece.shape[1] > 300
    flags = (sheet and piece.closed) | (sheet and bool(piece.flip)) << 1 | twin << 2 | round_ << 3 | bool(crossed) << 4
    layer, loose = sheet and piece.play and (w.ndim == 3 or not piece.play[1]) and piece.play or (0, None)
    k.put(int(sheet), slot, flags, on + 1, layer)
    if sheet:
        k.put(len(bones), *([v] for v in bones))
        n, m = piece.shape
        k.put(n, m)
        for a in range(3):
            k.grid(piece.p[..., a] * FINE)
        k.put(*(w.shape[:2] if w.ndim == 3 else (1, 1)))
        w = w if w.ndim == 3 else w[:, None]
        for j in bones:
            k.grid(w[..., j] * SHARE)
        if loose:
            c = knots(m)
            k.grid(np.clip(np.broadcast_to(loose(piece.p), (n, m)), 0, 99)[np.ix_(knots(n), c[c < m])] * 100)
    else:
        put_solid(k, piece.p, piece.f, w)


def put_hair(k, locks, wide):
    """Locks next to one another in the file as they are on the head."""
    if not len(locks):
        k.put(0, 0)
        return
    root = np.rint((locks[:, 0] - locks[:, 0].min(0)) * 24).astype(int)
    key = sum((root[:, a] >> b & 1) << (3 * b + a) for a in range(3) for b in range(8))
    order = np.argsort(key, kind="stable")
    g = np.rint(locks[order] * 500).astype(np.int64)
    k.put(*g.shape[:2])
    k.line(g[:, 0])
    k.line(np.rint(wide[order] * 10000)[:, None])
    d = np.diff(g, axis=1)
    k.put((d[:, 0]).T)
    k.put(np.diff(d, axis=1).transpose(2, 1, 0))


# ---- How they stand ------------------------------------------------------------------------------------------------

# His back forwards, turned and sideways; his head the same; where each wrist is (out, up, ahead of the pelvis), its elbow
# (out, up, ahead), the way its fingers point (out, up, ahead) and how far they are stretched; then how far each foot is out and ahead of where it was.
AT_EASE = (2.95, -.72, -.20), (.5, -.1, -1.), (-.05, -1., .22), .45
ON_HIP = (2.50, 1.02, -.02), (1., -.1, -.9), (-.62, -.42, .66), .55
CLEAR = (3.75, -.35, -.10), (.6, .1, -1.), (.18, -1., .28), .75          # of a wide skirt
STANCE = dict(
    suit=((.02, .10, .02), (.03, .22, .0), AT_EASE, ((2.85, -.62, .25), (.6, 0, -1.), (-.05, -1., .35), .35), (.0, .25), (.05, -.15)),
    dinner=((.0, -.12, -.02), (.02, -.25, .03), ((2.05, 1.55, 1.75), (1., -.5, -.4), (-.95, .10, .25), .45), AT_EASE, (.05, .0), (.0, .35)),
    rocker=((-.03, .06, .05), (.10, .20, .05), ((2.22, .50, .62), (1., .1, -.8), (-.42, -.90, .05), .45, (-.25, 0, -1.)), AT_EASE, (.25, .1), (.10, -.05)),
    sport=((.0, -.08, -.03), (-.03, -.20, -.05), AT_EASE, ((2.75, -.45, .45), (.7, 0, -1.), (-.10, -1., .45), .30), (.10, .3), (.0, -.05)),
    worker=((.03, .08, .0), (.05, .18, .02), ((2.90, -.55, .10), (.7, 0, -1.), (-.05, -1., .35), .15), ON_HIP, (.20, .0), (.12, .2)),
    shirtwaist=((.0, .12, .03), (.02, .20, .07), ON_HIP, CLEAR, (-.1, .15), (-.1, -.1)),
    gown=((-.02, -.12, -.02), (-.03, -.25, -.04), ((3.85, .15, .55), (.7, -.1, -1.), (.10, -.95, .45), .8), CLEAR, (-.1, .0), (-.1, .0)),
    costume=((.0, .14, .02), (.02, .22, -.05), ((2.75, .95, 1.75), (1., -.5, -.6), (-.72, .05, .70), .5), ((3.05, -.55, .10), (.6, 0, -1.), (.02, -1., .30), .6), (-.22, .12), (-.22, -.12)),
    bobbysoxer=((-.03, -.10, .05), (.02, -.18, .12), CLEAR, ((3.95, .05, .10), (.6, .1, -1.), (.35, -.95, .20), .8), (-.1, .1), (-.05, -.1)),
    capri=((-.02, .12, .06), (.0, .20, .08), ((3.15, -.55, .10), (.6, 0, -1.), (.05, -1., .25), .6), ON_HIP, (-.1, .35), (-.05, -.1)))


# And as the spliced ones stand: bent, the head stuck out and aslant, hands like claws.
WILD = dict(
    suit=((.26, .16, .10), (-.16, .10, .26), ((3.15, .55, 1.15), (1., .1, -.8), (-.25, -.80, .60), .22), ((3.35, -.45, .35), (1., .2, -.8), (.05, -1., .30), .15), (.05, .45), (.10, -.25)),
    dinner=((.18, -.22, -.12), (-.12, -.16, -.30), ((3.05, 1.35, 1.35), (1., .2, -.6), (-.35, .30, .90), .30), ((3.30, -.30, .55), (1., .1, -.9), (-.05, -.95, .45), .18), (.20, .10), (.05, .40)),
    rocker=((.34, .10, .08), (-.24, .14, .16), ((3.55, .25, .95), (1., .3, -.8), (-.10, -.85, .55), .16), ((3.45, .35, .85), (1., .3, -.8), (-.15, -.80, .60), .20), (.30, .35), (.25, -.20)),
    sport=((.14, -.26, .16), (-.06, -.10, .34), ((3.50, .05, .75), (1., .2, -.8), (.10, -.85, .55), .30), ((3.00, 1.10, 1.45), (1., .1, -.7), (-.45, -.10, .85), .28), (.15, .05), (.15, .35)),
    worker=((.30, .20, -.08), (-.20, .16, -.22), ((3.40, -.35, .60), (1., .2, -.8), (-.05, -.95, .40), .14), ((3.20, .75, 1.25), (1., .2, -.7), (-.30, -.55, .75), .20), (.25, .05), (.20, .45)),
    shirtwaist=((.24, -.14, .12), (-.12, -.22, .28), ((3.05, 1.05, 1.35), (1., .2, -.7), (-.35, -.20, .90), .26), ((3.85, .10, .50), (.8, .3, -1.), (.15, -.90, .45), .24), (-.05, .30), (.05, -.20)),
    gown=((.16, .20, -.12), (-.08, .30, -.26), ((3.90, .45, .75), (.8, .3, -1.), (.20, -.70, .65), .40), ((3.10, 1.35, 1.40), (1., .2, -.7), (-.30, .20, .90), .34), (-.05, .10), (-.05, .30)),
    costume=((.22, .16, .14), (-.14, .24, .24), ((3.30, .30, 1.00), (1., .2, -.8), (-.15, -.75, .65), .22), ((3.20, .85, 1.25), (1., .2, -.7), (-.30, -.40, .85), .28), (-.15, .22), (-.10, -.18)),
    bobbysoxer=((.12, -.24, -.16), (-.04, -.20, -.36), ((3.80, .20, .60), (.8, .3, -1.), (.20, -.85, .45), .42), ((3.90, .15, .45), (.8, .3, -1.), (.25, -.85, .40), .38), (-.12, .15), (.05, .10)),
    capri=((.30, .18, .08), (-.22, .20, .20), ((3.10, .95, 1.35), (1., .2, -.7), (-.35, -.30, .90), .20), ((3.40, .10, .80), (1., .3, -.8), (-.05, -.85, .50), .22), (.05, .45), (.05, -.15)))


def stance(hands, name, w, how=STANCE):
    """Two moments of one of them standing, between which there is a breath."""
    from scipy.spatial.transform import Rotation

    from director.act_jack import MIRROR, PIVOT, SIDES, Body
    from director.tailor import V, unit
    bend, look, left, right, *feet = how[name]
    body, breath = Body(2), np.array([-1., 1])
    body.trunk(np.zeros((2, 3)), np.array(bend) + breath[:, None] * [-.012, .004, .004])
    for j, parent in ((67, 14), (68, 67)):
        body.hang([j], parent, PIVOT[j], np.tile(np.array(look) / 2, (2, 1)) + breath[:, None] * [.008, .01, 0])
    for k, (sign, collar, upper, fore, palm, thigh) in enumerate(SIDES):
        m = MIRROR if sign < 0 else np.ones(3)
        at, pole, way, much, *palmed = (left, right)[k]
        fingers = unit(V(*way)) * m
        inward = unit(V(*palmed[0]) if palmed else V(-1, 0, .25) if way[1] < -.6 else V(-.75, 0, -.65)) * m
        place = np.tile((V(*at) + (NARROW * V(1, 0, 0) if w else 0)) * m, (2, 1)) + breath[:, None] * V(.015, .02, 0) * m
        poles = np.tile(V(*pole) * m, (2, 1))
        body.reach(k, True, place, poles, np.tile(hands.flat(sign, fingers, inward), (2, 1, 1)))
        hands.open(body, k, np.full(2, much), .15)
        out, ahead = feet[k]
        ankle = np.tile((PIVOT[5] + V(out, 0, ahead)) * m, (2, 1))
        level = Rotation.from_rotvec([0, sign * out * .5, 0]).as_matrix()
        body.reach(k, False, ankle, np.tile(V(.15, .1, 1.) * m, (2, 1)), np.tile(level, (2, 1, 1)))
    return body.keys()
