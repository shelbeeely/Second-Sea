"""Recover the static Lighthouse layout from a local BioShock 142/56 package."""

import argparse
import json
import struct
from pathlib import Path
import numpy as np


def rotation(angles):
    # Unreal rotators count 65536 ticks per revolution, in pitch, yaw, roll order.
    p, y, r = np.asarray(angles) * np.pi / 32768
    cp, cy, cr = np.cos([p, y, r])
    sp, sy, sr = np.sin([p, y, r])
    return np.array(
        [
            [cp * cy, cp * sy, sp],
            [sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp],
            [-cr * sp * cy - sr * sy, -cr * sp * sy + sr * cy, cr * cp],
        ]
    )


def dxt1(data, width, height):
    """Decode a BC1 mip to RGB. Treat transparent black as black in opaque previews."""
    blocks = np.frombuffer(data, dtype=[("colors", "<u2", 2), ("indices", "<u4")])
    words = blocks["colors"].astype(np.int32)
    rgb = ((words[:, :, None] >> [11, 5, 0]) & [31, 63, 31]) * 255 // [31, 63, 31]
    a, b = rgb[:, 0], rgb[:, 1]
    opaque = words[:, :1] > words[:, 1:]
    palette = np.stack(
        [
            a,
            b,
            np.where(opaque, (2 * a + b) // 3, (a + b) // 2),
            np.where(opaque, (a + 2 * b) // 3, 0),
        ],
        axis=1,
    )
    codes = (blocks["indices"][:, None] >> (2 * np.arange(16))) & 3
    pixels = palette[np.arange(len(blocks))[:, None], codes]
    return (
        pixels.reshape(height // 4, width // 4, 4, 4, 3)
        .transpose(0, 2, 1, 3, 4)
        .astype("u1")
        .tobytes()
    )


def package(b):
    if b[:8] != bytes.fromhex("c1832a9e8e003800"):
        raise ValueError("Expected Lighthouse BSM 142/56")

    def val(i):
        return struct.unpack_from("<i", b, i)[0]

    def c(i):
        neg = b[i] & 128
        n = b[i] & 63
        r = b[i] & 64
        i += 1
        k = 6
        while r:
            if k > 27:
                raise ValueError("Invalid compact index")
            n |= (b[i] & 127) << k
            r = b[i] & 128
            k += 7
            i += 1
        return -n if neg else n, i

    i = val(16)
    names = []
    for j in range(val(12)):
        n, i = c(i)
        names.append(b[i : i + 2 * n - 2].decode("utf-16-le"))
        i += 2 * n + 8
    imports = []
    for j in range(val(28)):
        p, i = c(i)
        cl, i = c(i + 4)
        par = val(i + 4)
        n, i = c(i + 8)
        i += 4
        imports.append((names[n], names[cl], par))
    rows = []
    for j in range(val(20)):
        k, i = c(i)
        sup, i = c(i)
        parent = val(i)
        n, i = c(i + 8)
        num = val(i)
        s, i = c(i + 12)
        pos, i = c(i) if s else (0, i)
        i += 4
        rows.append((k, parent, names[n] + ("_" + str(num) if num else ""), pos, s))

    def name(k):
        return (imports[-k - 1][0] if k < 0 else rows[k - 1][2]) if k else "Class"

    def props(i):
        while True:
            n, i = c(i)
            i += 4
            if not n:
                return i
            tag = b[i]
            i += 1
            if tag & 15 == 10:
                i = c(i)[1] + 4
            z = tag >> 4 & 7
            if z < 5:
                l = [1, 2, 4, 12, 16][z]
            else:
                w = 1 << (z - 5)
                l = int.from_bytes(b[i : i + w], "little")
                i += w
            if tag & 15 == 3:
                l = 0
            elif tag & 128:
                i += 1 if b[i] < 128 else 2 if b[i] < 192 else 4
            yield names[n], (i, l)
            i += l

    return rows, name, props, c, val, imports

def decode(b, textures=None, extra_refs=()):
    rows, name, props, c, val, imports = package(b)
    def mesh(p, s):
        for off in range(26, min(10000, s - 48)):
            try:
                v, a = c(p + off)
            except ValueError:
                continue
            if not 3 <= v < 65536 or a + v * 48 >= p + s:
                continue
            o = a + v * 48
            if not 1 <= b[o] <= 5:
                continue
            try:
                match = c(o + 1)[0] == v
            except ValueError:
                continue
            if not match:
                continue
            u = b[o]
            o += 1
            for j in range(u):
                nv, o = c(o)
                if nv != v or o + nv * 8 + 4 >= p + s:
                    break
                if j == 0:
                    uv = np.frombuffer(b, "<f4", nv * 2, o).reshape(-1, 2)
                o += nv * 8 + 4
            else:
                nt, o = c(o)
                if nt <= 0 or nt % 3 or o + nt * 2 > p + s:
                    continue
                f = np.frombuffer(b, "<u2", nt, o).reshape(-1, 3)
                x = np.frombuffer(b, "<f4", v * 12, a).reshape(-1, 12)[:, :3]
                if (
                    f.max() >= v
                    or not np.isfinite(x).all()
                    or not np.isfinite(uv).all()
                ):
                    continue
                if not np.allclose(
                    np.r_[x.min(0), x.max(0)],
                    np.frombuffer(b, "<f4", 6, p + off - 25),
                    atol=0.1,
                ):
                    continue
                return p + off - 25, x, uv, f
        raise ValueError("Missing static mesh buffers")

    def refs(field):
        if not field:
            return []
        i, size = field
        end = i + size
        count, i = c(i)
        result = []
        for _ in range(count):
            ref, i = c(i)
            result.append(ref)
        if i != end:
            raise ValueError("Invalid reference array")
        return result

    def slots(field):
        i, size = field
        end = i + size
        count, i = c(i)
        result = []
        for _ in range(count):
            it = props(i)
            while True:
                try:
                    key, (pos, length) = next(it)
                except StopIteration as done:
                    i = done.value
                    break
                if key == "Material":
                    result.append(c(pos)[0])
        # Some three-byte references extend one byte beyond the declared array size.
        if not 0 <= i - end <= count or len(result) != count:
            raise ValueError("Invalid material slots")
        return result

    actors = []
    meshes = {}
    materials = {}
    for index, (k, parent, n, p, s) in enumerate(rows, 1):
        if p < 0 or s < 0 or p + s > len(b):
            raise ValueError("Invalid export")
        if name(k) == "StaticMesh":
            ids = slots(dict(props(p + 8))["Materials"])
            end, x, uv, f = mesh(p, s)
            # The section table directly precedes the repeated bounding box.
            start = end - 14 * len(ids)
            sections = []
            total = 0
            for mat, (_, first, lo, hi, _, count) in zip(
                ids, struct.iter_unpack("<I5H", b[start:end])
            ):
                faces = f[total : total + count]
                if first != 3 * total or (
                    count and (faces.min() < lo or faces.max() > hi)
                ):
                    raise ValueError(f"Invalid section {n} {first} {total}")
                sections.append(dict(firstFace=total, faces=count, material=mat))
                total += count
            if b[start - 1] != len(ids) or total != len(f):
                raise ValueError("Invalid face count")
            meshes[index] = (n, x, uv, f, sections)
        elif name(k) == "StaticMeshActor":
            # The compact reference expands by one byte in larger maps.
            d = dict(props(c(p + 43)[1] + 10))

            def read(key, fmt, default):
                if key not in d:
                    return default
                i, size = d[key]
                return struct.unpack("<" + fmt, b[i : i + size])

            actors.append(
                dict(
                    id=n,
                    export=index,
                    mesh=c(d["StaticMesh"][0])[0] if "StaticMesh" in d else None,
                    location=read("Location", "3f", None),
                    rotation=read("Rotation", "3i", (0, 0, 0)),
                    scale3=read("DrawScale3D", "3f", (1, 1, 1)),
                    scale=read("DrawScale", "f", (1,))[0],
                    skins=refs(d.get("Skins")),
                    modifiers=refs(d.get("MaterialModifiers")),
                    hidden=bool("bHidden" in d and b[d["bHidden"][0] - 1] & 128),
                )
            )
    if not actors or not meshes:
        raise ValueError("No Lighthouse static layout")

    def texture(ref):
        if ref <= 0 or name(rows[ref - 1][0]) != "Texture":
            return
        _, _, _, start, size = rows[ref - 1]
        tags = dict(props(start + 8))
        if "Format" not in tags or b[tags["Format"][0]] != 3:
            return
        # Stripped resources retain a mip chain. Require matching length and trailing dimensions.
        w, h = (val(tags[key][0]) for key in ("USize", "VSize"))
        while min(w, h) >= 4:
            length = w * h // 2
            if max(w, h) <= 256 and length < size:
                for offset in range(
                    start + 8, min(start + 1024, start + size - length - 12)
                ):
                    try:
                        count, data = c(offset)
                    except ValueError:
                        continue
                    end = data + length
                    if (
                        count == length
                        and end + 10 <= start + size
                        and val(end) == w
                        and val(end + 4) == h
                        and b[end + 8 : end + 10]
                        == bytes([w.bit_length() - 1, h.bit_length() - 1])
                    ):
                        return (w, h, dxt1(b[data:end], w, h))
            w //= 2
            h //= 2

    for ref in set(extra_refs) | {m for a in actors for m in a["skins"] + a["modifiers"]} | {
        section["material"] for *_, sections in meshes.values() for section in sections
    }:
        if ref:
            materials[ref] = dict(
                name=name(ref),
                type=name(rows[ref - 1][0]) if ref > 0 else imports[-ref - 1][1],
            )
            info = materials[ref]
            if info["type"] == "Shader":
                for key, (offset, size) in props(rows[ref - 1][3] + 8):
                    if key in ("Diffuse", "NormalMap", "SpecularColorMap", "Emissive"):
                        target = c(offset)[0]
                        info[key] = dict(id=target, name=name(target))
                    if (
                        key
                        in ("Glossiness", "SpecularBrightness", "EmissiveBrightness")
                        and size == 4
                    ):
                        info[key] = struct.unpack_from("<f", b, offset)[0]
            if textures is not None:
                target = info.get("Diffuse", {}).get("id", ref)
                mip = texture(target)
                if mip:
                    tags = dict(props(rows[target - 1][3] + 8))
                    info["sourceSize"] = [val(tags[key][0]) for key in ("USize", "VSize")]
                    textures[ref] = mip
                    info["previewSize"] = mip[:2]
    return actors, meshes, materials


def finish(name):
    """Preview approximations. Keep source references independent of these choices."""
    name = name.lower()
    if "gothic_bold_green" in name:
        return "green"
    if any(k in name for k in ("bronze", "copper", "brass")):
        return "brass"
    if any(k in name for k in ("neon", "lamp", "light_")):
        return "light"
    if any(k in name for k in ("stone", "concrete", "rock")):
        return "stone"
    return "metal"


def path_centers(points, faces):
    # The first strip interleaves the start cap with ring 1. Later rings
    # introduce four corners apiece. Validate that every face stays on its strip.
    _, first, inverse = np.unique(
        points, axis=0, return_index=True, return_inverse=True
    )
    order = np.argsort(first)
    if len(order) != 424:
        raise ValueError("Unknown BatPath topology")
    order[:8] = order[[0, 1, 4, 6, 2, 3, 5, 7]]
    bands = np.argsort(order)[inverse.ravel()[faces]] // 4
    if np.any(np.ptp(bands, axis=1) > 1):
        raise ValueError("BatPath strip discontinuity")
    rings = points[first[order]].reshape(-1, 4, 3)
    centers = rings.mean(1)
    radius = np.linalg.norm(rings - centers[:, None], axis=2)
    if radius.min() < 220 or radius.max() > 237:
        raise ValueError("Unexpected BatPath radius")
    return centers


def export(source, out, scale):
    textures = {}
    actors, meshes, materials = decode(source.read_bytes(), textures)
    anchor = next(
        a["location"]
        for a in actors
        if a["mesh"] and meshes[a["mesh"]][0] == "INTO_CITY"
    )
    out.mkdir(parents=True, exist_ok=False)
    assets = []
    variants = {}
    route = []
    for a in actors:
        if not a["mesh"] or a["hidden"]:
            continue
        n, x, uv, f, sections = meshes[a["mesh"]]
        ids = tuple(
            (a["skins"][i] if i < len(a["skins"]) else 0) or part["material"]
            for i, part in enumerate(sections)
        )
        a["bindings"] = ids
        if n == "BatPath" and not any(ids):
            world = (
                path_centers(x, f) @ rotation(a["rotation"]) * a["scale"]
                + a["location"]
            )
            route = ((world - anchor)[:, [0, 2, 1]] * scale).tolist()
            a["guideOnly"] = True
            continue
        # Additive light volumes have no opaque surface. Keep their transforms for relighting.
        if ids and all(materials.get(m, {}).get("type") == "LightBeamShader" for m in ids):
            a["lightVolume"] = True
            continue
        key = (a["mesh"], a["rotation"], ids, a["scale"] < 0)
        if key not in variants:
            # Bake rotation before the director normalizes OBJ bounds. Reuse across translations and scales.
            v = (x @ rotation(a["rotation"]))[:, [0, 2, 1]] * np.sign(a["scale"])
            lo, hi = v.min(0), v.max(0)
            base = (hi + lo) / 2
            base[1] = lo[1]
            file = f"mesh-{a['mesh']}-{len(variants)}.obj"
            variants[key] = (file, base, hi - lo)
            with (out / file).open("w") as g:
                np.savetxt(g, v, fmt="v %.9g %.9g %.9g")
                np.savetxt(g, np.c_[uv[:, 0], 1 - uv[:, 1]], fmt="vt %.9g %.9g")
                for section, mat in zip(sections, ids):
                    kind = finish(materials.get(mat, {}).get("name", ""))
                    g.write(f"usemtl bsm_{mat}_{kind}\n")
                    if mat in textures and kind not in ("green", "light"):
                        width, height, rgb = textures[mat]
                        g.write(f"#bsm_rgb {width} {height} {rgb.hex()}\n")
                    start = section["firstFace"]
                    for i, j, k in f[start : start + section["faces"]].astype(int) + 1:
                        if a["scale"] > 0:
                            j, k = k, j
                        g.write(f"f {i}/{i} {j}/{j} {k}/{k}\n")
        file, base, extent = variants[key]
        size = abs(a["scale"])
        pos = (np.subtract(a["location"], anchor)[[0, 2, 1]] + base * size) * scale
        assets.append(
            dict(
                id=a["id"],
                file=file,
                position=pos.tolist(),
                size=np.maximum(0.001, extent * scale * size).tolist(),
            )
        )
    scene = json.loads(
        (Path(__file__).resolve().parents[1] / "shots/descent.json").read_text()
    )
    scene.update(assetsOnly=True, assets=assets)
    scene["keys"] = [
        dict(
            time=i * 5,
            position=[d * scale, 250 * scale, 0],
            target=[1000 * scale, 250 * scale, 0],
            fov=55,
            roll=0,
        )
        for i, d in enumerate([-7400, -1050])
    ]
    layout = dict(
        origin=anchor,
        routeGuide=route,
        scale=scale,
        actors=actors,
        materials=materials,
        meshes={
            k: dict(name=n, sections=sections)
            for k, (n, _, _, _, sections) in meshes.items()
        },
    )
    for stem, data in [("layout", layout), ("scene", scene)]:
        (out / f"{stem}.json").write_text(
            json.dumps(data, indent=2, allow_nan=False) + "\n"
        )
    print(
        f"{len(assets)} instances, {len(variants)} OBJ variants, {len(materials)} material references"
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--scale", type=float, default=0.1)
    args = parser.parse_args()
    if not np.isfinite(args.scale) or args.scale <= 0:
        parser.error("scale must be positive and finite")
    export(args.source, args.output, args.scale)

