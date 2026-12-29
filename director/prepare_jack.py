"""Convert the editable V4 Blender rig to the single native SSJ3 CPU rig and motion cache.

blender -b Underwater_Rig.blend --python-exit-code 1 -P director/prepare_jack.py -- assets/jack.bin.xz
"""
import bpy
import lzma
import struct
import sys
from pathlib import Path
import numpy as np
from mathutils import Matrix, Vector, Quaternion
from math import sin, cos, exp

out = Path(sys.argv[sys.argv.index("--") + 1])
scene = bpy.context.scene
arm = bpy.data.objects["BodyRig"]
bones = list(arm.data.bones)
names = [b.name for b in bones]
root = arm.pose.bones["GenMaleRoot"]
hip = arm.data.bones["GenericHumanPelvis"].head_local
head = names.index("GenericHumanHead")
wrist = names.index("GenericHumanLPalm")
assert len(bones) == 69 and scene.render.fps == 120
assert scene.frame_start == 1 and scene.frame_end == 769
# Source +X forward, +Y left, +Z up; native +X left, +Y up, +Z forward.
# Strip the clip's rigid root; the film already stages the pelvis and roll.
frame = Matrix(((0,10,0,0),(0,0,10,0),(10,0,0,0),(0,0,0,1)))
frame.translation = -(frame.to_3x3() @ hip)
inv = frame.inverted()
objects = [bpy.data.objects[name] for name in ("Clothed body", "Head (unanimated)")]
vertices, faces, flags = [], [], []
arm_influence, hand_influence, left_influence = [], [], []
offset = 0
def i16(values, scale):
    q = np.rint(np.asarray(values) * scale)
    if not np.isfinite(q).all() or abs(q).max() > 32767:
        raise ValueError("SSJ3 coordinate overflow")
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
        left_influence.append(sum(a for a,j in influences if names[j].startswith(("GenericHumanL","ANAT_L_")) and any(k in names[j] for k in ("Upperarm","Forearm","Collarbone","Palm","Digit","ANAT_"))))
        hand_influence.append(sum(a for a,j in influences if any(k in names[j] for k in ("Palm","Digit","ANAT_"))))
        p = frame @ v.co
        vertices.append(i16(p,1000) + struct.pack("<5H5BB", *(q.tolist()+[0]*(5-len(q))), *(jj+[0]*(5-len(jj))), 0))
    for poly in obj.data.polygons:
        face = tuple(i + offset for i in poly.vertices)
        assert len(face) == 3
        # First-person arms derive from the exact same pose (no head or torso).
        arms = all(arm_influence[i] >= .50 for i in face) and offset == 0
        skin = offset != 0 or all(hand_influence[i] >= .75 for i in face)
        faces.append(face); flags.append(int(arms) | (int(skin) << 1) | (int(arms and all(left_influence[i] >= .50 for i in face)) << 2))
    offset += len(obj.data.vertices)
assert offset == 7116 and len(faces) == 12576
assert sum(f & 1 != 0 for f in flags) > 500
header = struct.pack("<4s7I", b"SSJ3", offset, len(faces), 769, 120, len(names), head, wrist)
packet = bytearray(header)
packet.extend(np.asarray(faces, dtype="<u2").tobytes())
packet.extend(bytes(flags))
packet.extend(b"".join(vertices))
packet.extend(i16(frame @ bones[wrist].head_local,1000))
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
# Port the old authored motion controls, not the old mesh or skinning code.
# Source coordinates differ from the earlier animator: old (left,-forward,up).
# Evaluate all variations with this rig's bind transforms and one sampler.
P = "GenericHuman"
rest = {b.name: b.matrix_local.copy() for b in bones}
rest_inv = {n: m.inverted() for n, m in rest.items()}
def oldvector(v):
    return Vector((-v[1], v[0], v[2]))

def rotate_at(base, q):
    result = q.to_matrix().to_4x4() @ base
    result.translation = base.translation
    return result

def posed(t, surface=False):
    door = max(0,min(1,t-6)) if not surface else 0
    door = door*door*(3-2*door)
    t=min(t,6)
    pulse = lambda c, w: exp(-((t-c)/w)**2)
    curl = pulse(.34,.64)+.68*pulse(2.25,.52)
    rotations = {
        P+"Spine2": [(0.37*curl-.12,(1,0,0)),(.35*sin(1.87*t+.42),(0,0,1))],
        P+"Head": [(.28*curl-.22,(1,0,0)),(.46*sin(1.65*t-.7),(0,0,1))],
    }
    aims = {}
    for side, sign in (("L",1),("R",-1)):
        q = P+side
        reach = pulse(1.37 if sign==1 else 3.23,.61)
        pull = pulse(2.02 if sign==1 else 3.97,.48)
        lag = pulse(1.57 if sign==1 else 3.46,.66)
        aims[q+"Upperarm"] = (q+"Forearm1",oldvector((sign*(.32+.48*pull),-.33-.65*reach+.52*pull,-.86+1.7*reach+.42*curl)))
        aims[q+"Forearm1"] = (q+"Palm",oldvector((sign*(-.64+.68*lag+.38*pull),-.83+.36*lag,.4+.68*lag-1.2*pull)))
        rotations[q+"Palm"] = [(sign*.23*sin(3*t),(0,0,1))]
        kick = .5+.5*sin(3.27*t+sign*1.57+.36*sin(2*t))
        rotations[q+"Thigh"] = [(-sign*(.12+.24*kick),(0,1,0)),(-.12+.98*kick+.65*curl,(1,0,0))]
        rotations[q+"Calf"] = [(-.33-.92*kick-.47*curl,(1,0,0))]
        rotations[q+"Foot"] = [(-.36-.24*kick,(1,0,0))]
        if door and side=="R":
            for part,target in (("Upperarm",(.82,-.24,.18)),("Forearm1",(.95,-.08,.30)),("Palm",(.94,-.05,.33))):
                n=q+part
                child,d=aims.get(n,(q+"Digit31",Vector((.4,-.2,.2))))
                aims[n]=(child,d.lerp(Vector(target),door))
            rotations[q+"Palm"]=[(angle*(1-door),axis) for angle,axis in rotations[q+"Palm"]]
        if surface and side=="L":
            # The existing opening hand reaches upward; both cameras share it.
            raise_arm = max(0,min(1,(t-.25)/1.0))*max(0,min(1,(4.35-t)/.75))
            aims[q+"Upperarm"] = (q+"Forearm1",Vector((.52,.32,-.45+.55*raise_arm)))
            aims[q+"Forearm1"] = (q+"Palm",Vector((.18,.20,.92)))
            aims[q+"Palm"] = (q+"Digit31",Vector((.18,.11,.97)))
            rotations.pop(q+"Palm")
    pose = {}
    for b in bones:
        n=b.name; parent=b.parent.name if b.parent else None
        base = pose[parent] @ rest_inv[parent] @ rest[n] if parent else rest[n].copy()
        if n in aims:
            child,d = aims[n]
            local = rest_inv[n].to_3x3() @ (rest[child].translation-rest[n].translation)
            base = rotate_at(base,(base.to_3x3() @ local).rotation_difference(d))
        for angle,axis in rotations.get(n,[]):
            base = rotate_at(base,Quaternion(oldvector(axis),angle))
        if "Digit" in n or n.startswith("ANAT_"):
            if "Digit" in n:
                side=n[len(P)]; digit=int(n[-2]); part=int(n[-1])
                strength=(.15+.12*sin(1.3*t+digit*.35))*[.72,1,.58][part-1]
            else:
                _,side,_,digit=n.split("_");digit=int(digit)
                strength=.025+.018*sin(1.1*t+digit*.4)
            if surface and side=="L":
                strength*=1.2+.9*(.5-.5*sin(1.3*t-.6))
            stem=P+side+"Digit"+str(digit)
            a=rest[stem+"2"].translation-rest[stem+"1"].translation
            z=rest[stem+"3"].translation-rest[stem+"2"].translation
            axis=a.cross(z)
            if axis.length<1e-6: axis=Vector((0,1,0))
            axis=rest_inv[n].to_3x3() @ axis.normalized()
            base=base @ Quaternion(axis,strength*(.65 if digit==1 else 1)).to_matrix().to_4x4()
        pose[n]=base
    return pose

# Travel includes a one-second door reach; the surface clip is six seconds. Two additional clips at 120 Hz, with no duplicated mesh.
for surface in (False,True):
    prev=None
    for i in range(721 if surface else 841):
        pose=posed(i/120,surface); quats=[]
        for j,n in enumerate(names):
            m=frame @ pose[n] @ rest_inv[n] @ inv
            q=m.to_quaternion().normalized()
            if prev is not None and q.dot(prev[j])<0: q.negate()
            quats.append(q)
            packet.extend(i16(q,32767));packet.extend(i16(m.translation,1000))
        prev=quats
out.parent.mkdir(parents=True, exist_ok=True)
out.write_bytes(lzma.compress(packet, preset=6))
print("SSJ3", len(packet), "bytes, compressed", out.stat().st_size,
      "vertices", offset, "faces", len(faces), "arm faces", sum(f&1!=0 for f in flags),
      "bones", len(names), "samples", (769,841,721))
