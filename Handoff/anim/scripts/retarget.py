# Editor Python, run in the probe project (python tools/uemcp.py py ... with UE_MCP_URL on the probe's port).
# ARGS: {"body": "Accused", "clips": {"Idle": "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle", ...}}
# Builds (or rebuilds) an IK Rig for the template mannequin and for the body, a retargeter between them,
# and retargets each clip into /Game/Anim/<Body>/A_<Name>. Written during the jam (2026-11-12).
import unreal

BODY = ARGS["body"]
CLIPS = ARGS["clips"]
SOURCE_MESH = ARGS.get("source_mesh", "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
SOURCE_NAME = ARGS.get("source_name", "Manny")
# target_mesh / out_dir: for the game, where a new body sits in its donor's folder (Nov 13)
TARGET_MESH = ARGS.get("target_mesh", "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s" % (BODY, BODY.lower(), BODY))
RIG_DIR = "/Game/Anim/Rigs"
OUT_DIR = ARGS.get("out_dir", "/Game/Anim/%s" % BODY)

tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
report = {"body": BODY}


def fresh(path, cls, factory):
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    folder, name = path.rsplit("/", 1)
    return tools.create_asset(name, folder, cls, factory)


def make_rig(path, mesh_path, fixes=None):
    mesh = eal.load_asset(mesh_path)
    rig = fresh(path, unreal.IKRigDefinition, unreal.IKRigDefinitionFactory())
    ctrl = unreal.IKRigController.get_controller(rig)
    ctrl.set_skeletal_mesh(mesh)
    ok_chains = ctrl.apply_auto_generated_retarget_definition()
    ok_ik = ctrl.apply_auto_fbik()
    # Corrections to the automatic chains: {"Spine": ["Spine02", "Spine"]} sets a chain's start and end bones.
    # A chain the automatic pass did not find is added (Nov 13: the Meshy "prime" motion names its bones the SMPL way,
    # L_Shoulder, R_Wrist, and no arm or spine chain was found); "root" sets the retarget root.
    have = {str(c.get_editor_property("chain_name")) for c in ctrl.get_retarget_chains()}
    for chain, (start, end) in (fixes or {}).items():
        if chain == "root":
            ctrl.set_retarget_root(start)
        elif chain in have:
            ctrl.set_retarget_chain_start_bone(chain, start)
            ctrl.set_retarget_chain_end_bone(chain, end)
        else:
            ctrl.add_retarget_chain(chain, start, end, "")
    chains = []
    for c in ctrl.get_retarget_chains():
        n = c.get_editor_property("chain_name")
        chains.append("%s:%s>%s" % (n, ctrl.get_retarget_chain_start_bone(n), ctrl.get_retarget_chain_end_bone(n)))
    report[path] = {"chains_ok": ok_chains, "fbik_ok": ok_ik, "root": str(ctrl.get_retarget_root()), "chains": chains}
    if not ok_chains:
        report[path]["characterization"] = str(ctrl.get_characterization_report())
    eal.save_loaded_asset(rig)
    return rig, mesh


src_rig, src_mesh = make_rig(RIG_DIR + "/IK_" + SOURCE_NAME, SOURCE_MESH, ARGS.get("source_chain_fixes"))
tgt_rig, tgt_mesh = make_rig(RIG_DIR + "/IK_" + BODY, TARGET_MESH)

rtg = fresh(RIG_DIR + "/RTG_" + SOURCE_NAME + "_to_" + BODY, unreal.IKRetargeter, unreal.IKRetargetFactory())
rc = unreal.IKRetargeterController.get_controller(rtg)
rc.set_ik_rig(unreal.RetargetSourceOrTarget.SOURCE, src_rig)
rc.set_ik_rig(unreal.RetargetSourceOrTarget.TARGET, tgt_rig)
rc.set_preview_mesh(unreal.RetargetSourceOrTarget.SOURCE, src_mesh)
rc.set_preview_mesh(unreal.RetargetSourceOrTarget.TARGET, tgt_mesh)
rc.add_default_ops()
rc.assign_ik_rig_to_all_ops(unreal.RetargetSourceOrTarget.SOURCE, src_rig)
rc.assign_ik_rig_to_all_ops(unreal.RetargetSourceOrTarget.TARGET, tgt_rig)
rc.auto_map_chains(unreal.AutoMapChainType.FUZZY, True)
# The two rest poses differ (Rodin's A-pose and the mannequin's); match the target's chains to the source's.
try:
    if ARGS.get("align", True):   # "align": false keeps the target's own rest pose (Nov 13, Mixamo onto Vee lost its elbow bends)
        rc.auto_align_all_bones(unreal.RetargetSourceOrTarget.TARGET)
    if ARGS.get("align_source"):  # a source whose import took an animated frame as its rest (Mixamo FBX with a character)
        rc.auto_align_all_bones(unreal.RetargetSourceOrTarget.SOURCE)
    report["align"] = "ok" if ARGS.get("align", True) else "skipped"
except Exception as e:
    report["align"] = "failed: " + str(e)
# ARGS "target_pose_offsets": {"upperarm_l": [roll, pitch, yaw], ...} turns bones of the target's retarget pose (Nov 13:
# Vee's fuller chest brought her arms through each other on Kimodo clips; her upper arms set wider in the pose spread
# every retargeted clip's arms by the same amount)
for bone, rpy in ARGS.get("target_pose_offsets", {}).items():
    have = rc.get_rotation_offset_for_retarget_pose_bone(bone, unreal.RetargetSourceOrTarget.TARGET)   # the auto-alignment's
    rc.set_rotation_offset_for_retarget_pose_bone(bone, unreal.Rotator(*rpy).quaternion() * have, unreal.RetargetSourceOrTarget.TARGET)
report["pose_offsets"] = ARGS.get("target_pose_offsets", {})
# ARGS "disable_ops": op names to switch off, e.g. ["Run IK Rig"] to copy rotations only (Nov 13, Kimodo clips)
for i in range(rc.get_num_retarget_ops()):
    if str(rc.get_op_name(i)) in ARGS.get("disable_ops", []):
        rc.set_retarget_op_enabled(i, False)
report["ops"] = [str(rc.get_op_name(i)) + ("" if rc.get_retarget_op_enabled(i) else " (off)") for i in range(rc.get_num_retarget_ops())]
report["chain_map"] = [str(m) for m in rc.get_chain_map()] if hasattr(rc, "get_chain_map") else None
eal.save_loaded_asset(rtg)

registry = unreal.AssetRegistryHelpers.get_asset_registry()
datas = []
for name, path in CLIPS.items():
    d = registry.get_asset_by_object_path(path + "." + path.rsplit("/", 1)[1])
    if not d.is_valid():
        report.setdefault("missing", []).append(path)
        continue
    datas.append(d)
made = unreal.IKRetargetBatchOperation.duplicate_and_retarget(
    datas, src_mesh, tgt_mesh, rtg, "", "", "", "_" + BODY, OUT_DIR, False, False, True)
report["made"] = [str(m.package_name) for m in made]
# Name them A_<Name> as the game expects.
renamed = []
for name, path in CLIPS.items():
    old = OUT_DIR + "/" + path.rsplit("/", 1)[1] + "_" + BODY
    new = OUT_DIR + "/A_" + name
    if eal.does_asset_exist(old):
        if eal.does_asset_exist(new):
            eal.delete_asset(new)
        eal.rename_asset(old, new)
        renamed.append(new)
report["clips"] = renamed
eal.save_directory(OUT_DIR, only_if_is_dirty=not ARGS.get("save_all", True), recursive=True)   # save_all false: only what changed (Nov 13: it re-saved every clip of the folder)
eal.save_directory(RIG_DIR, only_if_is_dirty=not ARGS.get("save_all", True), recursive=True)
report

