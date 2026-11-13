cd /d/code/UnrealGameJam
export MSYS_NO_PATHCONV=1 UE_MCP_URL=http://127.0.0.1:18079/mcp
retry() { for i in 1 2 3 4 5 6 7 8 9 10; do out=$("$@" 2>&1); echo "$out" | grep -q "slow task" || { echo "$out"; return; }; sleep 15; done; echo "$out"; }
while read -u 3 n clip fps redo; do
  g=vee_vidmo_$n
  if [ "$redo" = redo ]; then
    for try in 1 2 3; do
      r=$(retry python tools/uemcp.py py Handoff/anim/scripts/ue_import_kimodo.py "{\"glb\":\"D:/t/vidmo/cut/$g.glb\",\"name\":\"$g\"}")
      echo "$r" | grep -q "_Anim" && break; echo "$n: import try $try failed"; sleep 10
    done
    retry python tools/uemcp.py py Handoff/anim/scripts/retarget.py "{\"body\":\"VeeV3\",\"save_all\":false,\"source_mesh\":\"/Game/Anim/Wife/Src/$g/$g/SkeletalMeshes/$g\",\"source_name\":\"Kimodo\",\"source_chain_fixes\":{\"Spine\":[\"Spine1\",\"Chest\"],\"Neck\":[\"Neck1\",\"Neck2\"],\"root\":[\"Hips\",\"\"]},\"disable_ops\":[\"Run IK Rig\"],\"target_pose_offsets\":{\"upperarm_l\":[-8,0,0],\"upperarm_r\":[-8,0,0]},\"clips\":{\"$clip\":\"/Game/Anim/Wife/Src/$g/$g/SkeletalMeshes/${g}_Anim\"}}" | grep -o "\"clips\": \[[^]]*\]" | cut -c1-120
    retry timeout 300 python Handoff/anim/scripts/mirror_clip.py --body VeeV3 --src $clip --dst $clip --no-mirror --root-floor | tail -1 | cut -c1-110
  fi
  python -c "import json;json.dump({'clip':'/Game/Anim/VeeV3/A_$clip','poses':json.load(open('D:/t/vidmo/vee_fingers.json'))},open('D:/t/vidmo/bake_args.json','w'))"
  retry python tools/uemcp.py py Handoff/anim/vidmo/ue_bake_fingers.py @D:/t/vidmo/bake_args.json | cut -c1-120
  echo "LIMITS $(timeout 300 python Handoff/anim/scripts/joint_limits_clip.py --skeleton veev3 --clips /Game/Anim/VeeV3/A_$clip 2>&1 | tail -3 | cut -c1-260)"
  timeout 900 python Handoff/anim/scripts/clip_film.py --body VeeV3 --clip $clip --fps $fps --views threequarter,side,front --out D:/t/vidmo/films/VeeV3_$clip.mp4 2>&1 | tail -1
done 3<<'LIST'
thrust Vid_Thrust 30 redo
stagger Vid_Stagger 30 redo
plead Vid_Plead 15 redo
LIST
echo ALLDONE
