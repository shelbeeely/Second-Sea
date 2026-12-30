"""Fit the prepared Splicer collection to Second Sea's SSJ5 wardrobe."""
import argparse
import io
import json
from pathlib import Path
import struct
from zipfile import ZipFile

import numpy as np
from PIL import Image
from scipy.spatial import cKDTree

BODIES = dict(Agg_BabyJane="jane", Agg_BreadWinner_Mesh="breadwinner",
              Agg_Doctor_Mesh="grossman", Agg_LadySmith="lady",
              Agg_Rosebud_Mesh="rosebud", Agg_Toasty_Mesh="toasty", SanderCohen="cohen")


def rig(path):
    data = path.read_bytes()
    header = struct.unpack_from("<4s14I", data)
    if header[:3] != (b"SSJ5", 7116, 12576) or header[9:11] != (69, 68):
        raise ValueError("Expected the shared SSJ5 rig")
    a = np.frombuffer(data, "3i2,5u2,5u1,u1", 7116, 60 + 7*12576)
    weights = np.zeros((len(a), 69))
    np.add.at(weights, (np.arange(len(a))[:, None], a["f2"]), a["f1"])
    return cKDTree(a["f0"]*.001), weights / weights.sum(1, keepdims=True)


def body(p, tree, skin):
    # Rotate the sloping outstretched arms down into the film's resting stance.
    p[:, 1] -= p[:, 1].min()
    p *= 17.9 / p[:, 1].max()
    p[:, 1] -= 9.36
    x, y, z = p.T.copy()
    side = np.sign(x)
    arm = np.clip((abs(x)-1.18)/.83, 0, 1) * np.clip((y-.1)/1.0, 0, 1)
    dx, dy = abs(x)-1.66, y-4.78
    angle = arm*1.02
    p[:, 0] = side*(1.66+dx*np.cos(angle)+dy*np.sin(angle))
    p[:, 1] = 4.78+dy*np.cos(angle)-dx*np.sin(angle)
    p[:, 2] -= .48 - .62*np.clip((abs(x)-4)/3, 0, 1)
    dist, indices = tree.query(p, k=8)
    w = np.einsum("ij,ijk->ik", 1/(.005+dist**2), skin[indices])
    w[y > 6.35] = np.eye(69)[68]
    return w / w.sum(1, keepdims=True)


def place(name, group, p):
    # GLBs are Y up. Head attachments retain local game axes and pivots.
    bone = 68
    if group == "Props":
        bone = 0
        p -= (p.min(0)+p.max(0))/2
        p += [5, -9.36-p[:, 1].min(), 0]
    elif name == "dynamitebelt":
        bone = 11
        p -= (p.min(0)+p.max(0))/2
        p *= 4.0 / np.ptp(p[:, 0])
        p[:, 1] += 1
    elif name == "Toasty_Flower":
        bone = 13
        p += [.92, 4.12, .68]-p.mean(0)
    else:
        up = 1 if name in ("LP_LS_Hair", "LS_Hat", "LS_NurseHat") else -1
        p[:] = p[:, [1, 2, 0]] * [up, up, 1]
        p[:, 0] -= (p[:, 0].min()+p[:, 0].max())/2
        p[:, 1] += 6.15
        p[:, 2] -= .32
        if name == "Rosebud_Goggles":
            p[:] = p[:, [0, 2, 1]] * [1, -1, 1]
            p += [0, 7.3, .32]-(p.min(0)+p.max(0))/2
        if group == "Masks" and name != "baghood":
            p[:, 2] += .84 - np.percentile(p[:, 2], 70)
    return np.broadcast_to(np.eye(69)[bone], (len(p), 69))


def rgb(data):
    with Image.open(io.BytesIO(data)) as im:
        if im.size != (64, 64):
            raise ValueError(im.size)
        return im.convert("RGB").tobytes()


def convert(source, folder):
    tree, skin = rig(folder/"jack.bin")
    dest = folder/"splicers"
    dest.mkdir(exist_ok=True)
    catalog = {}
    with ZipFile(source) as archive:
        for path in sorted(archive.namelist()):
            file = Path(path)
            if file.suffix == ".png":
                (dest/(file.parts[0]+"-"+file.stem+".rgb")).write_bytes(rgb(archive.read(path)))
                continue
            if file.suffix != ".glb" or file.parts[0] == "Alternate-Exports":
                continue
            raw = archive.read(path)
            length = struct.unpack_from("<I", raw, 12)[0]
            g = json.loads(raw[20:20+length])
            buf = memoryview(raw)[28+length:]

            def view(index):
                v = g["bufferViews"][index]
                start = v.get("byteOffset", 0)
                return buf[start:start+v["byteLength"]]

            p = np.frombuffer(view(0), "<f4").reshape(-1, 3).astype(float)*10
            uv = np.frombuffer(view(2), "<f4").reshape(-1, 2)
            faces = np.frombuffer(view(3), "<u2").reshape(-1, 3)
            group = file.parent.name
            name = BODIES.get(file.stem, file.stem)
            w = body(p, tree, skin) if group == "Characters" else place(name.split("--")[0], group, p)
            bones = np.flatnonzero(w.max(0) > 0)
            if name in catalog or faces.max() >= len(p) or len(uv) != len(p) or not np.isfinite(p).all() or not np.allclose(w.sum(1), 1):
                raise ValueError(path)
            catalog[name] = path
            with (dest/(name+".kit")).open("wb") as out:
                out.write(struct.pack("<4s4I", b"SSK1", len(p), len(faces), len(bones), ["Characters","Props"].index(group)+1 if group in ("Characters","Props") else 0))
                for arr in (bones.astype("u1"), p.astype("<f4"), uv, faces.astype("<u4"), w[:, bones].astype("<f4")):
                    out.write(arr.tobytes())
                out.write(rgb(view(g["images"][0]["bufferView"])))
    (dest/"catalog.json").write_text(json.dumps(catalog, indent=2)+"\n")
    print(len(catalog), "models and variants in", dest)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("collection", type=Path)
    parser.add_argument("--assets", type=Path, default=Path("local-assets"))
    args = parser.parse_args()
    convert(args.collection, args.assets)
