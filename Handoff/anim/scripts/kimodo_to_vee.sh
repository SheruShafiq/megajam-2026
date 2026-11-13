# One Kimodo BVH into the game as a clip on Vee: GLB (Blender), import, retarget with her arms set 8 degrees wider
# (Nov 13: they crossed through each other otherwise), root on the floor. claude-anim, Nov 13.
#   bash Handoff/anim/scripts/kimodo_to_vee.sh <in.bvh> <ClipName> [start_s end_s]

cd /d/code/UnrealGameJam
export MSYS_NO_PATHCONV=1
bvh=$1; clip=$2; n=vee_$(echo $clip | tr 'A-Z' 'a-z')
glb=$(dirname $bvh)/$n.glb
cut=""; [ -n "$3" ] && cut="--start $3 --end $4"
"C:/Program Files/Blender Foundation/Blender 5.1/blender.exe" --background --python Handoff/anim/scripts/bvh_to_glb.py -- $bvh $glb --name $n $cut >/dev/null 2>&1
retry() { for i in 1 2 3 4 5 6 7 8 9 10; do out=$("$@" 2>&1); echo "$out" | grep -q "slow task" || { echo "$out"; return; }; sleep 15; done; echo "$out"; }
retry python tools/uemcp.py py Handoff/anim/scripts/ue_import_kimodo.py "{\"glb\":\"$glb\",\"name\":\"$n\"}" >/dev/null
retry python tools/uemcp.py py Handoff/anim/scripts/retarget.py "{\"body\":\"VeeV3\",\"save_all\":false,\"target_mesh\":\"/Game/Characters/Wife/veev3_ue/SkeletalMeshes/SK_VeeV3\",\"out_dir\":\"/Game/Anim/Wife\",\"source_mesh\":\"/Game/Anim/Wife/Src/$n/$n/SkeletalMeshes/$n\",\"source_name\":\"Kimodo\",\"source_chain_fixes\":{\"Spine\":[\"Spine1\",\"Chest\"],\"Neck\":[\"Neck1\",\"Neck2\"],\"root\":[\"Hips\",\"\"]},\"disable_ops\":[\"Run IK Rig\"],\"target_pose_offsets\":{\"upperarm_l\":[-8,0,0],\"upperarm_r\":[-8,0,0]},\"clips\":{\"$clip\":\"/Game/Anim/Wife/Src/$n/$n/SkeletalMeshes/${n}_Anim\"}}" | grep -o "\"clips\": \[[^]]*\]" || true
retry timeout 300 python Handoff/anim/scripts/mirror_clip.py --body Wife --src $clip --dst $clip --no-mirror --root-floor | tail -1 | cut -c1-80
