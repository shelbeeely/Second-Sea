"""Convert the editable V4 Blender rig to the native SSJ2 CPU skin cache.

blender -b Underwater_Rig.blend --python-exit-code 1 -P director/prepare_recovery_v4.py -- assets/underwater_v4.bin.xz
"""
import bpy
import lzma
import struct
import sys
from pathlib import Path
import numpy as np
from mathutils import Matrix

out = Path(sys.argv[sys.argv.index("--") + 1])
scene = bpy.context.scene
arm = bpy.data.objects["BodyRig"]
bones = list(arm.data.bones)
names = [b.name for b in bones]
root = arm.pose.bones["GenMaleRoot"]
hip = arm.data.bones["GenericHumanPelvis"].head_local
head = names.index("GenericHumanHead")
assert len(bones) == 69 and scene.render.fps == 120
assert scene.frame_start == 1 and scene.frame_end == 769
# Source +X forward, +Y left, +Z up; native +X left, +Y up, +Z forward.
# Strip the clip's rigid root; the film already stages the pelvis and roll.
frame = Matrix(((0,10,0,0),(0,0,10,0),(10,0,0,0),(0,0,0,1)))
frame.translation = -(frame.to_3x3() @ hip)
inv = frame.inverted()
objects = [bpy.data.objects[name] for name in ("Clothed body", "Head (unanimated)")]
vertices, faces, flags = [], [], []
arm_influence, hand_influence = [], []
offset = 0
def i16(values, scale):
    q = np.rint(np.asarray(values) * scale)
    if not np.isfinite(q).all() or abs(q).max() > 32767:
        raise ValueError("SSJ2 coordinate overflow")
    return q.astype("<i2").tobytes()

for obj in objects:
    assert max(abs(x) for row in (obj.matrix_world - arm.matrix_world) for x in row) < 1e-5
    for v in obj.data.vertices:
        influences = sorted(((float(g.weight), names.index(obj.vertex_groups[g.group].name))
                             for g in v.groups if g.weight > 1e-7), reverse=True)
        assert 1 <= len(influences) <= 5
        w = np.array([p[0] for p in influences])
        q = np.rint(w / w.sum() * 65535).astype(int)
        q[0] += 65535 - q.sum()
        assert min(q) >= 0 and sum(q) == 65535
        jj = [p[1] for p in influences]
        arm_influence.append(sum(a for a,j in influences if any(k in names[j] for k in ("Upperarm","Forearm","Collarbone","Palm","Digit","ANAT_"))))
        hand_influence.append(sum(a for a,j in influences if any(k in names[j] for k in ("Palm","Digit","ANAT_"))))
        p = frame @ v.co
        vertices.append(i16(p,1000) + struct.pack("<5H5BB", *(q.tolist()+[0]*(5-len(q))), *(jj+[0]*(5-len(jj))), 0))
    for poly in obj.data.polygons:
        face = tuple(i + offset for i in poly.vertices)
        assert len(face) == 3
        # First-person arms derive from the exact same pose (no head or torso).
        arms = all(arm_influence[i] >= .50 for i in face) and offset == 0
        skin = offset != 0 or all(hand_influence[i] >= .75 for i in face)
        faces.append(face); flags.append(int(arms) | (int(skin) << 1))
    offset += len(obj.data.vertices)
assert offset == 7116 and len(faces) == 12576
assert sum(f & 1 != 0 for f in flags) > 500
header = struct.pack("<4s6I", b"SSJ2", offset, len(faces), 769, 120, len(names), head)
packet = bytearray(header)
packet.extend(np.asarray(faces, dtype="<u2").tobytes())
packet.extend(bytes(flags))
packet.extend(b"".join(vertices))
prev = None
for f in range(1, 770):
    scene.frame_set(f); bpy.context.view_layer.update()
    delta = root.matrix @ root.bone.matrix_local.inverted()
    undo = delta.inverted()
    quats = []
    for j, bone in enumerate(bones):
        pb = arm.pose.bones[bone.name]
        m = frame @ undo @ pb.matrix @ bone.matrix_local.inverted() @ inv
        q = m.to_quaternion().normalized()
        if prev is not None and q.dot(prev[j]) < 0:
            q.negate()
        quats.append(q)
        packet.extend(i16(q,32767))
        packet.extend(i16(m.translation,1000))
    prev = quats
out.parent.mkdir(parents=True, exist_ok=True)
out.write_bytes(lzma.compress(packet, preset=6))
print("SSJ2", len(packet), "bytes, compressed", out.stat().st_size,
      "vertices", offset, "faces", len(faces), "arm faces", sum(f&1!=0 for f in flags),
      "bones", len(names), "samples", 769)
