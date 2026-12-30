"""The hands of the people in wardrobe.py: "Rigged hand" by Elena FF, CC BY-SA 4.0 (MODEL-02 in docs/ASSET_REGISTER.md).

    python3 -m director.hands rigged_hand.glb        writes local-assets/hand.bin and assets/hand.bin.xz

What comes out keeps that licence, and so it has a file of its own. The model is a woman's hand and has the bones that Jack's
rig has. For her it is made slimmer and for a man longer, broader and thicker; then it is turned at each joint until it points
as Jack's hand does at rest, and set at the end of the arm. Its joints stay where its own are: src/wardrobe.h bends the fingers
there. Of its skin the light and dark are kept, for each of them has a colour of their own."""

import io
import json
import lzma
import struct
import sys
from pathlib import Path

import numpy as np
from scipy.interpolate import LinearNDInterpolator, NearestNDInterpolator
from scipy.ndimage import distance_transform_edt, gaussian_filter, label, minimum_filter
from scipy.sparse import coo_matrix, diags
from scipy.spatial.transform import Rotation

from director.jack_rig import JOINTS
from director.tailor import ARM_WAY, NARROW, V, ss, unit

FINGERS = dict(thumb=21, index=25, middle=29, ring=33, pinky=37)             # the first of the four bones each has in the rig
PARTS = ("base", "01", "02", "03")
WRIST_AT = V(-.012, .262, .06)                                               # where the wrist of the model bends
SIZE = dict(f=(1.353, 1.17, 1.31), m=(1.47, 1.40, 1.66))                         # from the model to the rig: along the hand, across the palm, and how thick the fingers are
PLACE, TEXELS = 5000, 1024                                                   # steps in a decimetre; the side of the map of the skin


class Model:
    """What is needed of the GLB: a mesh on bones as they were bound, and the picture of its skin."""

    def __init__(self, path):
        data = Path(path).read_bytes()
        n = struct.unpack_from("<I", data, 12)[0]
        self.g, self.data = json.loads(data[20:20 + n]), data[28 + n:]
        prim, skin = self.g["meshes"][0]["primitives"][0], self.g["skins"][0]
        a = prim["attributes"]
        self.p, self.uv = self.read(a["POSITION"]).astype(float), self.read(a["TEXCOORD_0"]).astype(float)
        self.f = self.read(prim["indices"]).reshape(-1, 3).astype(int)
        names = [self.g["nodes"][j]["name"].rsplit("_", 1)[0].replace(".R", "") for j in skin["joints"]]
        self.bone = {k: i for i, k in enumerate(names)}
        self.w = np.zeros((len(self.p), len(names)))
        np.add.at(self.w, (np.arange(len(self.p))[:, None], self.read(a["JOINTS_0"]).astype(int)), self.read(a["WEIGHTS_0"]))
        self.unbind = self.read(skin["inverseBindMatrices"]).reshape(-1, 4, 4).transpose(0, 2, 1).astype(float)
        # Its weights end abruptly in the palm: they are evened out over the skin, in which the same place can come twice.
        _, one, self.same = np.unique(self.p.round(5), axis=0, return_index=True, return_inverse=True)
        self.same = self.same.ravel()
        e = self.same[np.concatenate([self.f[:, [0, 1]], self.f[:, [1, 2]], self.f[:, [2, 0]]])]
        net = coo_matrix((np.ones(2 * len(e)), (np.r_[e[:, 0], e[:, 1]], np.r_[e[:, 1], e[:, 0]])), (len(one),) * 2).tocsr().sign()
        net = diags(1 / np.asarray(net.sum(1)).ravel()) @ net
        w = self.w[one]
        for _ in range(12):
            w = .5 * w + .5 * (net @ w)
        self.w = w[self.same]

    def read(self, i):
        a = self.g["accessors"][i]
        v = self.g["bufferViews"][a["bufferView"]]
        kind = np.dtype({5121: "u1", 5123: "<u2", 5125: "<u4", 5126: "<f4"}[a["componentType"]])
        wide = dict(SCALAR=1, VEC2=2, VEC3=3, VEC4=4, MAT4=16)[a["type"]] * kind.itemsize
        step = v.get("byteStride", wide)
        raw = np.frombuffer(self.data, "u1", (a["count"] - 1) * step + wide, v.get("byteOffset", 0) + a.get("byteOffset", 0))
        rows = np.lib.stride_tricks.as_strided(raw, (a["count"], wide), (step, 1)).copy()
        return rows.view(kind).reshape(a["count"], -1)

    def image(self):
        from PIL import Image
        v = self.g["bufferViews"][self.g["images"][self.g["textures"][0]["source"]]["bufferView"]]
        at = v.get("byteOffset", 0)
        return np.asarray(Image.open(io.BytesIO(self.data[at:at + v["byteLength"]])).convert("RGB").resize((TEXELS, TEXELS), Image.LANCZOS)) / 255.

    def at(self, name):
        return np.linalg.inv(self.unbind[self.bone[name]])[:3, 3]

    def nails(self):
        """Where each nail is and which way it looks. They are the small patches of the map."""
        on = (self.uv[self.f] * [1, -1] > [.70, -.45]).all((1, 2))
        a, b, c = (self.p[self.f[on, i]] for i in range(3))
        n, at = np.cross(b - a, c - a), (a + b + c) / 3
        out = []
        while len(at):
            near = np.linalg.norm(at - at[0], axis=1) < .13
            out.append((at[near].mean(0), unit(n[near].sum(0))))
            n, at = n[~near], at[~near]
        assert len(out) == 5
        return out


def frame(way, side):
    """Axes along `way` and as near to `side` as can be, as columns."""
    side = unit(side - way * (side @ way))
    return np.stack([way, side, np.cross(way, side)], 1)


def times(a, b):
    """Of turns, written x y z w."""
    av, aw, bv, bw = a[..., :3], a[..., 3:], b[..., :3], b[..., 3:]
    return np.concatenate([aw * bv + bw * av + np.cross(av, bv), aw * bw - (av * bv).sum(-1, keepdims=True)], -1)


def moved(p, w, turns, shifts):
    """Points on bones that each turn and shift, mixed as the renderer mixes them."""
    q = np.array([r.as_quat() for r in turns])
    q[q @ q[0] < 0] *= -1
    d = times(np.c_[np.array(shifts), np.zeros(len(q))], q) / 2
    q, d = w @ q, w @ d
    size = np.linalg.norm(q, axis=1, keepdims=True)
    q, d = q / size, d / size
    return Rotation.from_quat(q).apply(p) + 2 * times(d, q * [-1, -1, -1, 1])[:, :3]


def rigged(m, rig, hand, sex):
    """A left hand on the joints of the rig at rest, with its wrist at 0: points, how much each of the 69 bones moves them, and where each bone turns."""
    from director.act_jack import PIVOT
    long, wide, thick = SIZE[sex]
    pins = {j: pin - PIVOT[20] for j, pin, _, _ in hand.hinge}
    four = list(FINGERS)[1:]
    knuckle = [m.at(k + "_01") for k in four]
    level = lambda at, wrist: frame(unit(np.mean(at, 0) - wrist), at[0] - at[3])
    lies = level(knuckle, WRIST_AT)
    slim = lies @ np.diag([long, wide, wide]) @ lies.T
    mirror, wrist = V(-1, 1, 1), WRIST_AT
    place = lambda q: ((q - wrist) @ slim) * mirror                          # a right hand; it becomes a left one
    nails = m.nails()

    # The fingers have a thickness of their own.
    p, near, on = place(m.p), np.full(len(m.p), 9.), np.zeros_like(m.p)
    finger = sum(m.w[:, m.bone[f"{k}_{b}"]] for k in FINGERS for b in PARTS[1:])
    ends = {}
    for k in FINGERS:
        at = [m.at(f"{k}_{b}") for b in PARTS]
        tip = m.p[m.w[:, m.bone[k + "_03"]] > .5]
        way = unit(tip.mean(0) - at[3])
        ends[k] = [*at, at[3] + way * ((tip - at[3]) @ way).max()]
        for a, b in zip(ends[k][1:], ends[k][2:]):
            d = b - a
            foot = a + np.clip((m.p - a) @ d / (d @ d), 0, 1)[:, None] * d
            r = np.linalg.norm(m.p - foot, axis=1)
            on, near = np.where((r < near)[:, None], foot, on), np.minimum(near, r)
    p = p + (place(on) + (m.p - on) * mirror * thick - p) * ss(.2, .9, finger)[:, None]

    palm = Rotation.from_matrix(level([pins[FINGERS[k] + 1] for k in four], V(0, 0, 0)) @ level([place(a) for a in knuckle], V(0, 0, 0)).T)
    turns, shifts, bones, where = [palm], [V(0, 0, 0)], [20], {}
    share = [m.w[:, m.bone["pulse"]] + m.w[:, m.bone["hand"]] + m.w[:, m.bone["hand.001"]]]
    for k, first in FINGERS.items():
        at = [place(a) for a in ends[k]]
        nail = min(nails, key=lambda q: np.linalg.norm(q[0] - ends[k][4]))[1]
        axis = unit(np.cross(unit(at[4] - at[3]), -nail * mirror))           # it bends away from its nail
        his_axis = next(a for j, _, a, _ in hand.hinge if j == first + 2)
        end = rig.p[((rig.w * (rig.j == first + 3)).sum(1) > .5) & (rig.p[:, 0] > 0)].mean(0) - PIVOT[20]
        way = [None, unit(pins[first + 2] - pins[first + 1]), unit(pins[first + 3] - pins[first + 2]), unit(end - pins[first + 3])]
        side = unit(palm.apply(axis) + his_axis * (k != "thumb"))              # between how this finger lies and how the rig bends
        spot = palm.apply(at[0])
        for b in range(4):
            r = palm if b == 0 else Rotation.from_matrix(frame(way[b], side) @ frame(unit(at[b + 1] - at[b]), axis).T)
            turns.append(r)
            shifts.append(spot - r.apply(at[b]))
            bones.append(first + b)
            share.append(m.w[:, m.bone[f"{k}_{PARTS[b]}"]])
            where[first + b] = spot
            spot = spot + r.apply(at[b + 1] - at[b])
    share = np.stack(share, 1)
    share /= share.sum(1, keepdims=True)
    out = moved(p, share, turns, shifts)
    w = np.zeros((len(p), JOINTS))
    w[:, bones] = share
    return out, w, np.array([where[j] for j in range(21, 41)])


def grown(q, cut, form, long):
    """The hand at the end of an arm. `cut`: how far each point is from where the model ends: that goes a little way up the arm and comes out of it, over the end of the arm, which is at .085."""
    start = form.arm[-1][:3]
    along = (q - start) @ ARM_WAY
    q = q - ARM_WAY * ((along - (-.34 + 2.2 * long * cut)) * (1 - ss(.07, .27, cut)))[:, None]
    h = 1e-3
    out = np.stack([form.arms(q + h * k) - form.arms(q - h * k) for k in np.eye(3)], 1) / (2 * h)
    return q - out * ((form.arms(q) + .03 - .037 * ss(0, .05, cut)) * (1 - ss(.085, .30, cut)))[:, None]


def skin(m, along):
    """Three maps: light and dark about the mean, 128 for 1; how red the blood is under it; and what is nail. `along`: how far each point is from the wrist."""
    c = m.image()
    lin = np.where(c < .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
    y = lin @ [.2126, .7152, .0722]
    used = minimum_filter(y > .004, 5)                                       # not its edges, which are half black
    size = TEXELS
    where = (m.uv % 1) * size - .5
    grid = np.stack(np.meshgrid(np.arange(size), np.arange(size)), -1).reshape(-1, 2)
    arm = LinearNDInterpolator(where, along)(grid)
    arm = np.where(np.isnan(arm), NearestNDInterpolator(where, along)(grid), arm).reshape(size, size)
    # Its patches: the back of the hand, the palm, and five nails with the skin round them.
    patch, n = label(gaussian_filter(used * 1., 1.5) > .5)
    big = np.argsort(-np.bincount(patch.ravel())[1:])[:7] + 1
    nails = np.isin(patch, big[2:])
    plate = nails & (c[..., 2] > .62 * c[..., 0]) & used
    plate = gaussian_filter(plate * 1., 2.2) > .5
    # What changes slowly is the light it was painted in and most of its brown: little of that is kept, and all of what is fine.
    skin_ = used & ~plate
    blur = lambda v, s: gaussian_filter(np.where(skin_, v, 0), s) / np.maximum(gaussian_filter(skin_ * 1., s), 1e-3)
    log = np.log(np.maximum(y, 1e-3))
    slow = blur(log, size / 45)
    fine = np.where(skin_, log - slow, 0)
    detail = np.exp(np.clip(.80 * fine + .16 * (slow - np.median(slow[skin_])), -1.1, .6))
    on = ss(.02, .55, arm)                                                   # it goes over into the skin of the arm
    detail = np.where(plate, np.clip(y / np.median(y[plate]), .4, 1.7), 1 + (detail - 1) * on)
    palm = patch == big[np.argmax([np.median(y[patch == k]) for k in big[:2]])]
    tips = ss(1.15, 1.6, arm)
    knuckles = np.clip(gaussian_filter(np.maximum(-fine, 0), size / 130) * 7, 0, 1)
    blush = np.clip((.55 * palm + .55 * tips + .5 * knuckles) * on, 0, 1) * ~plate
    near = tuple(distance_transform_edt(~used, return_distances=False, return_indices=True))
    grow = lambda v: v[near]                                                 # past the edges of the patches it goes on as it ends
    byte = lambda v: np.clip(np.rint(v), 0, 255).astype("u1")
    print(f"map: {used.mean():.2f} of it is used, nails {plate.mean():.4f}, dark and light {detail[skin_].min():.2f} to {detail[skin_].max():.2f}")
    return byte(128 * grow(detail)), byte(255 * gaussian_filter(grow(blush), 2)), byte(255 * gaussian_filter(plate * 1., .7))


def main():
    from director import fit
    from director.act_jack import PIVOT, Hand
    from director.jack_rig import Rig
    from director.tailor import Form
    rig, m = Rig("local-assets/jack.bin"), Model(sys.argv[1])
    cut, out = m.p[:, 1] - m.p[:, 1].min(), []
    for sex in "mf":
        p, w, pins = rigged(m, rig, Hand(rig), sex)
        form, at = Form(sex), PIVOT[20] - V(NARROW * (sex == "f"), 0, 0)
        p, pins = grown(p + at, cut, form, SIZE[sex][0]), pins + at
        along = (p - at) @ ARM_WAY
        # Before the wrist it goes with the arm that it grows out of.
        share = ss(-.04, .30, along)[:, None]
        w = w * share + fit.Skin(rig, sex == "f").at(p, "bare") * (1 - share)
        order = np.argsort(-w, axis=1)[:, :4]
        top = np.take_along_axis(w, order, 1)
        q = np.rint(p * PLACE)
        assert abs(q).max() < 32768 and len(p) < 65536
        out += [pins.astype("<f4"), q.astype("<i2").T, order.astype("u1").T, np.rint(top / top.sum(1, keepdims=True) * 60000).astype("<u2").T]
    out = [np.array([len(p), len(m.f), TEXELS], "<u4"), np.rint((m.uv % 1) * 65535).astype("<u2").T, m.f[:, ::-1].astype("<u2").T, *skin(m, along), *out]
    data = b"SSH1" + b"".join(v.tobytes() for v in out)
    Path("local-assets/hand.bin").write_bytes(data)
    small = lzma.compress(data, preset=9 | lzma.PRESET_EXTREME)
    Path("assets/hand.bin.xz").write_bytes(small)
    print(f"assets/hand.bin.xz: {len(small) / 1e6:.2f} MB")


if __name__ == "__main__":
    main()
