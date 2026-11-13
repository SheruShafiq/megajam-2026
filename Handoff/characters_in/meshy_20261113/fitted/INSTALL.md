# The human's second cast, fitted (claude-cast, Nov 13, 19:29-19:55 by the PC clock)

**Status: built, not in the engine, not played. Waiting for the human's yes on the proof sheets** (`sheets/*_proof.jpg`).
Install only the bodies he approves.

## The bodies
| File | Who (his Meshy model) | Replaces | Skeleton to import onto | Fitted against (frames copied from) |
|---|---|---|---|---|
| `clydev3_ue.glb` | Clyde, model 10 Male Trench Coat | `SK_ClydeV2` | `SK_Accused_Skeleton` | `Handoff/anim/bodies/game/clydev2_ue.glb` (the head-fixed 01:42 fit) |
| `judgev3_ue.glb` | the judge, model 4 Male Long Trench Coat | `SK_JudgeV2` | `SK_Faceless_Skeleton` (as the v2) | `D:/t/gen/judge/judgev2_ue.glb`, the file the game's JudgeV2 matches bone for bone (`AsCharged/Poses/judgev2_skeleton.json`); **not** `bodies/game/judgev2_ue.glb`, which differs from the game's judge by 96 deg at the head and 80-90 deg in two fingers per hand |
| `axonv3_ue.glb` | Axon, model 3 Male Cardigan | `SK_BrotherV2` | `SK_Brother_Skeleton` | `Handoff/anim/bodies/game/brotherv2_ue.glb` (matches the game's exactly) |

Each: 60,000 triangles (reduced by `body_base.py` from 330k to 495k), the game's 68 bones with human_UE names and
hierarchy, bone-heat weights on every vertex, at most 4 influences, three maps at 2048 or less (4 to 5 MB per GLB),
heights 1.80 / 1.80 / 1.78 m, standing in a T, palms down. Imports the same way as the v2 bodies
(`AsCharged/Scripts/install_bodies.py`: point `NEW` at these files; new asset names `SK_ClydeV3`, `SK_JudgeV3`,
`SK_AxonV3` beside the old ones, so `ac.OldBodies` style fallbacks keep working).

**Why the frames were copied from the v2 bodies:** a body that shares a skeleton plays every clip's local rotations
as they are. Copying the v2 bodies' bone-to-anatomy relation (rig_fit.py: each bone keeps the reference's axes, turned
by the smallest rotation; hands matched by the knuckle line) means every clip and per-body grip the v2 bodies use puts
the v3 bones where they put the v2 ones. Measured against the game's own skeleton dumps: every body bone within 22 deg
(Clyde, the judge; feet up to 42 deg, as with Clyde v2), the head 0 deg. Axon's hands differ from Brother v2's rest
values by about 154 deg only because Brother v2 stands in an A with palms back and Axon in a T with palms down; the
anatomy relation is the same.

## The hands: read this before the grips go in
1. **His own grips: `grip_curls_cast.json`** (same format as `Handoff/held/grip_curls.json`: engine local rotations,
   cm), bodies `clydev3`, `judgev3`, `axonv3`, every object the v2 bodies have plus `Rest_L/R`. Write them as the
   one-frame `A_Grip_*` clips for each new body with the existing `ue_write_grips.py` route
   (`install_judge_hands.py` shows the call). They were rebuilt per body by anatomy
   (`scripts/cast_hand_check.py --emit`): each finger joint folds toward the palm by the donor's measured amount,
   sideways spread capped (15 deg at the knuckle, 6 at the inner joints), no twist; the thumb's base swings across the
   palm and its two joints fold toward the fingers. Donors: the accused's grips for objects, Brother v2's for
   Pistol (Axon) and Rest, Judge v2's paper pinch folded the right way.
2. **Measured, not eyeballed** (`*v3_hand_angles.json`): open, rest, fist, pistol (and paper on the judge), both
   hands, every finger, thumb and wrist joint as flexion / sideways / twist against limits of a living hand (knuckle
   -25..95, middle -5..115, end -10..90, sideways 25/12/12, twist 15/12/12). **All in range on all three.** Only
   Clyde's "open" hand (the accused's own rest finger keys, as walk clips carry them) splays the little finger 14-17
   deg sideways at its tip: a clip value, not the body; his `Rest` grip covers it.
3. **Existing grips that bend fingers backwards today** (found on the way, sent to claude-anim on the board):
   - the accused's curls played rot-only on Clyde v2: 40-90 deg backwards at every finger joint (the accused's palms
     face up at rest, Clyde's down);
   - every `judgev2` curl (Gavel_R, Paper_L, Rest_L/R): `hinge_curl.py` folds toward hand-space -Y, which on the
     judge points up (z +0.98) while his palms face down. Flip the sign there, or take `judgev3`'s.
   The v3 grips above do not have this problem; do not give the v3 bodies the v2 or accused curls.
4. **Grip points** (the held object's place in `hand_r` space) still need measuring on each new body with
   `ue_fist_centre.py` and the usual rule, as for the v2 bodies. Not done here (needs the editor).

## Known, not fixed
- **Coat skirts** (Clyde, the judge) are weighted to the thighs: in a stride the back panel stretches between the
  legs (visible on the proof sheets). The cloth recipe (`split_skirt.py` + `ue_cloth_setup.py`) applies as for the v2.
- The judge's coat shows a few jagged dark slivers on the back in the stride (the generator's inward faces; the
  figure material is two-sided, so check under the game's light before cutting anything).
- Axon rests with his fingers curled (that is how the human's model came); the grips set the fingers absolutely, so
  it shows only where no grip clip plays.

## How it was made (so it can be redone)
```
blender -b -P Handoff/anim/scripts/body_base.py -- <Meshy textured GLB> <base.glb> --height 1.80 --decimate 60000
meshy rigging create --model-url <base.glb> --height-meters 1.80 -o <dir>        (5 credits; joints used as points)
blender -b -P Handoff/anim/scripts/rig_joints_dump.py -- <dir>/rigged_character.glb <meshy_joints.json>
python  Handoff/characters_in/meshy_20261113/scripts/cast_landmarks.py <clyde|judge|axon> <meshy_joints.json> <landmarks.json>
blender -b -P Handoff/anim/scripts/rig_fit.py -- <base.glb> <v2 reference GLB> <landmarks.json> <out.glb> --hair-chains 0
blender -b -P Handoff/characters_in/meshy_20261113/scripts/cast_hand_check.py -- <out.glb> <landmarks.json> <dir> --emit <curls.json> <name> <donor hand_angles.json> bind=none
blender -b -P Handoff/characters_in/meshy_20261113/scripts/cast_hand_check.py -- <out.glb> <landmarks.json> <dir> fist=file:<curls.json>:<name>:Gavel_R ...
```
Hand joints were read from exact cross-sections of each left hand (`rig_slices.py`, 4 mm), the right mirrored (the
sections agree to the millimetre). Working files: `D:/t/gen/cast1113/`.
