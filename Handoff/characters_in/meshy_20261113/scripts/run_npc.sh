#!/bin/bash
# one background figure through the chain: $1 name, $2 donor glb
set -e
cd /d/code/UnrealGameJam
B="/c/Program Files/Blender Foundation/Blender 5.1/blender.exe"; W=D:/t/gen/cast1113/npc/$1; S=Handoff/characters_in/meshy_20261113/scripts
"$B" --background --python Handoff/anim/scripts/rig_joints_dump.py -- $W/meshy_rig/rigged_character.glb $W/meshy_joints.json >/dev/null 2>&1
"$B" --background --python $S/cast_hand_measure.py -- $W/base.glb $W/meshy_joints.json $W/hand.json 2>&1 | grep -E "HAND-MEASURE FAIL" && exit 1 || true
python $S/cast_landmarks.py $W/hand.json $W/meshy_joints.json $W/landmarks.json
"$B" --background --python Handoff/anim/scripts/rig_fit.py -- $W/base.glb $2 $W/landmarks.json $W/fit.glb --hair-chains 0 2>&1 | grep "RIG wrote"
python -I D:/t/gen/cast1113/shrink.py $W/fit.glb $W/fit2k.glb
"$B" --background --python $S/cast_weights.py -- $W/fit2k.glb $W/w.glb 2>&1 | grep "WEIGHTS wrote"
"$B" --background --python $S/cast_match_rest.py -- $W/w.glb $2 $W/$1_ue.glb 2>&1 | grep MATCHED | cut -c1-60
echo "DONE $1"
