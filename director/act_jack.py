"""What Jack does between the wreck and the bathysphere, in its cabin, and in the tunnel, on the bones of his one rig: the
crawl, his hands on the lowest steps, the climb with each foot on a tread, the door, the hatch, the lever and the low window
he kneels at, and how he starts when the tail strikes.
Everything is reached for (two bones to a place), so his hands and boots are where the world has something to touch."""

import numpy as np
from scipy.spatial.transform import Rotation

from director.jack_rig import RATE

# Joint pivots of the rest pose. Left; the right is its mirror image.
PIVOT = {11: (0, .04, -.37), 12: (0, 1.77, -.45), 13: (0, 3.49, -.65), 14: (0, 5.19, -.97), 67: (0, 5.59, -.56), 68: (0, 6.29, -.60),
         15: (.45, 4.75, -.75), 16: (2.1, 4.43, -1.1), 18: (3.34, 1.47, -1.30), 20: (3.81, -.53, .35),
         3: (.9, -.05, .08), 4: (1.24, -4.29, -.2), 5: (1.23, -8.49, -1.4)}
PIVOT = {k: np.array(v, float) for k, v in PIVOT.items()}
TOES = np.array([1.5, -9.2, .43])                                       # where a boot bends
SOLE = 9.36                                                             # from the pelvis to the ground under his boots
MIRROR = np.array([-1., 1, 1])
SIDES = ((1, 15, 16, 18, 20, 3), (-1, 41, 42, 44, 46, 7))               # sign, collarbone, upper arm, forearm, palm, thigh

# The swim of src/swim.h, on its own clock. tests/blocking.cpp holds the two against each other.
FROM, UNTIL, LANDS, STROKE, SEA = -.3, 10.6, 5.7, 2.1, -360              # the sea as it stands at the steps, SEA+PILE there
WAY = [(-2.6, (-14, -375, 246)), (0, (-3, -375, 190)), (3., (11, -375, 126)), (LANDS, (37, -361.4, 56)), (8., (54, -350.3, 38)),
       (8.68, (64, -347.8, 22)), (9.22, (64, -342.1, 8)), (9.62, (63.6, -342.1, 1.2)), (10.1, (56.6, -342.1, -1.6)), (11.6, (56.5, -342.1, -2.4))]
STEP, FIRST = .43, 5.92                                                 # seconds from one foot to the other, and his first foothold


def ss(a, b, x):
    u = np.clip((np.asarray(x, float) - a) / (b - a), 0, 1)
    return u * u * (3 - 2 * u)


def unit(v):
    return v / np.linalg.norm(v, axis=-1, keepdims=True)


def dot(a, b):
    return (a * b).sum(-1, keepdims=True)


def way(s):
    s = np.asarray(s, float)
    t, at = np.array([k for k, _ in WAY]), np.array([v for _, v in WAY], float)
    k = np.clip(np.searchsorted(t, s, "right") - 1, 1, len(WAY) - 3)
    d = t[k + 1] - t[k]
    u = np.clip((s - t[k]) / d, 0, 1)[..., None]
    into = (at[k + 1] - at[k - 1]) * (d / (t[k + 1] - t[k - 1]))[..., None]
    out = (at[k + 2] - at[k]) * (d / (t[k + 2] - t[k]))[..., None]
    return at[k] * ((1 + 2 * u) * (1 - u) ** 2) + into * (u * (1 - u) ** 2) + at[k + 1] * (u * u * (3 - 2 * u)) + out * (u * u * (u - 1))


def ahead(s, over=.35):
    d = (way(np.minimum(10.1, s + over)) - way(np.minimum(10., s - over))) * [1, 0, 1]
    return unit(unit(d) + (np.array([-1, 0, -.05]) - unit(d)) * ss(9.55, 10., s)[..., None])


def man(s, water=SEA):
    """Where his pelvis is and how he leans."""
    stands, flat = ss(LANDS - .5, LANDS + .9, s), ahead(s)
    swing = np.sin(2 * np.pi * s / STROKE)
    lean = 1.28 + .04 * swing
    lean = lean + (.34 + (.10 - .34) * ss(8.3, 9.3, s) - lean) * stands
    roll = (.16 * swing * (1 - stands))[:, None]
    up = np.array([0., 1, 0])
    side = unit(np.cross(flat, up))
    y = unit(up * np.cos(lean)[:, None] + flat * np.sin(lean)[:, None] + side * roll)
    z = unit(np.cross(y, side))
    at = way(s)
    lift = ss(LANDS - .35, LANDS + .6, s)
    afloat = water - 1.25 + .25 * np.sin(4 * np.pi * s / STROKE)
    hip = at.copy()
    moving = ss(LANDS + .2, LANDS + .8, s) * ss(10.1, 9.6, s)
    afoot = at[:, 1] + 8.55 + .28 * ss(9.5, 10.1, s) + .22 * moving * np.sin(2 * np.pi * ((s - FIRST) / STEP - .30))
    hip[:, 1] = afloat + (afoot - afloat) * lift
    return hip, np.stack([np.cross(y, z), y, z], 1)                       # rows: his left, up, ahead


class Body:
    """The 69 joints of `n` moments, each as its turn and shift from the rest pose."""

    def __init__(self, n):
        self.R, self.t = np.tile(np.eye(3), (n, 69, 1, 1)), np.zeros((n, 69, 3))
        self.n = n

    def set(self, joints, R, rest, at):
        for j in joints:
            self.R[:, j], self.t[:, j] = R, at - np.einsum("nij,j->ni", R, rest)

    def at(self, joint, rest):
        return np.einsum("nij,j->ni", self.R[:, joint], np.asarray(rest, float)) + self.t[:, joint]

    def hang(self, joints, parent, rest, turn=None):
        """`joints` on the pivot `rest` of their parent, turned against it by rotation vectors."""
        R = self.R[:, parent] if turn is None else self.R[:, parent] @ Rotation.from_rotvec(turn).as_matrix()
        self.set(joints, R, rest, self.at(parent, rest))

    def trunk(self, shift, bend):
        """`bend`: forwards about X, turned about Y, sideways about Z, all of it, shared by three joints."""
        self.t[:, [0, 1, 2]] = shift[:, None]
        for j, parent in ((11, 0), (12, 11), (13, 12)):
            self.hang([j], parent, PIVOT[j], bend / 3)
        for j, parent in ((14, 13), (67, 14), (68, 67)):
            self.hang([j], parent, PIVOT[j])

    def reach(self, side, arm, target, pole, hand=None):
        """Two bones to a place, the joint between them towards `pole`. Returns how far it falls short."""
        sign, collar, upper, fore, palm, thigh = SIDES[side]
        m = MIRROR if sign < 0 else np.ones(3)
        if arm:
            chain, rests = (range(upper, upper + 2), range(fore, fore + 2), range(palm, palm + 21)), [PIVOT[k] * m for k in (16, 18, 20)]
            socket = PIVOT[15] * m
            shrug = np.einsum("nji,nj->ni", self.R[:, 13], unit(target - self.at(13, rests[0])))        # as the arm rises the shoulder goes with it
            high, out = np.clip(shrug[:, 1] + .35, 0, 1.3) * .42, np.clip(shrug[:, 2], -.5, 1) * .30
            self.hang([collar], 13, socket, np.stack([0 * high, -sign * out, sign * high], 1))
            root = self.at(collar, rests[0])
        else:
            chain, rests = ([thigh], [thigh + 1], [thigh + 2, thigh + 3]), [PIVOT[k] * m for k in (3, 4, 5)]
            root = self.at(0, rests[0])
        a, b = (np.linalg.norm(rests[k + 1] - rests[k]) for k in (0, 1))
        line = target - root
        far = np.linalg.norm(line, axis=1, keepdims=True)
        line, d = line / far, np.clip(far, .3 * (a + b), .995 * (a + b))
        along = (a * a - b * b + d * d) / (2 * d)
        pole = unit(pole - line * dot(pole, line))
        joint = root + line * along + pole * np.sqrt(np.maximum(0, a * a - along ** 2))
        end = root + line * d

        def frame(u, v):
            u, h = unit(u), unit(np.cross(u, v))
            return np.stack([u, h, np.cross(u, h)], -1)

        u0, v0 = rests[1] - rests[0], rests[2] - rests[1]
        u, v = joint - root, end - joint
        first = frame(u, v) @ np.linalg.inv(frame(u0, v0))
        second = frame(v, np.cross(np.cross(u, v), v)) @ np.linalg.inv(frame(v0, np.cross(np.cross(u0, v0), v0)))
        self.set(chain[0], first, rests[0], root)
        self.set(chain[1], second, rests[1], joint)
        last = second if hand is None else hand
        self.set(chain[2], last, rests[2], end)
        if hand is not None and arm:                                      # half of the wrist's turn is in the forearm
            half = Rotation.from_matrix(second).inv() * Rotation.from_matrix(hand)
            twist = half.as_rotvec()
            axis = unit(v0)
            twist = (twist @ axis)[:, None] * axis * .5
            self.set([fore + 1], second @ Rotation.from_rotvec(twist).as_matrix(), rests[1], joint)
        return (far - d)[:, 0]

    def keys(self):
        q = Rotation.from_matrix(self.R.reshape(-1, 3, 3)).as_quat().reshape(self.n, 69, 4)[..., [3, 0, 1, 2]]
        for k in range(1, self.n):
            q[k] *= np.where((q[k] * q[k - 1]).sum(-1, keepdims=True) < 0, -1, 1)
        return q, self.t


class Hand:
    """His left palm in the rest pose: which way the fingers and the palm look, and the hinge of each finger joint, found in
    the clips that came with him. The right hand is its mirror image."""

    def __init__(self, rig):
        q, t = rig.clips["recovery"]
        q, t = q[::8], t[::8]
        turn = lambda j: Rotation.from_quat(q[:, j][:, [1, 2, 3, 0]])
        middle = lambda j: np.average(rig.p, axis=0, weights=(rig.w * (rig.j == j)).sum(1))
        self.hinge = []
        for first in (21, 25, 29, 33, 37):                                # thumb, then index to little finger
            for j in range(first + 1, first + 4):
                v = (turn(j - 1).inv() * turn(j)).as_rotvec()
                axis = unit(v[np.linalg.norm(v, axis=1).argmax()])        # towards the palm
                pin = np.linalg.lstsq((turn(j).as_matrix() - turn(j - 1).as_matrix()).reshape(-1, 3), (t[:, j - 1] - t[:, j]).ravel(), rcond=1e-2)[0]
                near = (middle(j) + middle(j - 1)) / 2
                self.hinge.append((j, pin + axis * dot(near - pin, axis), axis, first == 21))
        self.fingers = unit(middle(33) + middle(29) - 2 * PIVOT[20])
        across = middle(25) - middle(37)
        self.palm = unit(np.cross(self.fingers, across))
        self.palm = self.palm * -np.sign(self.palm[0])
        body = Body(1)
        self.open(body, 0, np.ones(1))
        at = rig.skin(body.keys()[0][0], body.t[0])[0][np.isin(rig.j[np.arange(len(rig.p)), rig.w.argmax(1)], (20, *range(25, 41)))] - PIVOT[20]
        self.thick, self.long = np.quantile(at @ self.palm, .97), (at @ self.fingers).max()

    def flat(self, sign, fingers, palm):
        """The turn that brings the fingers and the palm of this hand to look that way."""
        m = MIRROR if sign < 0 else np.ones(3)
        f, n = self.fingers * m, self.palm * m
        palm = unit(palm - fingers * dot(palm, fingers))
        n = unit(n - f * dot(n, f))
        return np.stack([fingers, palm, np.cross(fingers, palm)], -1) @ np.stack([f, n, np.cross(f, n)])

    def open(self, body, side, much, curl=0.):
        """Stretch the fingers, or curl them a little."""
        sign, palm = SIDES[side][0], SIDES[side][4]
        m = MIRROR if sign < 0 else np.ones(3)
        across = np.cross(self.fingers, self.palm)                        # away from the thumb, which is laid beside the palm
        body.hang([palm + 1], palm, (PIVOT[20] - .3 * across + .15 * self.palm) * m, (-.65 * much)[:, None] * self.fingers * m * sign)
        for j, pin, axis, thumb in self.hinge:
            a = axis * m * (1 if sign > 0 else -1)                        # a mirrored turn goes the other way about
            body.hang([j - 20 + palm], j - 21 + palm, pin * m, (-(.12 if thumb else .17) * much + (.1 if thumb else .3) * curl)[:, None] * a)


def cyclic(phase, points):
    """A smooth closed path through (phase, x, y, z)."""
    p = np.array(points, float)
    from scipy.interpolate import CubicSpline
    return CubicSpline(np.r_[p[:, 0], p[0, 0] + 1], np.vstack([p[:, 1:], p[:1, 1:]]), bc_type="periodic")((phase - p[0, 0]) % 1 + p[0, 0])


# The hand in the crawl from its shoulder: ahead, up from the water's plane, outwards.
CRAWL = [(0, 5.5, .2, -1.0), (.12, 5.5, -1.3, -.9), (.27, 3.7, -3.7, -.4), (.40, .7, -4.7, -.9), (.53, -2.6, -4.1, -.3),
         (.63, -4.2, -1.8, .7), (.74, -1.7, .7, 2.6), (.85, 2.8, 2.3, .9), (.93, 4.8, 1.6, -.5)]


def blend(a, b, w):
    return a + (b - a) * np.asarray(w)[:, None]


def footfalls():
    """(side, down, up, place on the way). The last two leave him standing before the door."""
    falls = [[1 - k % 2, FIRST + STEP * k, FIRST + STEP * (k + 1.22), FIRST + STEP * k + .27] for k in range(9)]
    return falls + [[0, FIRST + STEP * 9, 99, 10.2], [1, FIRST + STEP * 9.85, 99, 10.2]]


def travel(ground, hands):
    """Swim, steps and door. `ground(points)` is the height of the stone under each."""
    s = np.arange(FROM, UNTIL + .5 / RATE, 1 / RATE)
    hip, axes = man(s)
    flat = ahead(s)
    side = unit(np.cross(flat, [0., 1, 0]))
    up = np.tile([0., 1, 0], (len(s), 1))
    to = lambda p: np.einsum("nij,nj->ni", axes, p - hip)                  # a place in the world, from his pelvis
    turn = lambda d: np.einsum("nij,nj->ni", axes, d)
    stands = ss(LANDS - .5, LANDS + .9, s)
    walk = 2 * np.pi * (s - FIRST) / (2 * STEP)
    moving = ss(LANDS + .2, LANDS + .8, s) * ss(10.1, 9.6, s)
    stroke = 2 * np.pi * s / STROKE
    body = Body(len(s))
    body.trunk(np.zeros((len(s), 3)), np.stack([-.42 * (1 - stands) + .10 * stands * ss(9.8, 9.2, s), .30 * (1 - stands) * np.sin(stroke + .4) + .16 * moving * np.sin(walk)
                                                + .22 * ss(9.7, 10.1, s), .05 * moving * np.cos(walk)], 1))
    short = {}
    for k, (sign, collar, upper, fore, palm, thigh) in enumerate(SIDES):
        out = -side * sign                                                # his left is against `side`
        shoulder = hip + np.einsum("nji,nj->ni", axes, body.at(13, PIVOT[16] * (MIRROR if sign < 0 else 1)))
        phase = s / STROKE + (.5 if k == 0 else 0)
        c = cyclic(phase, CRAWL)
        target = shoulder + flat * c[:, :1] + up * c[:, 1:2] + out * c[:, 2:]
        pole = out * 1.0 + up * (.9 + 1.5 * (np.abs((phase % 1) - .76) < .16)[:, None]) - flat * .3
        # Hands on the lowest steps, then arms that swing against the legs, then the right one on the door.
        grips, lets = (5.54, 5.80) if k == 0 else (5.62, 5.88)
        on, across = square(np.array([6.])), np.cross(square(np.array([6.])), up[0]) * -sign
        hold = tread(ground, way(np.array([6.03 + .06 * k]))[0] + across * 1.25, on, .8, hands.long + .1)
        hold[1] += hands.thick
        target = blend(target, np.tile(hold, (len(s), 1)), ss(grips - .32, grips, s))
        beat = np.sin(walk + (0 if k == 0 else np.pi))[:, None]            # the left arm goes with the right leg
        free = shoulder + flat * (1.3 + 1.9 * beat) + up * (-4.1 + .75 * beat) + out * (.55 - .45 * beat)
        rest = shoulder + flat * .75 - up * 5.05 + out * .55
        free = blend(rest, free, moving)
        target = blend(target, free, ss(lets, lets + .34, s))
        pole = blend(pole, out * .8 - flat - up * .3, ss(5.4, 6.2, s))
        if k == 1:
            door = np.array([50.2, -342.1 + 13.6, -2.0])
            press = ss(9.72, 10.12, s)
            target = blend(target, np.tile(door + [hands.thick + .5, 0, 0], (len(s), 1)), press)
            pole = blend(pole, -up + out * .7, press)
        short[palm] = body.reach(k, True, to(target), turn(pole))
        flatten = ss(grips - .3, grips, s) * ss(lets + .25, lets, s)
        hand = Rotation.from_matrix(body.R[:, fore]) * Rotation.from_rotvec(np.stack([.18 * (1 - stands) * np.sin(2 * np.pi * phase + 2.2), 0 * s, 0 * s], 1))
        # The palm and not the fingertips on the stone, and at the door.
        lies = [(flatten, on, -up[0])] + ([(ss(9.76, 10.1, s), unit(np.array([0, 1, -.3])), np.array([-1., 0, 0]))] if k == 1 else [])
        for w, fingers, normal in lies:
            goal = Rotation.from_matrix(axes @ hands.flat(sign, fingers, normal))
            hand = hand * Rotation.from_rotvec((hand.inv() * goal).as_rotvec() * w[:, None])
        short[palm] = body.reach(k, True, to(target), turn(pole), hand.as_matrix())
        hands.open(body, k, np.maximum(1 - stands, np.maximum.reduce([w for w, _, _ in lies])), stands * (1 - lies[-1][0]) * (1 - flatten) * .5)
        # Legs: a flutter kick from the hip, then the footfalls.
        kick = np.sin(3 * stroke + (0 if k == 0 else np.pi))
        knee = .28 + .22 * np.sin(3 * stroke + (0 if k == 0 else np.pi) - 1.1)
        m = MIRROR if sign < 0 else np.ones(3)
        swim = Rotation.from_rotvec(np.stack([.12 - .22 * kick, 0 * s, sign * (.05 + 0 * s)], 1)).as_matrix()
        thighs = PIVOT[4] * m - PIVOT[3] * m
        shin = PIVOT[5] * m - PIVOT[4] * m
        kneeAt = PIVOT[3] * m + np.einsum("nij,j->ni", swim, thighs)
        lower = swim @ Rotation.from_rotvec(np.stack([knee, 0 * s, 0 * s], 1)).as_matrix()
        kicked = kneeAt + np.einsum("nij,j->ni", lower, shin)
        foot, level, facing = plant(k, s, ground)
        ankle = blend(kicked, to(foot), ss(FIRST - .45, FIRST, s) if k == 1 else ss(FIRST - .2, FIRST + STEP, s))
        boot = np.einsum("nij,njk->nik", axes, np.stack([np.cross(up, facing), up, facing], -1))  # flat on the ground, whatever he leans
        boot = boot @ Rotation.from_rotvec(np.stack([level, 0 * s, 0 * s], 1)).as_matrix()
        pointed = lower @ Rotation.from_rotvec(np.stack([.75 + 0 * s, 0 * s, 0 * s], 1)).as_matrix()
        w = ss(FIRST - .35, FIRST - .02, s) if k == 1 else ss(FIRST - .1, FIRST + STEP - .05, s)
        mixed = Rotation.from_matrix(pointed) * Rotation.from_rotvec((Rotation.from_matrix(pointed).inv() * Rotation.from_matrix(boot)).as_rotvec() * w[:, None])
        short[thigh] = body.reach(k, False, ankle, np.tile([.12 * sign, .1, 1.], (len(s), 1)), mixed.as_matrix())
    return s, body, short


def square(place):
    """Which way a boot or a hand is set down there: straight up the first flight, whichever way he comes to it."""
    return np.array([.5 ** .5, 0, -.5 ** .5]) if place[0] < 7.7 else ahead(place)[0]


def tread(ground, p, f, back, front):
    """The nearest place along `f` where the stone is level from `back` to `front` of it: the steps are half as deep as his
    boot is long, so the ball of it stands there with the toe at the next one, and his heel is over the air."""
    reach = np.arange(back, front, .1)
    for d in sorted(np.arange(-1.5, 1.55, .05), key=abs):
        h = ground(p + f * (reach + d)[:, None])
        if np.ptp(h) < .15 and h.min() > -399:
            return np.array([p[0] + f[0] * d, h.max(), p[2] + f[2] * d])
    raise ValueError("No step for him")


def plant(side, s, ground):
    """Where one ankle is in the world, how far the boot tips, and where it points."""
    here = []
    for _, down, lift, place in (f for f in footfalls() if f[0] == side):
        p, f = way(np.array([place]))[0], square(np.array([place]))
        o = np.array([f[2], 0, -f[0]]) * (1 if side == 0 else -1)
        ankle = tread(ground, p + o * (1.0 if lift < 90 else 1.15) - f * .1, f, 1.75, 3.05)
        ankle[1] += SOLE - 8.49
        here.append((down, lift, ankle, f))
    return swing(here, s)


def swing(here, s):
    """One foot through its places: when it comes down and leaves, the ankle there, and which way the boot points."""
    at, tip, facing = np.empty((len(s), 3)), np.zeros(len(s)), np.empty((len(s), 3))
    at[:], facing[:] = here[0][2], here[0][3]
    for (_, lift, a, f), (down, _, b, g) in zip(here, here[1:]):
        u = np.clip((s - lift) / (down - lift), 0, 1)
        on = s >= lift
        e = ss(0, 1, u)[:, None]
        path = a + (b - a) * e
        path[:, 1] = a[1] + (b[1] - a[1]) * (ss(0, .72, u) if b[1] > a[1] - .5 else ss(.40, 1, u)) + 1.1 * np.sin(np.pi * u) ** 2
        at[on], facing[on] = path[on], unit(f + (g - f) * e)[on]
        tip[on] = (.55 * np.sin(np.pi * np.clip(u * 1.9, 0, 1)) - .22 * np.sin(np.pi * np.clip((u - .45) / .55, 0, 1)))[on]
    return at, tip, facing


def stand(hands, strike=2.3, passes=5.2, seconds=10.6):
    """In the tunnel: he waits, the tail strikes and he ducks behind his arm, and further on he stands and looks."""
    t = np.arange(0, seconds + .5 / RATE, 1 / RATE)
    n, o = len(t), np.zeros(int(round(seconds * RATE)) + 1)
    breath = np.sin(2 * np.pi * t / 3.6)
    sway = .28 * np.sin(2 * np.pi * t / 7.3 + .5)
    start = ss(strike + .08, strike + .34, t) * ss(strike + 2.0, strike + 1.05, t)
    shield = ss(strike + .12, strike + .40, t) * ss(strike + 1.45, strike + .80, t)
    shake = start * .10 * np.sin(2 * np.pi * 5.1 * (t - strike)) * np.exp(-2.2 * np.maximum(0, t - strike - .1))
    body = Body(n)
    hip = np.stack([sway + shake, -.12 - 1.15 * start + .5 * shake, -.55 * start], 1)
    body.trunk(hip, np.stack([.05 + .015 * breath + .34 * start, .05 * np.sin(2 * np.pi * t / 6.1) - .22 * start, -.045 * sway], 1))
    short = {}
    for k, (sign, collar, upper, fore, palm, thigh) in enumerate(SIDES):
        m = MIRROR if sign < 0 else np.ones(3)
        shoulder = body.at(13, PIVOT[16] * m)
        hang = np.stack([sign * (.62 + .03 * breath), -5.45 + .05 * breath, .95 + .15 * np.sin(2 * np.pi * t / 4.7 + sign)], 1)
        up = np.stack([sign * -.1 + o, 2.2 + o, 3.7 + o], 1) if k == 1 else np.stack([sign * 2.3 + o, -3.3 + o, 2.6 + o], 1)
        target = shoulder + blend(hang, up, shield if k == 1 else start)
        pole = blend(np.tile([sign * .5, -.2, -1.], (n, 1)), np.tile([sign * 1., -.9, .1], (n, 1)), start)
        body.reach(k, True, target, pole)
        hand = body.R[:, fore] @ Rotation.from_rotvec(np.stack([-.55 * (shield if k == 1 else start), o, o], 1)).as_matrix()
        short[palm] = body.reach(k, True, target, pole, hand)
        hands.open(body, k, shield if k == 1 else .6 * start, .45 * (1 - (shield if k == 1 else start)))
        ankle = np.tile([sign * 1.45, -8.36, -1.35 + .35 * sign], (n, 1))
        boot = np.tile(Rotation.from_rotvec([0, sign * .22, 0]).as_matrix(), (n, 1, 1))
        short[thigh] = body.reach(k, False, ankle, np.tile([.25 * sign, 0, 1.], (n, 1)), boot)
    return t, body, short


# In the cabin, in the room of director/cabin.hpp and in decimetres: +Z goes in, the hatch is at 0, the floor at 0 and the
# gangway before it 2.7 up. He steps on the sill between them. (left or right foot, down, up, ankle x y z, its heading)
# The clip is kept from MIDDLE, so that its numbers fit.
MIDDLE = np.array([0, 0, 5.])
FALLS = [(1, -.68, -.16, -1., 2.7, -27, 0), (0, -.25, .27, 1., 2.7, -20.5, 0), (1, .18, .70, -1., 2.7, -13.5, 0), (0, .61, 1.13, 1., 2.7, -7.2, 0), (1, 1.05, 1.58, -1., 1.2, -.6, 0),
         (0, 1.50, 2.02, 1., 0, 6.6, 0), (1, 1.93, 2.45, -1., 0, 13.4, 0), (0, 2.36, 2.80, 1., 0, 19.4, 0), (1, 2.80, 4.08, -.4, 0, 24.8, -.15),
         (0, 3.12, 3.72, 1.9, 0, 25.0, .15), (0, 4.08, 4.50, .9, 0, 20.8, 2.2), (1, 4.48, 4.96, 1.2, 0, 17.4, 2.9), (0, 4.90, 99, -1.2, 0, None, np.pi),
         (1, 5.38, 99, 1.4, 0, None, np.pi)]
WINDOW = np.array([0, 11.5, 12.5])                                      # Room::EYE: where the ride is seen from
PIVOT_OF_LEVER, LEVER, PULL = np.array([1.1, 11.5, 32.5]), 4.93, (3.10, 3.52, .10, .52)     # Room::lever is the same


def keyed(t, *keys):
    """A smooth track through (time, value ...), without overshoot."""
    from scipy.interpolate import PchipInterpolator
    k = np.array(keys, float)
    return PchipInterpolator(k[:, 0], k[:, 1:] if k.shape[1] > 2 else k[:, 1])(np.clip(t, k[0, 0], k[-1, 0]))


def board(hands, seconds=13.6):
    """Into the bathysphere. Here his eyes lead, for the picture hangs on them, and the rest of him is put under them."""
    from scipy.ndimage import gaussian_filter1d
    t = np.arange(0, seconds + .5 / RATE, 1 / RATE)
    n, o = len(t), np.zeros(int(round(seconds * RATE)) + 1)
    col = lambda *v: np.stack([np.broadcast_to(x, (n,)) for x in v], 1)
    up = col(0, 1, 0)
    spin = lambda axis, a: Rotation.from_rotvec(np.outer(a, axis)).as_matrix()
    # Over the gangway his eyes are between his feet; then the lever, about, and to the window.
    walk = [f for f in FALLS if -.5 < f[1] < 3]
    path = [(b[1], (a[3] + b[3]) / 2, (a[5] + b[5]) / 2 + 1.9) for a, b in zip(walk, walk[1:])]
    path = [(-.25, 0, path[0][2] - 6.6)] + path + [(3.05, .8, 26.6), (3.5, .8, 26.3), (3.9, .8, 24.8), (4.5, .5, 18.8), (5.0, .1, 15.6), (5.7, 0, 12.9), (6.3, *WINDOW[[0, 2]])]
    flat = keyed(t, *path)
    beat = np.pi * keyed(t, *[(f[1], k) for k, f in enumerate(walk)], (3.12, len(walk)))         # half a turn for each step
    going = ss(3.1, 2.7, t)
    level = 2.7 - 1.5 * ss(.72, 1.12, t) - 1.2 * ss(1.22, 1.62, t)       # what he stands on
    duck = ss(.24, .80, t) * ss(1.95, 1.42, t)                            # the way in is no higher than he is
    kneel = ss(5.05, 6.1, t)
    lower = .36 - .20 * ss(2.8, 3.1, t) + .16 * ss(3.6, 4.1, t) + 2.45 * duck
    high = level + SOLE + 7.31 - lower - .22 * going * np.cos(2 * beat)
    eye = col(flat[:, 0] + .22 * going * np.cos(beat), high + (WINDOW[1] - high) * kneel, flat[:, 1] + 1.0 * duck)
    eye = gaussian_filter1d(eye, .05 * RATE, axis=0, mode="nearest")
    glance = ss(9.6, 10.5, t) * ss(13.1, 12.2, t)                         # at his own hands, while there is nothing outside
    # Which way his hips and his face are, and how he bends.
    hips, face = np.pi * ss(3.72, 4.95, t), np.pi * ss(3.60, 4.72, t)
    pitch = keyed(t, (0, -.22), (.22, -.40), (.60, -1.20), (1.04, -1.28), (1.52, -.30), (1.85, -.13), (2.4, -.09), (3.10, -.06), (3.50, -.22), (3.75, -.24), (4.35, -.10), (4.62, -.16), (4.94, -1.12), (5.16, -1.08), (5.62, -.12), (6.2, 0)) - 1.16 * glance
    nod = spin([0, 1, 0], face) @ spin([1, 0, 0], -pitch) - spin([0, 1, 0], face)
    eye = eye + np.einsum("nij,j->ni", nod, [0, 1.02, 1.10]) + glance[:, None] * [0, .7, 1.4]    # his eyes go down with his brow, not the body up to them
    breath = np.sin(2 * np.pi * t / 3.9)
    bend = .10 * going + .52 * duck + .16 * ss(3.05, 3.5, t) * ss(4.0, 3.6, t) + .20 * kneel + .10 * glance + .012 * breath
    M = spin([0, 1, 0], hips)
    body = Body(n)
    body.trunk(np.zeros((n, 3)), np.stack([bend, .10 * going * np.sin(beat) + .30 * ss(2.65, 3.0, t) * ss(3.8, 3.5, t), .02 * going * np.cos(beat)], 1))
    look = np.swapaxes(M, 1, 2) @ spin([0, 1, 0], face) @ spin([1, 0, 0], -pitch) @ spin([0, 0, 1], .012 * going * np.cos(beat))
    chest = Rotation.from_matrix(body.R[:, 14])
    half = (chest * Rotation.from_rotvec(.5 * (chest.inv() * Rotation.from_matrix(look)).as_rotvec())).as_matrix()
    body.set([67], half, PIVOT[67], body.at(14, PIVOT[67]))              # the neck shares the turn, as in Rig::turn
    body.set([68], look, PIVOT[68], body.at(67, PIVOT[68]))
    hip = eye - np.einsum("nij,nj->ni", M, body.at(68, [0, 7.31, .5]))
    to = lambda p: np.einsum("nji,nj->ni", M, p - hip)
    out_of = lambda p: np.einsum("nij,nj->ni", M, p) + hip
    turn = lambda d: np.einsum("nji,nj->ni", M, d)
    ahead, left = M[:, :, 2], M[:, :, 0]
    # On his left knee, with that boot on its ball, and the right one before him.
    thigh, shin = (np.linalg.norm(PIVOT[k + 1] - PIVOT[k]) for k in (3, 4))
    socket, tuck, ball = out_of(body.at(0, PIVOT[3]))[-1], .95, TOES[2] - PIVOT[5][2]
    lift = ball * np.sin(tuck) + (SOLE - 8.49) * np.cos(tuck)
    knee = socket[2] - np.sqrt(thigh ** 2 - (socket[1] - .62) ** 2)
    behind = knee + np.sqrt(shin ** 2 - (lift - .62) ** 2) - (ball * np.cos(tuck) - (SOLE - 8.49) * np.sin(tuck)) + ball
    short, knees = {}, []
    for k, (sign, collar, upper, fore, palm, hipped) in enumerate(SIDES):
        here = [(down, off, np.array([x, y + SOLE - 8.49, (behind if k == 0 else socket[2] - 4.1) if z is None else z]), np.array([np.sin(a), 0, np.cos(a)]))
                for side, down, off, x, y, z, a in FALLS if side == k]
        ankle, tip, facing = swing(here, t)
        # Before a boot leaves the ground its heel does, with the toes still on it, and the leg behind him is as long as it need be.
        rolls = sum(.75 * ss(off - .34, off, t) * ss(off + .20, off, t) for _, off, _, _ in here) + (tuck * ss(4.95, 5.9, t) if k == 0 else 0)
        ankle = ankle + facing * (ball - ball * np.cos(rolls) + (SOLE - 8.49) * np.sin(rolls))[:, None] + up * (ball * np.sin(rolls) + (SOLE - 8.49) * (np.cos(rolls) - 1))[:, None]
        tip = tip + rolls
        boot = np.swapaxes(M, 1, 2) @ np.stack([np.cross(up, facing), up, facing], -1) @ spin([1, 0, 0], tip)
        pole = blend(facing, ahead, ss(4.9, 5.4, t)) + left * (.12 * sign) + up * .1
        short[hipped] = body.reach(k, False, to(ankle), turn(pole), boot)
        m = MIRROR if sign < 0 else np.ones(3)
        body.hang([hipped + 3], hipped + 2, TOES * m, np.outer(-np.clip(tip, 0, .95), [1, 0, 0]))
        knees.append((out_of(body.at(hipped, PIVOT[3] * m)), out_of(body.at(hipped, PIVOT[4] * m))))
    gone = PULL[2] + (PULL[3] - PULL[2]) * ss(PULL[0], PULL[1], t)
    knob = PIVOT_OF_LEVER + col(.1, LEVER * np.cos(gone), -LEVER * np.sin(gone))
    for k, (sign, collar, upper, fore, palm, hipped) in enumerate(SIDES):
        m, out = MIRROR if sign < 0 else np.ones(3), left * sign
        shoulder = out_of(body.at(13, PIVOT[16] * m))
        swings = np.sin(beat + (0 if k == 1 else np.pi))[:, None] * going[:, None]
        hang = shoulder + ahead * (1.0 + 1.6 * swings) + up * (-4.75 + .55 * swings) + out * (.50 - .3 * swings)
        # Each hand lies on something: where its middle is, which way the fingers go, and which way the palm looks.
        (root, joint), rests = knees[k], []
        along = unit(joint - root)
        if k == 1:
            grip = ss(2.72, 3.05, t) * ss(3.86, 3.60, t)
            f = unit(col(.10, .55, .85))
            rests.append((grip, knob, f, unit(col(0, -.85, .55)), .45, 3.0))
            f, p = unit(ahead * .80 - up * .55 - out * .15), unit(-up * .85 - ahead * .45)
            # Once he turns it over and looks at it.
            shows = (ss(10.5, 11.1, t) * ss(12.3, 11.7, t))[:, None]
            f, p = unit(blend(f, unit(ahead * .75 + up * .35 - out * .55), shows[:, 0])), unit(blend(p, unit(-ahead * .55 + up * .62 - out * .35), shows[:, 0]))
            rests.append((ss(5.5, 6.4, t), joint + up * .30 - ahead * .15 + (up * 1.5 - ahead * .7) * shows, f, p, .45 * (1 - shows[:, 0]), .55 + .5 * shows[:, 0] * np.sin(2 * np.pi * 1.1 * t) ** 2))
        else:
            front = unit(np.cross(left, along))
            front = front * np.sign((front * ahead).sum(1, keepdims=True))
            rests.append((ss(5.4, 6.3, t), root + along * 2.7, unit(along * .8 - out * .55), -front, .72, .45))
        target, turned, curl = hang, None, .5 + 0 * t
        pole = -ahead + out * .55 - up * .25
        for w, middle, f, p, thick, close in rests:
            wrist = middle - f * .85 - p * (hands.thick + np.broadcast_to(thick, (n,)))[:, None]
            target, curl = blend(target, wrist, w), curl + (close - curl) * w
            pole = blend(pole, out * .8 - up * .8 - ahead * .35, w)
        body.reach(k, True, to(target), turn(pole))
        hand = Rotation.from_matrix(body.R[:, fore])
        for w, _, f, p, _, _ in rests:
            goal = Rotation.from_matrix(np.swapaxes(M, 1, 2) @ np.stack([hands.flat(sign, a, b) for a, b in zip(f, p)]))
            hand = hand * Rotation.from_rotvec((hand.inv() * goal).as_rotvec() * w[:, None])
        short[palm] = body.reach(k, True, to(target), turn(pole), hand.as_matrix())
        hands.open(body, k, 0 * t, curl)
    body.t = np.einsum("nij,nkj->nki", M, body.t) + (hip - MIDDLE)[:, None]
    body.R = M[:, None] @ body.R
    return t, body, short


def stone(path):
    """The height of the lighthouse steps and of our landing under given places."""
    with open(path) as f:
        f.readline()
        tri = np.loadtxt(f)[:, 1:].reshape(-1, 3, 3)
    keep = (tri[..., 1].max(1) < -335) & (tri[..., 0].max(1) > 20) & (tri[..., 0].min(1) < 80)
    a, e, f = tri[keep, 0], tri[keep, 1] - tri[keep, 0], tri[keep, 2] - tri[keep, 0]
    det = e[:, 0] * f[:, 2] - e[:, 2] * f[:, 0]
    good = abs(det) > 1e-9
    a, e, f, det = a[good], e[good], f[good], det[good]

    def ground(points):
        out = []
        for x, y, z in np.atleast_2d(points):
            dx, dz = x - a[:, 0], z - a[:, 2]
            u, v = (dx * f[:, 2] - dz * f[:, 0]) / det, (e[:, 0] * dz - e[:, 2] * dx) / det
            h = (a[:, 1] + u * e[:, 1] + v * f[:, 1])[(u >= 0) & (v >= 0) & (u + v <= 1)]
            h = h[(h < y + 4.5) & (h > y - 9)]
            top = h.max() if len(h) else -400
            if 43.65 < x < 72.65 and -15.6 < z < 10.4:                     # the slab laid over it in src/model.h
                top = max(top, -342.)
            out.append(top)
        return np.array(out)
    return ground


def act(rig, coast):
    ground, hands = stone(coast), Hand(rig)
    _, body, short = travel(ground, hands)
    rig.clips["travel"] = body.keys()
    _, body, more = stand(hands)
    rig.clips["stand"] = body.keys()
    _, body, cabin = board(hands)
    rig.clips["board"] = body.keys()
    return short, more, cabin
