import json, unreal
GUNS = {
    "KnifeRev": "/Game/Props/Held/Knife_Reverse/StaticMeshes/SM_HeldKnife",
    "KnifeFwd": "/Game/Props/Held/Knife_Forward/StaticMeshes/SM_HeldKnifeFwd",
}
H = json.load(open("D:/t/gun/hands.json"))
for key, path in GUNS.items():
    sm = unreal.load_asset(path)
    verts, tris = [], []
    for section in range(sm.get_num_sections(0)):
        v, t, n, uv, tan = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(sm, 0, section)
        base = len(verts)
        verts += [[p.x, p.y, p.z] for p in v]
        tris += [i + base for i in t]
    H["guns"][key] = {"verts": verts, "tris": tris}
# Vee's body too (she holds the forward knife)
mesh = unreal.load_asset("/Game/Characters/Wife/veev3_ue/SkeletalMeshes/SK_VeeV3")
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
H["bodies"]["veev3"] = {"mesh": "/Game/Characters/Wife/veev3_ue/SkeletalMeshes/SK_VeeV3", "bones": bones}
actor.destroy_actor()
json.dump(H, open("D:/t/gun/hands.json", "w"))
"knives %s" % {k: len(H["guns"][k]["verts"]) for k in GUNS}
