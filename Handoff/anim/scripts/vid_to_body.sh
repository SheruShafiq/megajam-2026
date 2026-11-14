# One video-motion BVH (GEM-X, Handoff/anim/vidmo) onto any game body: GLB (Blender), import, retarget, root floored.
# The same road as kimodo_to_vee.sh, the body a parameter (claude-main, Nov 14).
#   bash Handoff/anim/scripts/vid_to_body.sh <in.bvh> <ClipName> <Body> <TargetMesh> <SkelJson> [start_s end_s]
#   e.g. ... vidmo_clyde_over_her.bvh Vid_ClydeOverHer ClydeV3 /Game/Characters/Accused/clydev3_ue/SkeletalMeshes/SK_ClydeV3 accused 0 5
cd /d/code/UnrealGameJam
export MSYS_NO_PATHCONV=1
bvh=$1; clip=$2; body=$3; mesh=$4; skel=$5; n=$(echo ${body}_$clip | tr 'A-Z' 'a-z')
glb=D:/t/gen/vidglb/$n.glb; mkdir -p D:/t/gen/vidglb
cut=""; [ -n "$6" ] && cut="--start $6 --end $7"
"C:/Program Files/Blender Foundation/Blender 5.1/blender.exe" --background --python Handoff/anim/scripts/bvh_to_glb.py -- $bvh $glb --name $n $cut >/dev/null 2>&1
retry() { for i in 1 2 3 4 5 6 7 8 9 10; do out=$("$@" 2>&1); echo "$out" | grep -q "slow task" || { echo "$out"; return; }; sleep 15; done; echo "$out"; }
retry python tools/uemcp.py py Handoff/anim/scripts/ue_import_kimodo.py "{\"glb\":\"$glb\",\"name\":\"$n\"}" | tail -1 | cut -c1-120
retry python tools/uemcp.py py Handoff/anim/scripts/retarget.py "{\"body\":\"$body\",\"save_all\":false,\"target_mesh\":\"$mesh\",\"out_dir\":\"/Game/Anim/$body\",\"source_mesh\":\"/Game/Anim/Wife/Src/$n/$n/SkeletalMeshes/$n\",\"source_name\":\"Kimodo\",\"source_chain_fixes\":{\"Spine\":[\"Spine1\",\"Chest\"],\"Neck\":[\"Neck1\",\"Neck2\"],\"root\":[\"Hips\",\"\"]},\"disable_ops\":[\"Run IK Rig\"],\"target_pose_offsets\":{\"upperarm_l\":[-8,0,0],\"upperarm_r\":[-8,0,0]},\"clips\":{\"$clip\":\"/Game/Anim/Wife/Src/$n/$n/SkeletalMeshes/${n}_Anim\"}}" | grep -o "\"clips\": \[[^]]*\]" || true
retry timeout 300 python Handoff/anim/scripts/mirror_clip.py --body $body --mesh $mesh --skel $skel --src $clip --dst $clip --no-mirror --root-floor | tail -1 | cut -c1-100
