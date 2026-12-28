"""Optional offline geometry conversion from a self-contained GLB or static mesh."""
import argparse
import json
from pathlib import Path
import math

import numpy as np
import trimesh

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("source", type=Path)
parser.add_argument("output", type=Path)
parser.add_argument("--z-up", action="store_true", help="rotate Z-up input to Y-up")
parser.add_argument("--scale", type=float, default=1, help="world units per input unit")
args = parser.parse_args()
if args.source.suffix.lower() not in {".glb", ".ply", ".stl", ".obj"}:
    parser.error("use GLB, PLY, STL or OBJ")
if args.output.suffix != ".obj" or args.output.exists():
    parser.error("provide a new .obj output path")
if not math.isfinite(args.scale) or args.scale <= 0:
    parser.error("scale must be positive")
scene = trimesh.load_scene(args.source, allow_remote=False, skip_materials=True)
mesh = scene.to_mesh()
if mesh.is_empty or not np.isfinite(mesh.vertices).all():
    parser.error("missing or invalid triangle geometry")
if args.z_up:
    mesh.apply_transform(trimesh.transformations.rotation_matrix(-math.pi/2, [1, 0, 0]))
args.output.parent.mkdir(parents=True, exist_ok=True)
with args.output.open("x") as stream:
    for x, y, z in mesh.vertices:
        stream.write(f"v {x:.9g} {y:.9g} {z:.9g}\n")
    for a, b, c in mesh.faces:
        stream.write(f"f {a+1} {b+1} {c+1}\n")
print(json.dumps(dict(id=args.output.stem, file=str(args.output.resolve()),
                      position=[0, 0, 0], yaw=0,
                      size=np.maximum(.001, mesh.extents*args.scale).tolist())))
