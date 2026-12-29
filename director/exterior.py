"""Build an editable exterior study in Lighthouse coordinates."""

import numpy as np


def add_station(d, data):
    scene = d["scenes"][0]
    hidden = []

    def visit(i, parent, region):
        n = d["nodes"][i]
        mat = np.array(n.get("matrix", np.eye(4))).reshape(4, 4) @ parent
        if "mesh" in n:
            mesh = d["meshes"][n["mesh"]]
            a = d["accessors"][mesh["primitives"][0]["attributes"]["POSITION"]]
            x, y, z = np.mean([a["min"], a["max"]], axis=0) @ mat[:3, :3] + mat[3, :3]
            # The interior map contains its own view-dependent scenery across the ride.
            if (
                region == 0
                and mesh["name"].lower().startswith("kelp")
                and 675 < x < 735
                and -362 < z < -330
            ):
                hidden.append(i)
                return False
            if (
                region == 1
                and 610 < x < 736
                and -415 < z < -307
                and -315 < y < -196
                and mesh["name"]
                .lower()
                .startswith(
                    (
                        "rocklarge",
                        "kelp",
                        "groundcover",
                        "full_facade",
                        "facade_",
                        "statue_noback",
                        "ad_",
                    )
                )
            ):
                hidden.append(i)
                return False
        if "children" in n:
            n["children"] = [j for j in n["children"] if visit(j, mat, region)]
            if not n["children"]:
                del n["children"]
        return True

    for k, r in enumerate(scene["nodes"]):
        visit(r, np.eye(4), k)
    scene["extras"]["hiddenScenery"] = hidden

    def acc(a, kind):
        d["bufferViews"].append(
            dict(buffer=0, byteOffset=len(data), byteLength=a.nbytes)
        )
        data.extend(a.tobytes())
        item = dict(
            bufferView=len(d["bufferViews"]) - 1,
            componentType=5126 if kind == "VEC3" else 5125,
            type=kind,
            count=len(a),
        )
        if kind == "VEC3":
            item.update(min=a.min(0).tolist(), max=a.max(0).tolist())
        d["accessors"].append(item)
        return len(d["accessors"]) - 1

    def root(node):
        scene["nodes"].append(len(d["nodes"]))
        d["nodes"].append(node)

    colors = {
        "Basalt": [0.045, 0.089, 0.093],
        "Verdigris": [0.09, 0.21, 0.19],
        "Brass": [0.56, 0.285, 0.082],
        "Amber": [1, 0.53, 0.14],
        "Opal": [0.22, 0.94, 0.92],
    }
    parts = {name: [] for name in colors}

    def box(mat, x, y, z, sx, sy, sz, angle=0):
        # Local Z measures distance from the port centre line.
        co, si = np.cos(angle), np.sin(angle)
        p = np.array([[i, j, k] for i in [-1, 1] for j in [-1, 1] for k in [-1, 1]]) * [
            sx / 2,
            sy / 2,
            sz / 2,
        ]
        p = p @ np.array([[1, 0, 0], [0, co, si], [0, -si, co]]) + [x, y, z - 367.1]
        parts[mat].append(p)

    station_boxes(box)
    faces = np.array(
        [
            [0, 1, 3, 2],
            [4, 6, 7, 5],
            [0, 4, 5, 1],
            [2, 3, 7, 6],
            [0, 2, 6, 4],
            [1, 5, 7, 3],
        ]
    )
    primitives = []
    for name, c in colors.items():
        lamp = name in ("Amber", "Opal")
        d["materials"].append(
            dict(
                name=name,
                pbrMetallicRoughness=dict(
                    baseColorFactor=c + [1],
                    metallicFactor=0.35 if name == "Brass" else 0.1,
                    roughnessFactor=0.48,
                ),
                emissiveFactor=c if lamp else [0, 0, 0],
            )
        )
        xyz = np.asarray(parts[name])[:, faces].reshape(-1, 3).astype("<f4")
        idx = (
            (np.arange(len(xyz) // 4)[:, None] * 4 + [0, 1, 2, 0, 2, 3])
            .astype("<u4")
            .flatten()
        )
        primitives.append(
            dict(
                attributes=dict(POSITION=acc(xyz, "VEC3")),
                indices=acc(idx, "SCALAR"),
                material=len(d["materials"]) - 1,
            )
        )
    root(dict(name="Welcome exterior study", mesh=len(d["meshes"])))
    d["meshes"].append(dict(name="Port and crown", primitives=primitives))
    d["buffers"][0]["byteLength"] = len(data)
    print(len(hidden), "scenery nodes hidden")


def station_boxes(box):
    """Both the GLB and the film compiler consume these placements in metres."""
    def band(radius, width, depth, x, y, mat):
        for a in np.arange(64) * np.pi / 32:
            box(
                mat,
                x,
                y + radius * np.cos(a),
                radius * np.sin(a),
                depth,
                width,
                radius * 0.1,
                a,
            )

    # Transit collar, with no geometry across the central bore.
    for r, w, l, x, mat in [
        (6.4, 1.65, 2.4, 735.5, "Basalt"),
        (7.27, 0.19, 2.6, 735.5, "Brass"),
        (5.54, 0.23, 2.7, 735.5, "Brass"),
        (6.12, 0.16, 0.22, 734.24, "Opal"),
        (6.91, 0.08, 0.24, 734.24, "Amber"),
    ]:
        band(r, w, l, x, -260.7, mat)
    for a in np.arange(32) * np.pi / 16:
        box(
            "Brass",
            734.2,
            -260.7 + 6.51 * np.cos(a),
            6.51 * np.sin(a),
            0.38,
            0.55,
            0.18,
            a,
        )
    # Follow the extracted pillars and preserve the existing central arch.
    for side in [-1, 1]:
        # Leave the shaft side clear for the descending hull.
        bays = 3 if side < 0 else 4
        for j in range(bays):
            z = side * (10.9 + j * 10.86)
            box("Basalt", 736.15, -251, z, 1.2, 98, 2.05)
            for q in [-0.69, 0, 0.69]:
                box("Brass", 735.43, -251, z + q, 0.36, 97, 0.19)
            for floor in range(8):
                y = -288 + floor * 11
                box("Verdigris", 735.48, y, z, 0.5, 1, 2.38)
                box("Amber", 735.18, y, z, 0.12, 0.16, 1.94)
                if j + 1 < bays:
                    box("Basalt", 737.8, y, z + side * 5.43, 0.7, 1.2, 8.7)
                    for q in [-1, 1]:
                        box(
                            "Brass",
                            737.31,
                            y + 0.44 * q,
                            z + side * 5.43,
                            0.31,
                            0.12,
                            8.8,
                        )
                    for q in [-2.35, 2.35]:
                        box(
                            "Amber",
                            737.65,
                            y + 5.4,
                            z + side * 5.43 + q,
                            0.25,
                            7,
                            0.105,
                        )
        for j in range(3):
            box("Brass", 735.6, -241, side * (8.4 + j * 0.44), 0.46, 23 - j * 3, 0.27)
            box("Opal", 735.28, -242, side * (8.4 + j * 0.44), 0.12, 18 - j * 3, 0.1)
    # Setbacks and vertical battens above the recovered vaulted roof.
    # Twin piers carry the stepped crown, leaving the barrel roof visible.
    for side in (-1, 1):
        z = side * 25
        box("Basalt", 755, -209.5, z, 37, 17.4, 16)
        box("Verdigris", 755, -217.8, z, 38, 1.15, 17)
        for x in (741, 748, 755, 762, 769):
            box("Basalt", x, -236, side * 30, 3, 38, 4)
            box("Brass", x, -236, side * 32, 1, 38, 0.25)
            box("Opal", x, -212, side * 33.15, 0.3, 10, 0.2)
        for dz in (-6, -3, 0, 3, 6):
            box("Verdigris", 773.8, -209, z + dz, 1.1, 16, 2.5)
            box("Brass", 774.5, -209, z + dz, 0.45, 16, 0.76)
            box("Amber", 774.8, -209, z + dz, 0.25, 12, 0.19)
    for x in (742, 755, 768):
        box("Verdigris", x, -202, 0, 2, 2.4, 36)
        box("Brass", x, -203, 0, 2.2, 0.4, 36)
    for tier in range(3):
        y = -199 + tier * 4
        box("Basalt", 755, y, 0, 39 - tier * 5, 4, 68 - tier * 12)
        box("Brass", 755, y + 1.8, 0, 39.5 - tier * 5, 0.34, 68.5 - tier * 12)
        for z in range(-30 + tier * 6, 31 - tier * 6, 3):
            box("Verdigris", 735.3 + tier * 2.5, y, z, 0.6, 3.8, 1.2)
            box("Amber", 734.9 + tier * 2.5, y, z, 0.2, 2.35, 0.32)
    for j in range(-4, 5):
        height = 9 - abs(j) * 1.7
        box("Verdigris", 749, -189 + height / 2, j * 1.6, 4, height, 1.5)
        box("Opal", 746.9, -189 + height / 2, j * 1.6, 0.25, height, 0.22)

if __name__ == "__main__":
    # Generated with make director. Keep Python and NumPy out of render workers.
    materials = {"Basalt":"BASALT,0","Verdigris":"BRONZE,0","Brass":"BRASS,0","Amber":"GLOW,9","Opal":"GLOW,2"}
    def emit(mat,x,y,z,sx,sy,sz,angle=0):
        values = ",".join(format(v,".9g") for v in (x,y,z,sx,sy,sz,angle))
        print("{" + materials[mat] + "," + values + "},")
    station_boxes(emit)
