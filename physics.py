"""Run inside Blender. Bake only solver data, never pictures or movie frames.

    blender -b -t 6 --factory-startup -P physics.py -- build/cache

The Ocean surface has a periodic boundary. Store the first 256 x 256 samples.
Rain starts two seconds before camera roll. Every shot starts on a different
offset of one 12-second particle take. It only loops in the farewell, where the
rain has all but stopped.
"""
from pathlib import Path
import math
import sys
import time

import bpy
import numpy as np

ROOT = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
ROOT.mkdir(parents=True, exist_ok=True)
scene = bpy.context.scene
scene.render.fps = 24
scene.frame_end = 400
start = time.monotonic()


def save(path, values):
    tmp = path.with_suffix(".tmp")
    values.tofile(tmp)
    tmp.replace(path)


def rain():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    bpy.ops.mesh.primitive_plane_add(size=2, location=(2, 0, 11))
    obj = bpy.context.object
    obj.scale = (16, 10, 1)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    bpy.ops.object.particle_system_add()
    system = obj.particle_systems[0]
    system.seed = 7043
    system.point_cache.frame_end = 400
    ps = system.settings
    ps.physics_type = "NEWTON"
    ps.integrator = "RK4"
    ps.distribution = "RAND"
    ps.frame_start = 1
    ps.frame_end = 348
    ps.lifetime = 36
    ps.count = 64000
    ps.normal_factor = 0
    ps.object_align_factor = (-3.0, .35, -8.2)
    ps.factor_random = 1.45
    ps.effector_weights.gravity = .22
    ps.damping = .01
    ps.particle_size = .008
    ps.size_random = .84
    pos = np.zeros((ps.count, 3), dtype="<f4")
    vel = np.empty_like(pos)
    sizes = np.zeros((ps.count, 1), dtype="<f4")
    birth = np.empty(ps.count, dtype="<f4")
    for i in range(1, 337):
        scene.frame_set(i)
        if i < 49:
            continue
        graph = bpy.context.evaluated_depsgraph_get()
        particles = obj.evaluated_get(graph).particle_systems[0].particles
        particles.foreach_get("location", pos.ravel())
        particles.foreach_get("velocity", vel.ravel())
        particles.foreach_get("size", sizes.ravel())
        particles.foreach_get("birth_time", birth)
        visible = (birth <= i) & (birth > i - ps.lifetime) & (pos[:, 2] > -2)
        assert visible.sum() > 1000
        values = np.column_stack((pos[visible], vel[visible], sizes[visible]))
        save(ROOT / f"rain{i-49:03d}.bin", values)
    print("Particle cache", values.shape, values.mean(axis=0), "seconds", round(time.monotonic()-start, 2), flush=True)
    bpy.ops.object.delete()


def ocean():
    bpy.ops.mesh.primitive_plane_add(size=2)
    obj = bpy.context.object
    water = obj.modifiers.new("Cape swell", "OCEAN")
    water.spectrum = "PHILLIPS"
    water.viewport_resolution = 16
    water.resolution = 16
    water.wind_velocity = 10.5
    water.wave_direction = math.radians(53)
    water.wave_alignment = .32
    water.spatial_size = 58
    water.wave_scale = 1.14
    water.choppiness = .83
    water.use_normals = True
    water.random_seed = 5377
    pos = np.empty((257, 257, 3), dtype="<f4")
    normal = np.empty_like(pos)
    for frame in range(1656):
        if 144 <= frame < 252 or 360 <= frame < 864:
            continue  # Tight shots have no water plane in frame, and the clock has gaps.
        path = ROOT / f"sea{frame:04d}.bin"
        if path.exists() and path.stat().st_size == 256 * 256 * 12:
            continue
        water.time = 12 + frame / 24
        graph = bpy.context.evaluated_depsgraph_get()
        mesh = obj.evaluated_get(graph).data
        mesh.vertices.foreach_get("co", pos.ravel())
        mesh.vertices.foreach_get("normal", normal.ravel())
        # Preserve the height and both horizontal components of the normal.
        normal[:, :, 2] = pos[:, :, 2]
        save(path, np.ascontiguousarray(normal[:-1, :-1]))
        if frame % 120 == 0:
            print("Ocean", frame, normal.std(axis=(0, 1)), flush=True)


if not (ROOT / "rain287.bin").exists():
    rain()
ocean()
print("Solver bake complete in", round(time.monotonic() - start, 2), "seconds")
