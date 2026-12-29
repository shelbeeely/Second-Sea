"""Export Welcome and Medical static studies with embedded BC1 previews."""

import json, struct
from pathlib import Path
import numpy as np
from PIL import Image
from io import BytesIO
from .lighthouse import decode, rotation
from .bsp import world
import sys


def build(path, frame=None):
    textures = {}
    data_bytes = path.read_bytes()
    batches = world(data_bytes, quarantine=path.stem == "0-Lighthouse")
    actors, meshes, materials = decode(
        data_bytes, textures, {ref for ref, flags in batches}
    )
    secondary = [3, 4]
    groups = [
        "Rooms and props",
        "Facade and buildings",
        "Windows",
        "Effects",
        "City backdrop",
    ]
    colors = [
        [0.47, 0.51, 0.53],
        [0.72, 0.39, 0.14],
        [0.08, 0.42, 0.51],
        [0.78, 0.69, 0.34],
        [0.12, 0.21, 0.29],
    ]
    nodes = [dict(name=n, children=[]) for n in groups]
    data = bytearray()
    views = []
    acc = []
    models = []
    cache = {}

    def add(x, t):
        x = np.ascontiguousarray(x)
        views.append(dict(buffer=0, byteOffset=len(data), byteLength=x.nbytes))
        data.extend(x.tobytes())
        data.extend(bytes(-len(data) % 4))
        a = dict(
            bufferView=len(views) - 1,
            componentType=5126 if t != "SCALAR" else 5125,
            count=len(x),
            type=t,
        )
        if t == "VEC3":
            a.update(min=x.min(0).tolist(), max=x.max(0).tolist())
        acc.append(a)
        return len(acc) - 1

    mats = [
        dict(
            name=n,
            doubleSided=True,
            pbrMetallicRoughness=dict(
                baseColorFactor=c + [0.32 if i in (2, 3) else 1], metallicFactor=0
            ),
            alphaMode="BLEND" if i in (2, 3) else "OPAQUE",
        )
        for i, (n, c) in enumerate(zip(groups, colors))
    ]
    images = []
    bindings = {}

    def material(ref, g):
        if ref not in textures:
            return g
        if ref in bindings:
            return bindings[ref]
        w, h, rgb = textures[ref]
        stream = BytesIO()
        Image.frombytes("RGB", (w, h), rgb).save(stream, format="PNG")
        payload = stream.getvalue()
        images.append(dict(bufferView=len(views), mimeType="image/png"))
        views.append(dict(buffer=0, byteOffset=len(data), byteLength=len(payload)))
        data.extend(payload)
        data.extend(bytes(-len(data) % 4))
        bindings[ref] = len(mats)
        mats.append(
            dict(
                name=materials[ref]["name"],
                doubleSided=True,
                pbrMetallicRoughness=dict(
                    baseColorTexture=dict(index=len(images) - 1), metallicFactor=0
                ),
            )
        )
        return bindings[ref]

    P = np.eye(3)[:, [0, 2, 1]]
    for a in actors:
        k = a["mesh"]
        if k not in meshes:
            continue
        n, x, uv, f, sections = meshes[k]
        s = n.lower()
        g = (
            4
            if "skybox" in s or s == "batpath"
            else (
                1
                if "facade" in s or "building_" in s
                else (
                    2
                    if "window" in s
                    else (
                        3
                        if any(t in s for t in ["beam", "glow", "flare", "shaftlight"])
                        else 0
                    )
                )
            )
        )
        ids = tuple(
            (a["skins"][i] if i < len(a["skins"]) else 0) or section["material"]
            for i, section in enumerate(sections)
        )
        key = (k, ids)
        if key not in cache:
            assert (
                len(x) == len(uv)
                and f.max() < len(x)
                and np.isfinite(x).all()
                and np.isfinite(uv).all()
            )
            attr = dict(
                POSITION=add((x @ P * 0.01).astype("<f4"), "VEC3"),
                TEXCOORD_0=add(uv.astype("<f4"), "VEC2"),
            )
            parts = []
            for ref, part in zip(ids, sections):
                start = part["firstFace"]
                if not part["faces"]:
                    continue
                indices = f[start : start + part["faces"], ::-1].astype("<u4").flatten()
                parts.append(
                    dict(
                        attributes=attr,
                        indices=add(indices, "SCALAR"),
                        material=material(ref, g),
                        extras={"sourceMaterial": ref},
                    )
                )
            cache[key] = len(models)
            models.append(dict(name=n, primitives=parts))
        M = np.eye(4)
        M[:3, :3] = P @ np.diag(a["scale3"]) @ rotation(a["rotation"]) @ P * a["scale"]
        M[3, :3] = np.array(a["location"]) @ P * 0.01
        nodes[g]["children"].append(len(nodes))
        nodes.append(
            dict(
                name=n + " " + a["id"],
                mesh=cache[key],
                matrix=M.flatten().tolist(),
                extras=a,
            )
        )
    print(path, [len(z["children"]) for z in nodes[:5]], len(models))
    roots = [0, 1, 2]
    for hidden in (False, True):
        parts = []
        for (ref, flags), polys in batches.items():
            if bool(flags & 1) != hidden:
                continue
            vertices = []
            uvs = []
            faces = []
            if frame is not None and not hidden:
                from .openings import openings

                polys = [
                    piece for xyz, uv in polys for piece in openings(xyz, uv, frame)
                ]
                if not polys:
                    continue
            for xyz, uv in polys:
                offset = len(vertices)
                vertices.extend(xyz)
                uvs.extend(uv)
                for t in range(1, len(xyz) - 1):
                    faces.extend((offset, offset + t + 1, offset + t))
            dim = materials.get(ref, {}).get("sourceSize", [1, 1])
            attr = dict(
                POSITION=add((np.asarray(vertices) @ P * 0.01).astype("<f4"), "VEC3"),
                TEXCOORD_0=add((np.asarray(uvs) / dim).astype("<f4"), "VEC2"),
            )
            parts.append(
                dict(
                    attributes=attr,
                    indices=add(np.array(faces, "<u4"), "SCALAR"),
                    material=material(ref, 0),
                    extras=dict(sourceMaterial=ref, flags=flags),
                )
            )
        if parts:
            title = "BSP flagged invisible" if hidden else "BSP architecture"
            (secondary if hidden else roots).append(len(nodes))
            nodes.append(dict(name=title, mesh=len(models)))
            models.append(dict(name=title, primitives=parts))
    for node in nodes:
        if node.get("children") == []:
            del node["children"]
    d = dict(
        asset=dict(version="2.0"),
        scene=0,
        scenes=[
            dict(name=path.stem, nodes=roots),
            dict(name="Effects and backdrop", nodes=secondary),
        ],
        nodes=nodes,
        materials=mats,
        meshes=models,
        accessors=acc,
        bufferViews=views,
        buffers=[dict(byteLength=len(data))],
    )
    if images:
        d.update(images=images, textures=[dict(source=i) for i in range(len(images))])
    print(len(images), "embedded previews")
    j = json.dumps(d, separators=(",", ":"), allow_nan=False).encode()
    j += b" " * (-len(j) % 4)
    out = path.with_suffix(".glb" if frame is None else ".joined.glb")
    out.write_bytes(
        struct.pack("<4sIII4s", b"glTF", 2, 28 + len(j) + len(data), len(j), b"JSON")
        + j
        + struct.pack("<I4s", len(data), b"BIN\0")
        + data
    )
    path.with_suffix(".actors.json").write_text(json.dumps(actors, indent=1))


if __name__ == "__main__":
    for p in sys.argv[1:]:
        build(Path(p))
