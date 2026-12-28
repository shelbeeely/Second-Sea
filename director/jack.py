import bpy as b, numpy as np, xml.etree.ElementTree as ET, os, math
from mathutils import Matrix, Vector
from math import exp

b.ops.wm.read_factory_settings(use_empty=True)
s = b.context.scene
r = ET.parse("JackRyan.dae").getroot()
for e in r.iter():
    e.tag = e.tag.split("}")[-1]


def floats(x):
    return np.fromstring(x.text, sep=" ")


def ints(x):
    return np.fromstring(x.text, sep=" ", dtype=int)


scale = 0.66


def convert(v):
    return Vector((v[1], -v[0], v[2])) * scale


skin = r.find(".//skin")
names = skin.find(".//Name_array").text.split()
heads = {
    k: convert(np.linalg.inv(m)[:3, 3])
    for k, m in zip(names, floats(skin.find(".//float_array")).reshape(-1, 4, 4))
}
b.ops.object.armature_add(enter_editmode=True)
rig = b.context.object
rig.name = "Jack"
bones = rig.data.edit_bones
bones.remove(bones[0])
for j in r.findall('.//node[@type="JOINT"]'):
    name = j.get("sid")
    bone = bones.new(name)
    bone.head = heads[name]
    kids = [heads[k.get("sid")] for k in j.findall("node") if k.get("sid") in heads]
    tail = next((k for k in kids if (k - bone.head).length > 0.001), None)
    if tail is None:
        tail = bone.head + Vector((0, 0, 0.02))
    bone.tail = tail
for j in r.findall('.//node[@type="JOINT"]'):
    for k in j.findall("node"):
        if k.get("sid") in heads:
            bones[k.get("sid")].parent = bones[j.get("sid")]
# Parallel deformation bones keep the imported hierarchy intact.
twists = {}
for side in "LR":
    for start, end in [
        ("Upperarm", "Forearm1"),
        ("Forearm1", "Palm"),
        ("Thigh", "Calf"),
        ("Calf", "Foot"),
    ]:
        prefix = "GenericHuman" + side
        key = prefix + start
        axis = heads[prefix + end] - heads[key]
        helper = bones.new(key + "Twist")
        helper.parent = bones[key]
        helper.head = heads[key] + 0.4 * axis
        helper.tail = heads[key] + axis
        twists[key] = axis
b.ops.object.mode_set(mode="OBJECT")
objects = []
for name, mesh, ctrl in zip(
    ["Body", "Head"], r.findall(".//geometry/mesh"), r.findall(".//skin")
):
    xyz, norm, uv = [
        floats(a).reshape(-1, w)
        for a, w in zip(mesh.findall(".//float_array"), [3, 3, 2])
    ]
    faces = ints(mesh.find("triangles/p")).reshape(-1, 3)
    v = xyz[faces]
    dot = (np.cross(v[:, 1] - v[:, 0], v[:, 2] - v[:, 0]) * norm[faces[:, 0]]).sum()
    if dot < 0:
        faces = faces[:, ::-1]
    m = b.data.meshes.new(name)
    m.from_pydata([convert(x) for x in xyz], [], faces.tolist())
    m.update()
    o = b.data.objects.new(name, m)
    s.collection.objects.link(o)
    objects.append(o)
    for f in m.polygons:
        f.use_smooth = True
    u = m.uv_layers.new()
    for l in m.loops:
        u.data[l.index].uv = uv[l.vertex_index]
    mat = b.data.materials.new(name)
    mat.use_nodes = True
    tree = mat.node_tree
    bs = tree.nodes.get("Principled BSDF")
    tex = tree.nodes.new("ShaderNodeTexImage")
    tex.image = b.data.images.load(os.path.abspath("Male" + name + "Jack_DIFF.png"))
    tree.links.new(tex.outputs[0], bs.inputs["Base Color"])
    bs.inputs["Roughness"].default_value = 0.55
    m.materials.append(mat)
    weights = floats(ctrl.findall(".//float_array")[1])
    groups = [
        o.vertex_groups.new(name=n) for n in ctrl.find(".//Name_array").text.split()
    ]
    vw = ctrl.find("vertex_weights")
    idx = ints(vw.find("v")).reshape(-1, 2)
    off = 0
    for i, count in enumerate(ints(vw.find("vcount"))):
        for g, w in idx[off : off + count]:
            groups[g].add([i], weights[w], "REPLACE")
        off += count
    if name == "Body":
        for key, axis in twists.items():
            helper = o.vertex_groups.new(name=key + "Twist")
            sources = [o.vertex_groups[key]]
            if "arm" in key:
                sources.append(o.vertex_groups[key.rstrip("1") + "2"])
            for v in m.vertices:
                u = (v.co - heads[key]).dot(axis) / axis.length_squared
                mix = 0.8 * max(0, min(1, (u - 0.18) / 0.7))
                if not mix:
                    continue
                weights_here = {g.group: g.weight for g in v.groups}
                for source in sources:
                    w = weights_here.get(source.index, 0)
                    if w:
                        source.add([v.index], w * (1 - mix), "REPLACE")
                        helper.add([v.index], w * mix, "ADD")
            assert any(
                g.group == helper.index and g.weight > 0.01
                for v in m.vertices
                for g in v.groups
            ), key
    o.parent = rig
    o.modifiers.new("Skin", "ARMATURE").object = rig
    if name == "Head":
        o.shape_key_add(name="Basis")
        key = o.shape_key_add(name="Portrait")
        for i, (x, y, z) in enumerate(xyz):

            def bell(c, w):
                return exp(-(((z - c) / w) ** 2))

            front = min(1, max(0, (x + 0.005) / 0.09))
            # Broader jaw and temples, fuller chin, softer mouth corners and lower crown.
            h = y * (1 + 0.018 * bell(2.413, 0.069) + 0.065 * bell(2.61, 0.09))
            h += y * front * (0.10 * bell(2.56, 0.032) + 0.09 * bell(2.449, 0.016))
            h += y * 0.155 * bell(2.50, 0.025) * exp(-((y / 0.032) ** 2)) * front
            a = (
                z
                - 0.015 * min(1, max(0, (z - 2.66) / 0.097))
                + 0.003 * bell(2.445, 0.014) * min(1, abs(y) / 0.045) * front
            )
            d = x + front * (0.006 * bell(2.39, 0.035) - 0.006 * bell(2.50, 0.025))
            key.data[i].co = convert((d, h, a))
        key.value = 1
        col = m.color_attributes.new(name="Tone", type="FLOAT_COLOR", domain="POINT")
        vc = tree.nodes.new("ShaderNodeVertexColor")
        vc.layer_name = "Tone"
        mix = tree.nodes.new("ShaderNodeMixRGB")
        mix.blend_type = "MULTIPLY"
        mix.inputs[0].default_value = 1
        tree.links.new(vc.outputs[0], mix.inputs[1])
        tree.links.new(tex.outputs[0], mix.inputs[2])
        tree.links.new(mix.outputs[0], bs.inputs["Base Color"])
        for i, (x, y, z) in enumerate(xyz):
            u1, v1 = uv[i]
            v1 = 2 - v1
            brow = (
                exp(-(((z - 2.588) / 0.011) ** 2) - ((abs(y) - 0.054) / 0.046) ** 4)
                if x > 0.103
                else 0
            )
            hair = (
                z > 2.675
                or (z > 2.577 and x < 0.014)
                or (z > 2.59 and x < 0.084)
                or (z > 2.59 and abs(y) > 0.10 and x < 0.061)
            )
            eye = v1 > 0.79 and u1 > 0.8 and z > 2.53
            tone = (
                (0.12, 0.10, 0.084)
                if hair
                else (
                    (0.49, 0.34, 0.25)
                    if eye
                    else (1 - 0.77 * brow, 1 - 0.81 * brow, 1 - 0.83 * brow)
                )
            )
            col.data[i].color = (*tone, 1)
            if z > 2.67:
                k = key.data[i].co
                k.z += (
                    0.010
                    * min(1, (z - 2.67) / 0.052)
                    * exp(-(((y + 0.046) / 0.062) ** 2))
                )
                k.y -= 0.008 * min(1, (z - 2.67) / 0.06)
s.render.engine = "CYCLES"
s.cycles.samples = 28
s.cycles.use_denoising = False
s.world = b.data.worlds.new("Studio")
s.world.color = (0.24, 0.26, 0.3)
center = Vector((0, -0.02, 1.682))


def aim(o):
    o.rotation_euler = (center - o.location).to_track_quat("-Z", "Y").to_euler()


b.ops.object.camera_add(location=(0, -2, 1.67))
s.camera = b.context.object
aim(s.camera)
s.camera.data.type = "ORTHO"
s.camera.data.ortho_scale = 0.344
for pos, power in [
    ((-0.7, -0.85, 2.35), 14),
    ((0.9, -0.75, 1.78), 7),
    ((0.22, 0.45, 2.25), 18),
]:
    b.ops.object.light_add(type="AREA", location=pos)
    o = b.context.object
    o.data.energy = power
    o.data.size = 0.65
    aim(o)
s.render.resolution_x = 410
s.render.resolution_y = 480


def render(file):
    s.render.filepath = os.path.abspath(file + ".png")
    b.ops.render.render(write_still=True)


render("face")
s.camera.location = (1.08, -2, 1.675)
aim(s.camera)
render("three")
b.ops.object.select_all(action="DESELECT")
for o in [rig] + objects:
    o.select_set(True)
b.context.view_layer.objects.active = rig
b.ops.export_scene.gltf(
    filepath="Jack-Portrait.glb",
    use_selection=True,
    export_vertex_color="ACTIVE",
    export_all_influences=True,
    export_animations=False,
)
import struct
from math import sin, cos


def bend(name, angle, axis):
    bone = rig.pose.bones["GenericHuman" + name]
    mat = bone.matrix.copy()
    transform = Matrix.Rotation(angle, 4, axis) @ mat
    transform.translation = mat.translation
    bone.matrix = transform
    b.context.view_layer.update()


def pose(t):
    for bone in rig.pose.bones:
        bone.matrix_basis = Matrix.Identity(4)
    b.context.view_layer.update()

    # Curl on impact, recover one shoulder, then let the other hand catch up.
    def pulse(center, width):
        return exp(-(((t - center) / width) ** 2))

    curl = pulse(0.34, 0.64) + 0.68 * pulse(2.25, 0.52)
    bend("Spine2", 0.37 * curl - 0.12, "X")
    bend("Spine2", 0.35 * sin(1.87 * t + 0.42), "Z")
    bend("Head", 0.28 * curl - 0.22, "X")
    bend("Head", 0.46 * sin(1.65 * t - 0.7), "Z")

    def aim_segment(start, end, direction):
        parent = rig.pose.bones["GenericHuman" + side + start]
        child = rig.pose.bones["GenericHuman" + side + end]
        q = (child.head - parent.head).rotation_difference(Vector(direction))
        mat = parent.matrix.copy()
        result = q.to_matrix().to_4x4() @ mat
        result.translation = mat.translation
        parent.matrix = result
        b.context.view_layer.update()

    for side, sign in [("L", 1), ("R", -1)]:
        reach = pulse(1.37 if sign == 1 else 3.23, 0.61)
        pull = pulse(2.02 if sign == 1 else 3.97, 0.48)
        lag = pulse(1.57 if sign == 1 else 3.46, 0.66)
        aim_segment(
            "Upperarm",
            "Forearm1",
            (
                sign * (0.32 + 0.48 * pull),
                -0.33 - 0.65 * reach + 0.52 * pull,
                -0.86 + 1.7 * reach + 0.42 * curl,
            ),
        )
        aim_segment(
            "Forearm1",
            "Palm",
            (
                sign * (-0.64 + 0.68 * lag + 0.38 * pull),
                -0.83 + 0.36 * lag,
                0.4 + 0.68 * lag - 1.2 * pull,
            ),
        )
        bend(side + "Palm", sign * 0.23 * sin(3 * t), "Z")
        kick = 0.5 + 0.5 * sin(3.27 * t + sign * 1.57 + 0.36 * sin(2 * t))
        bend(side + "Thigh", -sign * (0.12 + 0.24 * kick), "Y")
        bend(side + "Thigh", -0.12 + 0.98 * kick + 0.65 * curl, "X")
        bend(side + "Calf", -0.33 - 0.92 * kick - 0.47 * curl, "X")
        bend(side + "Foot", -0.36 - 0.24 * kick, "X")
        for part, angle in [
            ("Upperarm", 0.26 * reach - 0.15 * pull),
            ("Forearm1", 0.41 * sin(2.6 * t + sign)),
            ("Thigh", 0.19 * kick),
            ("Calf", -0.16 * kick),
        ]:
            bone = rig.pose.bones["GenericHuman" + side + part + "Twist"]
            bone.rotation_mode = "XYZ"
            bone.rotation_euler.y = sign * angle
    b.context.view_layer.update()


def posed():
    for obj in objects:
        ev = obj.evaluated_get(b.context.evaluated_depsgraph_get())
        mesh = ev.to_mesh()
        v = np.empty(len(mesh.vertices) * 3, np.float32)
        mesh.vertices.foreach_get("co", v)
        ev.to_mesh_clear()
        yield v.reshape(-1, 3)[:, [0, 2, 1]] * [10, 10, -10] - [0, 9.35, 0]


tri = []
off = 0
for obj in objects:
    tri.extend([[n + off for n in f.vertices] for f in obj.data.polygons])
    off += len(obj.data.vertices)
with open("swimmer.bin", "wb") as f:
    f.write(struct.pack("<4sIII", b"SSJ1", off, len(tri), 61))
    f.write(np.array(tri, "<u2").tobytes())
    for i in range(61):
        pose(i / 10)
        arr = np.vstack(list(posed()))
        assert abs(arr).max() < 16
        f.write(np.rint(arr * 2000).astype("<i2").tobytes())
pose(1.9)
center = Vector((0, 0, 1.0))
s.camera.location = (0, -4, 1)
s.camera.data.ortho_scale = 2.1
aim(s.camera)
render("swim")

# Author a separate editable action after baking, so F-curves cannot change SSJ1.
s.render.fps = 10
s.frame_start = 0
s.frame_end = 60
for i in range(61):
    pose(i / 10)
    for bone in rig.pose.bones:
        prop = (
            "rotation_quaternion"
            if bone.rotation_mode == "QUATERNION"
            else "rotation_euler"
        )
        bone.keyframe_insert(data_path=prop, frame=i)
rig.animation_data.action.name = "Recovery"
s.frame_set(0)
b.ops.export_scene.gltf(
    filepath="Jack-Recovery.glb",
    use_selection=True,
    export_vertex_color="ACTIVE",
    export_all_influences=True,
    export_animations=True,
    export_animation_mode="ACTIVE_ACTIONS",
)
