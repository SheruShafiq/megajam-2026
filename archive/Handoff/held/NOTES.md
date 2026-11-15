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

## Fitted and proved (2026-11-12, 18:20-19:30 local; the pistol first, then the gavel, per the lead)
`scripts/fit_held.py` gained `--uniform` (one scale from the long axis: the generated proportions are kept; the
first fit squashed the sword 4:1), `--flip-long`, and `--drop-plates` (the gavel came with a sound block fused to
its handle, which the head test took for the head; stray loose triangles are dropped too). Fitted models:
`meshes/<Name>.glb`, pictures `sheet/fit_<Name>.png`. Pistol: barrel +Z, slide +X, handle through the origin
(measured in the engine). Gavel: handle at the fist, head at +X, head's face along Z.

**Close-ups** (`scripts/held_closeups.py` -> `compose_grip.py` -> `ue_held_shot.py`, perspective, two lamps):
`sheet/closeup_Pistol.png` (accused, brother, wife; the game's Aim and Idle poses, thumb side, front, palm side)
and `sheet/closeup_Gavel.png` (the judge, at rest, top and impact of the strike). Found on the way:
1. **The grip sat mid-palm.** On these bodies the knuckles are about 16 cm from the hand bone; the shared grip put
   the handle at 7.4 cm, so it showed beside the curled fingers, not in them. New per-body grips in `grips.json`
   under `r_fist` (accused 0.6, -2.5, 11.5 cm, set by eye from three tries; brother and wife scaled from each body's
   measured fist, `scripts/ue_fist_centre.py`; the faceless's old grip was already right). The rotation is unchanged.
2. **The game's Aim pose holds the right hand thumb-down** (measured: thumb tip 5 cm below the grip, little finger
   6 cm above). A pistol, whose top follows the thumb, hangs upside down. The close-ups roll the hand 180 degrees
   about the barrel (`compose_grip.py --roll-hand 180`); the pose itself (fighter.json "Aim") is the lead's to fix.
3. **The Idle pose rests the hand against the thigh**: the pistol at rest goes into the leg (all three bodies).
4. **The brother's fingers barely close on screen** although his finger bones curl (middle fingertip 7 cm toward the
   palm): his mesh's finger weighting, not the curl.
5. **The gavel strike as generated keeps the wrist straight**: the gavel stood upright and never met the desk.
   `/Game/Anim/Faceless/A_Gavel_Strike_Held` is the strike with the wrist bent 90 degrees about the palm's normal on
   every frame plus the gavel curl: at rest the gavel lies forward, at 0.72 s it is high, at the impact (1.16 s) the
   handle points forward and the head comes down face first.

Assets (copied to `Handoff/anim/Content/Anim/<Body>/`): `A_Grip_Pistol_R`, `A_Grip_Pistol_L` (accused, brother,
wife), `A_Grip_Gavel_R` (faceless), `A_Gavel_Strike_Held` (faceless).

## Pistols and the knife (2026-11-12, 18:50-19:30 local)
**Aim and fire checked** with the fitted pistol at `r_fist` (`scripts/ue_aim_check.py`; sheet `closeup_Pistol_Aim_Fire.png`).
| Body | Clip | Slide up (1 = upright) | Barrel vs forearm | Muzzle in hand_r (cm) |
|---|---|---|---|---|
| Accused | A_Pistol_Aim / Fire | 0.82-0.84 / 0.82-0.87 | 25-29 / 45-48 deg | (7.2, -2.6, 27.9) |
| Brother | A_Pistol_Aim / Fire | 0.88-0.90 / 0.88-0.91 | 25-27 / 42-45 deg | (3.3, -3.6, 27.8) |
| Wife | A_Pistol_Aim / Fire, as retargeted | 0.17-0.20 / 0.16-0.25 (on its side) | 35-38 / 54-56 deg | (3.8, -5.4, 24.7) |
| Wife | the same, hand rolled 70 deg about the barrel (now the delivered clips; originals `_Orig` in the probe) | 0.98-0.99 | unchanged | unchanged |
The muzzle in the gun's own frame: x 4.8, z 16.5 cm (the lead's RightItemPoint(4.9, 17) is right in that frame).
In Fire the barrel points about 20 degrees to the body's right of straight ahead.

**A_Pistol_Rest** (accused, brother, wife; `scripts/make_rest.py`): each body's A_Idle with the right arm carried 8 cm
out (9-10 degrees at the shoulder) and the wrist turned so the barrel points at the floor ahead (0, 0.5, -0.87). Loop
seam 0.0 cm, as the idle. The gun hangs clear of the leg (`closeup_Pistol_Rest.png`).

**The brother's fingers are fine.** His finger bones sit inside his fingers (`scripts/glb_bone_fit.py`: worst 2.0 cm, the
accused 1.6) and in a tight close-up his right hand closes to a full fist (`hand_compare.png`). The open hands seen
earlier were his left hand and the straight trigger finger.

**Two-handed aim, A_Pistol_Aim2** (accused, brother, wife; `scripts/support_hand.py`): the left hand closes round the front
of the right fist (a virtual handle 4 cm forward of the gun's handle, held by the left fist grip), placed by a two-bone
arm solve that keeps the elbow's plane; Sword_L curl. Reads on the accused and the wife; on the brother the left thumb
stays up and the hand lies over the gun more than round it. Left hand bone in the gun's frame: accused (-0.7, 1.3, -7.6),
brother (1.4, -0.6, -6.8), wife (-0.4, 0.1, -4.0) cm (`closeup_Pistol_TwoHands.png`).

**The knife.** One Rodin generate, Gen-2.5-High Raw 6,000 (`bd87a677-540e-4430-8855-eaff51098ef4`, 0.5 credit, balance
419.5 after; prompt in `pieces.json`). Fitted twice (`meshes/Knife_Reverse.glb`: handle through the fist on X, blade
17 cm toward -X, the little-finger side; `meshes/Knife_Forward.glb`: blade toward +X). Edge toward +Z in both; this
knife's point is nearly symmetric, so the edge hardly reads. Picture `fit_Knife.png`.
Grips: `grips.json` `l_fist` for every body (the left grip moved into the curl the way `r_fist` was). Curl clips
`A_Grip_Knife_L` and `A_Grip_Knife_R` (the sword's curl: same handle thickness) for the accused and the wife.

**A_Guard_Knife** (accused, 9.03 s loop, seam 0.2 cm; `scripts/guard_knife.py`): built on his A_Pistol_Aim (the pistol
arm aims), the left forearm laid across the chest by an arm solve (wrist 6 cm to his right of the chest bone, 32 cm in
front, 2 cm up; elbow out to his left and forward), following spine_03 so it breathes; the knife along the forearm,
blade toward the elbow, edge forward. The straight mirror of 147 was tried first: its knife hand ends forward and low
at his left and the pistol hand rises to face height in the middle, so it was not used.
**A_Deflect_Knife** (accused, 0.30 s): from the guard, a backhand flick out to his left and forward and back; the hand at
its fastest 2.4 m/s at 0.10 s, furthest out (the knock-away) at 0.13 s, back in the guard by 0.30 s. The mirror of 148's
first third was tried and is a backward recoil, not a flick. Sheet `closeup_Knife_Guard.png`.

**Library knife attacks: none.** The Meshy library has no dagger or knife clips (searched dagger, knife, stab, slash,
swipe); the slashes it has are the sword ones already owned for the wife (97 Left Slash, 219, 240 Thrust Slash, 242).

## Attempt 2's hands (the art-test body)
Read from the GLB with plain Python (`scripts/glb_finger_weights.py`): every finger joint of both hands drives its
own vertices (e.g. the left index base is the main bone of 122 vertices, its tip of 100; the hand bone itself of
398). The rig is not one block; the "mitten" look is the modelled shape (fingers close together), so a curl will
close the hand, but separate fingers will not appear.
