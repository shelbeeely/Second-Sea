"""Export the Lighthouse surface assembly for the production tracer."""

import argparse
from pathlib import Path

import numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components

from director.lighthouse import decode, rotation

# Source X faces the sea stairs. Pin the optic to the film origin and
# keep the sea plane fixed, using one scale for all three axes.
LAMP = np.array([-2072.0, -4676.0, 7361.0])
SCALE = 368 / LAMP[2]
GROUPS = {
    "stone": "Rotunda01 RotundaStairs TowerCap OutsideTowerPost TowerInsideFrames TowerInsideRims Gate_01_Frame Gate_01_FencePost",
    "bronze": "statue OutsideRail RotundaRailingOutside01 ExteriorPlaques TowerTopSextant Gate_02 Gate_01",
    "brass": "Medallion_Art Medallion_02 BrassPost",
    "lamp": "WallLamp light_freestanding",
}
FINISH = {key: i for i, names in enumerate(GROUPS.values()) for key in names.split()}


def remove_globe(points, faces):
    # The statue includes a solid globe. Only remove its connected shell,
    # keeping the halo, raised arms, feathers and plinth.
    unique, index = np.unique(points.round(1), axis=0, return_inverse=True)
    edges = index.ravel()[faces]
    graph = coo_matrix(
        (np.ones(edges.size), (edges.ravel(), np.roll(edges, 1, axis=1).ravel())),
        shape=(len(unique), len(unique)),
    )
    count, labels = connected_components(graph, directed=False)
    for k in range(count):
        v = unique[labels == k]
        if (
            np.allclose(np.ptp(v, axis=0), [480, 422, 482], atol=3)
            and np.linalg.norm((v.min(0) + v.max(0)) / 2 - LAMP) < 3
        ):
            return faces[labels[edges[:, 0]] != k]
    raise ValueError("Unexpected statue optic")


def export(source, output):
    actors, meshes, _ = decode(source.read_bytes())
    chunks = []
    parts = set()
    for a in actors:
        if not a["mesh"] or a["hidden"]:
            continue
        name, vertices, _, faces, _ = meshes[a["mesh"]]
        if name not in FINISH:
            continue
        world = vertices @ rotation(a["rotation"]) * a["scale"] + a["location"]
        center = world.mean(0)
        if np.linalg.norm(center[:2] - LAMP[:2]) > 1650 or center[2] < 0:
            continue
        if name == "statue":
            faces = remove_globe(world, faces)
        parts.add(name)
        # Rotate the whole assembly so the wing span faces the film camera.
        v = (world - LAMP)[:, [0, 2, 1]] * [SCALE, SCALE, -SCALE]
        xyz = v[faces].reshape(-1, 9)
        chunks.append(np.column_stack((np.full(len(faces), FINISH[name]), xyz)))
    if (
        not {
            "statue",
            "TowerCap",
            "OutsideTowerPost",
            "RotundaStairs",
            "ExteriorPlaques",
        }
        <= parts
    ):
        raise ValueError("Missing lighthouse exterior")
    data = np.concatenate(chunks)
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("x") as f:
        f.write(f"coast1 {len(data)}\n")
        np.savetxt(f, data, fmt=["%d"] + ["%.8g"] * 9)
    print(len(chunks), "placements,", len(data), "triangles", sorted(parts))


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("source", type=Path)
    p.add_argument("output", type=Path)
    args = p.parse_args()
    export(args.source, args.output)
