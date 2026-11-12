# Held objects: weapons, grips, finger curls (in progress)

Work by the second Claude session (Claude Opus 5.5), 2026-11-12 from 17:40 local, after the human's close-up
complaint ("All objects, like the gun and the gavel are all next to the hand not in them").

## Weapons (generated; the lengths of make_props.py kept)
One Rodin generate each, Gen-2.5-High, Raw, 6,000 faces, prompts in `pieces.json` (the art direction: painted
figurine prop, simplified angular planes, matte hand-painted surfaces; no names). Log `rodin_log.jsonl`.
| Time (local) | Piece | Generation | Cost |
|---|---|---|---|
| 17:42-17:48 | Sword, SheathedSword, Pistol, Gavel | ids in `rodin_log.jsonl` | 0.5 each, 2.0 in all |
Not yet fitted (Blender is off during the human's play session). `scripts/fit_held.py` is ready: it lays each model
along the right axis, finds its guard or head (the widest slice) to put the handle at the fist, and scales it to
the exact bounds of the box model it replaces (sword -0.162..0.880 m on X, sheathed sword -0.772..0.332,
pistol z -0.045..0.165, gavel -0.060..0.266).

## Grips per body (`grips.json`, `scripts/grips.py`)
The game uses one pair (ACGripRight/Left, from the accused's skeleton) for all four bodies. Computed per body with
the same solver function: the wife's right grip is 1.2 cm and 9 degrees off the shared one, the brother's 0.6 cm and
6 degrees, the faceless's 2.5 cm and 22 degrees. So each body should get its own pair (values in `grips.json`).
That alone does not fix the close-up: the hands were open.

## Finger curls (`grip_curls.json`, `scripts/grip_curls.py`, written to assets by `scripts/ue_write_grips.py`)
posekit already curls fingers ("grip" 0.8, "fist" 1.0); the clips now drive the fingers open, so the curl must be
layered on top. Solved offline for every body, object and hand: 15 finger and thumb bones each; the curl follows the
handle's thickness (gavel 0.95, sword and pistol 0.86, scabbard 0.74); on the pistol the index finger stays
straighter (0.30), along the frame. To be written as `/Game/Anim/<Body>/A_Grip_<Object>_<R|L>` (one frame, finger
bones only) and proved in close-ups after the quiet window.

## Attempt 2's hands (the art-test body)
Read from the GLB with plain Python (`scripts/glb_finger_weights.py`): every finger joint of both hands drives its
own vertices (e.g. the left index base is the main bone of 122 vertices, its tip of 100; the hand bone itself of
398). The rig is not one block; the "mitten" look is the modelled shape (fingers close together), so a curl will
close the hand, but separate fingers will not appear.
