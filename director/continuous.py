"""One glTF scene, in Lighthouse coordinates, with measured district registrations."""

import json, struct, sys
from pathlib import Path
import numpy as np
from .lighthouse import decode, rotation, path_centers


def read(path):
    b = path.read_bytes()
    size = struct.unpack_from("<I", b, 12)[0]
    return json.loads(b[20 : 20 + size]), b[28 + size :]


def anchors(d, name):
    return [
        np.array(n["matrix"]).reshape(4, 4)
        for n in d["nodes"]
        if n["name"].split()[0] == name and "matrix" in n
    ]


def register(l, w, m):
    pool = anchors(l, "Pool")[0]
    source = max(anchors(w, "Pool"), key=lambda a: a[3, 0])
    welcome = np.linalg.inv(source) @ pool
    # Medical +Z leads away from the loading room toward Welcome -X.
    turn = np.array([[0, 0, 1], [0, 1, 0], [-1, 0, 0]])
    a = np.array([t[3, :3] for t in anchors(w, "WallTechAnimF") if t[3, 0] < -148])
    b = np.array(
        [
            t[3, :3]
            for t in anchors(m, "WallTechAnimF")
            if 12 < t[3, 2] < 15 and -177 < t[3, 0] < -171
        ]
    )
    if len(a) != 8 or len(b) != 8:
        raise ValueError("Unexpected loading room")
    med = np.eye(4)
    med[:3, :3] = turn
    med[3, :3] = a.mean(0) - b.mean(0) @ turn
    delta = np.linalg.norm(a[:, None] - (b @ turn + med[3, :3]), axis=2)
    if len(set(delta.argmin(1))) != 8 or delta.min(1).max() > 0.025:
        raise ValueError("Panel mismatch")
    print("Maximum panel residual", delta.min(1).max())
    return [np.eye(4), welcome, med @ welcome], pool[3, :3], a.mean(0)


def ride(path):
    actors, meshes, _ = decode(path.read_bytes())
    for a in actors:
        if a["mesh"] in meshes:
            name, x, _, f, _ = meshes[a["mesh"]]
            if name == "BatPath":
                return (
                    path_centers(x, f) @ rotation(a["rotation"]) * a["scale"]
                    + a["location"]
                )[:, [0, 2, 1]] * 0.01
    raise ValueError("Missing ride")


def build(folder):
    names = ["0-Lighthouse", "1-Welcome", "1-Medical"]
    files = [read(folder / (name + ".glb")) for name in names]
    matrices, pool, join = register(*(f[0] for f in files))
    from .levels import build as export

    center = (np.r_[join, 1] @ matrices[1])[:3]
    for i in (0, 1, 2):
        source = folder / (names[i] + ".bsm")
        export(source, (matrices[i], pool if i == 0 else center, i == 0))
        files[i] = read(source.with_suffix(".joined.glb"))
    path = ride(folder / "0-Lighthouse.bsm")
    if np.linalg.norm((path[-1] - pool)[[0, 2]]) > 1:
        raise ValueError("Dock mismatch")

    def transform(point, k):
        return (np.r_[point, 1] @ matrices[k])[:3].tolist()

    route = np.vstack([path, pool + [0, 2.4, 0], pool + [6.5, 2.4, 0]])
    marks = [
        [-10, 17, 30],
        path[0].tolist(),
        route[-1].tolist(),
        transform([-4, 1, -35], 1),
        transform(join, 1),
        transform([-194, 82, 22], 2),
    ]
    keys = "nodes meshes accessors bufferViews images textures materials".split()
    d = {k: [] for k in keys}
    roots = []
    data = bytearray()
    for index, ((scene, blob), M) in enumerate(zip(files, matrices)):
        offset = {k: len(d[k]) for k in keys}
        # Editor volumes and the old water card would enclose the free camera.
        for mesh in scene["meshes"]:
            if mesh["name"] != "BSP architecture":
                continue
            keep = []
            for part in mesh["primitives"]:
                mat = scene["materials"][part["material"]]["name"]
                bounds = scene["accessors"][part["attributes"]["POSITION"]]
                extent = np.subtract(bounds["max"], bounds["min"])
                if mat in {
                    "ZoningOnlyBrushMaterial",
                    "FakeBackdropBrushMaterial",
                    "PortalBrushMaterial",
                }:
                    continue
                if (
                    index == 0
                    and extent[0] > 200
                    and extent[1] < 0.001
                    and abs(bounds["max"][1] - 1.24) < 0.01
                ):
                    continue
                keep.append(part)
            mesh["primitives"] = keep
        # Keep the Welcome copy of shared architecture and open the transfer door.
        suppressed = set()
        for i, node in enumerate(scene["nodes"]):
            if "matrix" not in node:
                continue
            position = np.array(node["matrix"]).reshape(4, 4)[3] @ M
            name = node["name"].split()[0]
            if (
                index in (1, 2)
                and np.linalg.norm(position[:3] - marks[4]) < 6
                and name
                in {"marble_ceiling_damage__3", "Wall_Leak__1025", "Light_Beams"}
            ):
                suppressed.add(i)
            if (
                index == 0
                and name == "Pool"
                and np.linalg.norm(position[:3] - pool) < 0.05
            ):
                suppressed.add(i)
            if (
                index == 2
                and np.linalg.norm(position[:3] - marks[4]) < 6
                and name
                in {
                    "WallTechAnimF",
                    "WallTechAnimE",
                    "loadroom",
                    "Ceiling_CableA",
                    "Load_Room_Door_No_lever",
                    "Light_Beams",
                }
            ):
                suppressed.add(i)
        print(names[index], "hidden at joins", len(suppressed))
        for view in scene["bufferViews"]:
            view["byteOffset"] += len(data)
        data.extend(blob)
        for a in scene["accessors"] + scene["images"]:
            a["bufferView"] += offset["bufferViews"]
        for t in scene["textures"]:
            t["source"] += offset["images"]
        for mat in scene["materials"]:
            tex = mat["pbrMetallicRoughness"].get("baseColorTexture")
            if tex:
                tex["index"] += offset["textures"]
        for mesh in scene["meshes"]:
            for p in mesh["primitives"]:
                p["indices"] += offset["accessors"]
                p["material"] += offset["materials"]
                for k in p["attributes"]:
                    p["attributes"][k] += offset["accessors"]
        for n in scene["nodes"]:
            if "mesh" in n:
                n["mesh"] += offset["meshes"]
            if "children" in n:
                n["children"] = [
                    v + offset["nodes"] for v in n["children"] if v not in suppressed
                ]
        for k in keys:
            d[k].extend(scene[k])
        roots.append(len(d["nodes"]))
        d["nodes"].append(
            dict(
                name=names[index],
                matrix=M.flatten().tolist(),
                children=[i + offset["nodes"] for i in scene["scenes"][0]["nodes"]],
            )
        )
    d.update(
        asset=dict(version="2.0"),
        scene=0,
        scenes=[
            dict(
                name="Second Sea",
                nodes=roots,
                extras=dict(route=route.tolist(), marks=marks),
            )
        ],
        buffers=[dict(byteLength=len(data))],
    )
    from .exterior import add_station

    add_station(d, data)
    j = json.dumps(d, separators=(",", ":"), allow_nan=False).encode()
    j += b" " * (-len(j) % 4)
    (folder / "Second-Sea.glb").write_bytes(
        struct.pack("<4sIII4s", b"glTF", 2, 28 + len(j) + len(data), len(j), b"JSON")
        + j
        + struct.pack("<I4s", len(data), b"BIN\0")
        + data
    )
    print(marks)


if __name__ == "__main__":
    build(Path(sys.argv[1]))
