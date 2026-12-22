"""Blender Newton particles for the breaking sheet of water under the whale."""
from pathlib import Path
import sys
import bpy
import numpy as np

root = Path(sys.argv[sys.argv.index("--") + 1])
scene = bpy.context.scene
scene.render.fps = 24
bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete(use_global=False)
bpy.ops.mesh.primitive_plane_add(size=2)
o = bpy.context.object
o.scale = (1.89, .51, 1)
bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
bpy.ops.object.particle_system_add()
system = o.particle_systems[0]
system.seed = 104
ps = system.settings
ps.physics_type = "NEWTON"
ps.integrator = "RK4"
ps.distribution = "RAND"
ps.frame_start = 9
ps.frame_end = 116
ps.lifetime = 84
ps.count = 85000
ps.normal_factor = 7.15
ps.object_align_factor = (-.25, 0, 0)
ps.factor_random = 7.25
ps.damping = .08
ps.size_random = .92
pos = np.empty((ps.count, 3), dtype="<f4")
vel = np.empty_like(pos)
birth = np.empty(ps.count, dtype="<f4")
size = np.empty_like(birth)
for frame in range(1, 181):
    scene.frame_set(frame)
    graph = bpy.context.evaluated_depsgraph_get()
    points = o.evaluated_get(graph).particle_systems[0].particles
    points.foreach_get("location", pos.ravel())
    points.foreach_get("velocity", vel.ravel())
    points.foreach_get("birth_time", birth)
    points.foreach_get("size", size)
    active = (birth <= frame) & (birth > frame-84) & (pos[:, 2] > 0)
    data = np.column_stack((pos[active], vel[active], birth[active], size[active]))
    data.tofile(root / f"foam{frame-1:03d}.bin")
    if frame % 40 == 0 and len(data):
        print(frame, len(data), data.max(0))
