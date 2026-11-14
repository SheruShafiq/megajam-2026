# Runs inside the editor (tools/uemcp.py py). Dumps, in engine space: each body's own reference skeleton (the mesh's,
# parent-relative), and the vertices and triangles of the pistol meshes. For the gun and pose pass (NOW.md P1).
import json
import unreal

BODIES = {
    "clydev3": "/Game/Characters/Accused/clydev3_ue/SkeletalMeshes/SK_ClydeV3",
    "axonv3c": "/Game/Characters/Brother/axonv3c_ue/SkeletalMeshes/SK_AxonV3c",
    "npc_ponytail": "/Game/Characters/Wife/npc_ponytail_ue/SkeletalMeshes/SK_NpcPonytail",
    "npc_suitw": "/Game/Characters/Wife/npc_suitw_ue/SkeletalMeshes/SK_NpcSuitW",
    "npc_suitm": "/Game/Characters/Faceless/npc_suitm_ue/SkeletalMeshes/SK_NpcSuitM",
    "npc_casual": "/Game/Characters/Faceless/npc_casual_ue/SkeletalMeshes/SK_NpcCasual",
}
GUNS = {
    "PistolClyde": "/Game/Props/Held/PistolClyde/PistolClyde/StaticMeshes/PistolClyde",
    "HeldPistol": "/Game/Props/Held/Pistol/StaticMeshes/SM_HeldPistol",
}
out = {"bodies": {}, "guns": {}}
world = unreal.EditorLevelLibrary.get_editor_world()
for key, path in BODIES.items():
    mesh = unreal.load_asset(path)
    if not mesh:
        out["bodies"][key] = None
        continue
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0, 0, -50000), unreal.Rotator(0, 0, 0))
    comp = actor.skeletal_mesh_component
    comp.set_skinned_asset_and_update(mesh)
    bones = []
    for index in range(comp.get_num_bones()):
        name = comp.get_bone_name(index)
        t = comp.get_ref_pose_transform(index)
        bones.append({"name": str(name), "parent": str(comp.get_parent_bone(name)),
                      "pos": [t.translation.x, t.translation.y, t.translation.z],
                      "rot": [t.rotation.x, t.rotation.y, t.rotation.z, t.rotation.w]})
    out["bodies"][key] = {"mesh": path, "skeleton": mesh.get_editor_property("skeleton").get_path_name(), "bones": bones}
    actor.destroy_actor()
for key, path in GUNS.items():
    sm = unreal.load_asset(path)
    if not sm:
        out["guns"][key] = None
        continue
    verts, tris = [], []
    for section in range(sm.get_num_sections(0)):
        v, t, n, uv, tan = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(sm, 0, section)
        base = len(verts)
        verts += [[p.x, p.y, p.z] for p in v]
        tris += [i + base for i in t]
    out["guns"][key] = {"verts": verts, "tris": tris}
json.dump(out, open("D:/t/gun/hands.json", "w"))
"bodies %d, guns %s" % (len([b for b in out["bodies"].values() if b]), {k: len(v["verts"]) if v else None for k, v in out["guns"].items()})
