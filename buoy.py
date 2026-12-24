"""Bullet rigid-body pass. Run in Blender after physics.py.

A bell buoy pivots about its waterline, driven by an animated anchor following
the ocean mesh. Its ballast puts the center of mass below the pivot. A second
body hangs from the steel frame and rings against the bell stops.
"""
from pathlib import Path
import sys
import math
import bpy
import numpy as np
from mathutils import Vector

root = Path(sys.argv[sys.argv.index("--") + 1])
sc = bpy.context.scene
sc.render.fps = 24
sc.frame_end = 240
bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete(use_global=False)


def body(name, x, z, half, kg, driven=False):
    bpy.ops.mesh.primitive_cube_add(location=(x, 0, z))
    ob = bpy.context.object
    ob.name = name
    ob.scale = half
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    bpy.ops.rigidbody.object_add()
    rigid = ob.rigid_body
    rigid.kinematic = driven
    rigid.collision_shape = "BOX"
    rigid.mass = kg
    rigid.angular_damping = .48 if kg > 5 else .16
    rigid.linear_damping = .28
    return ob


def hinge(name, a, b, x, z, limit):
    bpy.ops.object.empty_add(type="PLAIN_AXES", location=(x, 0, z), rotation=(math.pi/2, 0, 0))
    ob = bpy.context.object
    ob.name = name
    bpy.ops.rigidbody.constraint_add()
    joint = ob.rigid_body_constraint
    joint.type = "HINGE"
    joint.object1, joint.object2 = a, b
    joint.disable_collisions = True
    joint.use_limit_ang_z = True
    joint.limit_ang_z_lower = -limit
    joint.limit_ang_z_upper = limit


anchor = body("Waterline", 0, 0, (.04, .04, .04), 10, True)
float_ = body("Ballasted hull", 0, -.53, (.68, .68, .71), 320)
clapper = body("Bell tongue", 0, 1.08, (.025, .025, .19), 3)
hinge("Mooring", anchor, float_, 0, 0, .38)
hinge("Bell stops", float_, clapper, 0, 1.36, .28)
world = sc.rigidbody_world
world.substeps_per_frame = 10
world.solver_iterations = 24
world.point_cache.frame_end = 240
# Pre-roll the solver against the time-reversed lead-in, then the shot: the first six
# seconds of the storm sea, which the lens sees from this frame of the clock on.
WIDE = 720
travel = []
for i in range(1, 217):
    n = WIDE + abs(i - 73)
    wave = np.fromfile(root / f"sea{n:04d}.bin", "<f4").reshape(256, 256, 3)
    dx, dy, h = wave[131:137, 44:50].mean((0, 1))
    travel.append((-.98*dx + .32*dy, 0, .8*h))
origin = Vector(travel[0])
for i, point in enumerate(travel, 1):
    anchor.location = Vector(point) - origin
    anchor.keyframe_insert(data_path="location", frame=i)

out = []
for n in range(1, 217):
    sc.frame_set(n)
    if n >= 73:
        x, _, z = travel[n-1]
        out.append((x, z, float_.matrix_world.to_euler().y, clapper.matrix_world.to_euler().y))
arr = np.array(out, dtype="<f4")
print("Bullet motion range", arr.min(0), arr.max(0))
assert .005 < arr[:, 2].std() < .38
arr.tofile(root / "buoy.bin")
