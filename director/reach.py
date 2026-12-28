"""Bake five reach poses from the supplied XR hand in Blender background mode."""

import sys
import struct
import bpy
from mathutils import Matrix

source, output = sys.argv[sys.argv.index("--") + 1 :]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=source)
obj = bpy.data.objects["Do_HandObject"]
rig = obj.find_armature()
rig.animation_data_clear()
for bone in rig.pose.bones:
    bone.matrix_basis = Matrix.Identity(4)
bpy.context.view_layer.update()
# Map the thumb toward screen right, fingertips up and palm away from camera.
basis = Matrix(((0, 1, 0), (0, 0, 1), (-1, 0, 0)))
wrist = rig.matrix_world @ rig.pose.bones["midd_meta"].head
data = bytearray(b"SSH1")
for step in range(5):
    bend = step / 4
    for bone in rig.pose.bones:
        bone.matrix_basis = Matrix.Identity(4)
    bpy.context.view_layer.update()
    for digit, spread, delay in zip(
        ("pinky", "ring", "midd", "index", "thumb"),
        (0.11, 0.055, 0, -0.09, -0.19),
        (0.22, 0.13, 0, 0.08, 0.06),
    ):
        for joint, amount in zip(("prox", "midd", "dist"), (0.30, 0.56, 0.32)):
            if digit == "thumb" and joint == "midd":
                continue
            bone = rig.pose.bones[digit + "_" + joint]
            turn = spread * (1 - bend) if joint == "prox" else 0
            curl = amount * (bend + delay + 0.08)
            world = rig.matrix_world @ bone.matrix
            rot = Matrix.Rotation(turn, 4, "X") @ Matrix.Rotation(curl, 4, "Y")
            posed = rot @ world
            posed.translation = world.translation
            bone.matrix = rig.matrix_world.inverted() @ posed
            bpy.context.view_layer.update()
    evaluated = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    mesh = evaluated.to_mesh()
    mesh.calc_loop_triangles()
    topology = [tuple(t.vertices) for t in mesh.loop_triangles]
    if step == 0:
        faces = topology
        data += struct.pack("<II", len(mesh.vertices), len(faces))
        for face in faces:
            data += struct.pack("<3I", *face)
    assert faces == topology
    normal = evaluated.matrix_world.to_3x3().inverted().transposed()
    for v in mesh.vertices:
        p = basis @ (evaluated.matrix_world @ v.co - wrist) * 0.102
        n = basis @ (normal @ v.normal).normalized()
        data += struct.pack("<6f", *p, *n)
    evaluated.to_mesh_clear()
with open(output, "xb") as f:
    f.write(data)
