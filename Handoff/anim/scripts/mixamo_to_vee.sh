# A Mixamo FBX onto Vee by the BVH route (fbx_to_bvh.py, bvh_to_glb.py, import, retarget, root on the floor).
#   bash Handoff/anim/scripts/mixamo_to_vee.sh <in.fbx> <ClipName> [start_s end_s]      claude-anim, Nov 13
cd /d/code/UnrealGameJam
export MSYS_NO_PATHCONV=1
B="C:/Program Files/Blender Foundation/Blender 5.1/blender.exe"
n=mxb_$(echo $2 | tr 'A-Z' 'a-z'); T=D:/t/mixamo
cut=""; [ -n "$3" ] && cut="--start $3 --end $4"
"$B" --background --python Handoff/anim/scripts/fbx_to_bvh.py -- "$1" $T/$n.bvh >/dev/null 2>&1
"$B" --background --python Handoff/anim/scripts/bvh_to_glb.py -- $T/$n.bvh $T/$n.glb --name $n $cut >/dev/null 2>&1
retry() { for i in 1 2 3 4 5 6 7 8 9 10; do out=$("$@" 2>&1); echo "$out" | grep -q "slow task" || { echo "$out"; return; }; sleep 15; done; echo "$out"; }
retry python tools/uemcp.py py Handoff/anim/scripts/ue_import_kimodo.py "{\"glb\":\"$T/$n.glb\",\"name\":\"$n\"}" >/dev/null
retry python tools/uemcp.py py Handoff/anim/scripts/retarget.py "{\"body\":\"VeeV3\",\"save_all\":false,\"target_mesh\":\"/Game/Characters/Wife/veev3_ue/SkeletalMeshes/SK_VeeV3\",\"out_dir\":\"/Game/Anim/Wife\",\"source_mesh\":\"/Game/Anim/Wife/Src/$n/$n/SkeletalMeshes/$n\",\"source_name\":\"MixamoB\",\"source_chain_fixes\":{\"root\":[\"Hips\",\"\"]},\"disable_ops\":[\"Run IK Rig\"],\"clips\":{\"$2\":\"/Game/Anim/Wife/Src/$n/$n/SkeletalMeshes/${n}_Anim\"}}" | grep -o "A_$2" | head -1
retry timeout 300 python Handoff/anim/scripts/mirror_clip.py --body Wife --src $2 --dst $2 --no-mirror --root-floor | tail -1 | cut -c1-40
