"""Blender -> Unreal pipeline probe: a throwaway skinned shape, exported as FBX and GLB.

Tool test prepared before the jam (Official Rules 7h). The shape is a test object, never game
content: a 2 m column on a 4-bone chain, one side arm on +X and a small "nose" on -Y (Blender's
front), so scale, handedness, facing, hierarchy, skin weights and animation can all be checked
after import. A truth file records what Unreal should end up with.

  blender.exe --background --factory-startup --python tools/blender/pipeline_probe.py -- <out_dir>

Writes probe.fbx, probe.glb, probe_truth.json and probe_blender.png into <out_dir>.
"""
import json
import math
import os
import sys

import bpy
from mathutils import Vector

out_dir = sys.argv[sys.argv.index("--") + 1] if "--" in sys.argv else os.getcwd()
os.makedirs(out_dir, exist_ok=True)

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = "METRIC"
scene.unit_settings.scale_length = 1.0
scene.render.fps = 30
scene.frame_start, scene.frame_end = 1, 31


def material(name, rgb):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*rgb, 1.0)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*rgb, 1.0)
    return mat


def box(verts, faces, lo, hi, cuts_z=1, mat_index=0, mats=None):
    """Append an axis-aligned box to verts/faces, sliced into cuts_z segments along Z."""
    (x0, y0, z0), (x1, y1, z1) = lo, hi
    base = len(verts)
    for i in range(cuts_z + 1):
        z = z0 + (z1 - z0) * i / cuts_z
        verts += [(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)]
    for i in range(cuts_z):
        a, b = base + 4 * i, base + 4 * (i + 1)
        for k in range(4):
            faces.append((a + k, a + (k + 1) % 4, b + (k + 1) % 4, b + k))
            mats.append(mat_index)
    faces.append((base + 3, base + 2, base + 1, base))
    mats.append(mat_index)
    top = base + 4 * cuts_z
    faces.append((top, top + 1, top + 2, top + 3))
    mats.append(mat_index)
    return range(base, len(verts))


# --- mesh: column (0.3 x 0.3 x 2.0 m), arm on +X, nose on -Y -------------------------------
verts, faces, face_mats = [], [], []
column = box(verts, faces, (-0.15, -0.15, 0.0), (0.15, 0.15, 2.0), cuts_z=16, mat_index=0, mats=face_mats)
arm = box(verts, faces, (0.15, -0.07, 1.43), (0.75, 0.07, 1.57), cuts_z=1, mat_index=1, mats=face_mats)
nose = box(verts, faces, (-0.05, -0.30, 1.85), (0.05, -0.15, 1.95), cuts_z=1, mat_index=1, mats=face_mats)

mesh = bpy.data.meshes.new("ProbeMesh")
mesh.from_pydata(verts, [], faces)
mesh.materials.append(material("M_Probe_Body", (0.55, 0.57, 0.60)))
mesh.materials.append(material("M_Probe_Mark", (1.0, 0.35, 0.05)))
for poly, index in zip(mesh.polygons, face_mats):
    poly.material_index = index
mesh.update()
body = bpy.data.objects.new("Probe", mesh)
scene.collection.objects.link(body)

# --- armature: root > seg_01 > seg_02 > seg_03, and arm_L off seg_02 ------------------------
BONES = [  # name, parent, head, tail (Blender world, metres)
    ("root", None, (0, 0, 0.0), (0, 0, 0.5)),
    ("seg_01", "root", (0, 0, 0.5), (0, 0, 1.0)),
    ("seg_02", "seg_01", (0, 0, 1.0), (0, 0, 1.5)),
    ("seg_03", "seg_02", (0, 0, 1.5), (0, 0, 2.0)),
    ("arm_L", "seg_02", (0.15, 0, 1.5), (0.75, 0, 1.5)),
]
arm_data = bpy.data.armatures.new("Armature")
rig = bpy.data.objects.new("Armature", arm_data)  # this exact name lets Unreal drop the node as a root bone
scene.collection.objects.link(rig)
bpy.context.view_layer.objects.active = rig
bpy.ops.object.mode_set(mode="EDIT")
for name, parent, head, tail in BONES:
    bone = arm_data.edit_bones.new(name)
    bone.head, bone.tail = head, tail
    if parent:
        bone.parent = arm_data.edit_bones[parent]
        bone.use_connect = name != "arm_L"
bpy.ops.object.mode_set(mode="OBJECT")

# --- skin: column blends along Z across the chain; arm and nose are rigid --------------------
groups = {name: body.vertex_groups.new(name=name) for name, *_ in BONES}
chain = [("root", 0.25), ("seg_01", 0.75), ("seg_02", 1.25), ("seg_03", 1.75)]  # bone centres
for index in column:
    z = verts[index][2]
    weights = {name: max(0.0, 1.0 - abs(z - centre) / 0.5) for name, centre in chain}
    if z <= 0.25:
        weights = {"root": 1.0}
    if z >= 1.75:
        weights = {"seg_03": 1.0}
    total = sum(weights.values())
    for name, weight in weights.items():
        if weight > 0:
            groups[name].add([index], weight / total, "REPLACE")
groups["arm_L"].add(list(arm), 1.0, "REPLACE")
groups["seg_03"].add(list(nose), 1.0, "REPLACE")
body.parent = rig
body.modifiers.new("Armature", "ARMATURE").object = rig

# --- animation "Bend": the chain leans toward the nose (-Y), the arm lifts; peak at frame 16 ---
PEAK = {"seg_01": (20, 0, 0), "seg_02": (20, 0, 0), "seg_03": (20, 0, 0), "arm_L": (0, 0, 40)}
for pose_bone in rig.pose.bones:
    pose_bone.rotation_mode = "XYZ"
for frame, scale in ((1, 0.0), (16, 1.0), (31, 0.0)):
    for name, degrees in PEAK.items():
        pose_bone = rig.pose.bones[name]
        pose_bone.rotation_euler = [math.radians(d) * scale for d in degrees]
        pose_bone.keyframe_insert("rotation_euler", frame=frame)
if rig.animation_data and rig.animation_data.action:
    rig.animation_data.action.name = "Bend"

# --- truth: what Unreal should show (Blender metres, Z up, front = -Y) ----------------------
def snapshot(frame):
    scene.frame_set(frame)
    bpy.context.view_layer.update()
    deps = bpy.context.evaluated_depsgraph_get()
    posed = body.evaluated_get(deps)
    points = [posed.matrix_world @ v.co for v in posed.to_mesh().vertices]
    lo = [min(p[i] for p in points) for i in range(3)]
    hi = [max(p[i] for p in points) for i in range(3)]
    posed.to_mesh_clear()
    bones = {}
    for pose_bone in rig.pose.bones:
        head = rig.matrix_world @ pose_bone.head
        tail = rig.matrix_world @ pose_bone.tail
        bones[pose_bone.name] = {"head": [round(c, 5) for c in head], "tail": [round(c, 5) for c in tail]}
    return {"frame": frame, "bounds_min": [round(c, 5) for c in lo], "bounds_max": [round(c, 5) for c in hi], "bones": bones}


truth = {
    "units": "metres, Blender axes (Z up, character front = -Y, character left = +X)",
    "expect_in_unreal": "centimetres; (x, y, z) -> (100x, -100y, 100z); front becomes +Y",
    "hierarchy": {name: parent for name, parent, *_ in BONES},
    "vertex_count": len(verts),
    "fps": scene.render.fps,
    "rest": snapshot(1),
    "peak": snapshot(16),
}
with open(os.path.join(out_dir, "probe_truth.json"), "w", encoding="utf-8") as handle:
    json.dump(truth, handle, indent=1)

# --- a picture of the peak pose, to set beside Unreal's -------------------------------------
scene.frame_set(16)
cam_data = bpy.data.cameras.new("ProbeCam")
cam = bpy.data.objects.new("ProbeCam", cam_data)
scene.collection.objects.link(cam)
cam.location = (3.2, -3.6, 1.6)
direction = Vector((0.2, 0.0, 1.0)) - cam.location
cam.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
scene.camera = cam
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.light = "STUDIO"
scene.display.shading.color_type = "MATERIAL"
scene.render.resolution_x, scene.render.resolution_y = 960, 720
scene.render.filepath = os.path.join(out_dir, "probe_blender.png")
try:
    bpy.ops.render.render(write_still=True)
except Exception as err:  # a render is a nicety here; the exports are the test
    print("render skipped:", err)

# --- exports ---------------------------------------------------------------------------------
scene.frame_set(1)
bpy.ops.object.select_all(action="DESELECT")
body.select_set(True)
rig.select_set(True)
bpy.context.view_layer.objects.active = rig

bpy.ops.export_scene.fbx(
    filepath=os.path.join(out_dir, "probe.fbx"),
    use_selection=True, object_types={"ARMATURE", "MESH"},
    apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
    axis_forward="-Z", axis_up="Y", use_space_transform=True, bake_space_transform=False,
    mesh_smooth_type="FACE", use_mesh_modifiers=True,
    add_leaf_bones=False, primary_bone_axis="Y", secondary_bone_axis="X",
    use_armature_deform_only=True, armature_nodetype="NULL",
    bake_anim=True, bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False,
    bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True,
    bake_anim_step=1.0, bake_anim_simplify_factor=0.0,
)
bpy.ops.export_scene.gltf(
    filepath=os.path.join(out_dir, "probe.glb"),
    export_format="GLB", use_selection=True, export_yup=True, export_apply=False,
    export_skins=True, export_def_bones=True, export_animations=True,
    export_animation_mode="ACTIONS", export_force_sampling=True, export_optimize_animation_size=False,
    export_anim_slide_to_zero=True,  # without this the clip starts one frame late in Unreal
    export_materials="EXPORT",
)
print("PROBE DONE", sorted(os.listdir(out_dir)))
