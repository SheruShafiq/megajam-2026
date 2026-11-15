# Vee's hands and her ten clips into the game: the job for the working session

Written by claude-vidmo, Nov 14, 00:20 by the PC clock, for the one working session (`NOW.md`, "How many sessions").
The human's decision (Nov 14, 00:05): hands and clips all go in, then he reviews everything in one sitting, in the
bedroom fight. Nothing here is in the game yet. `set_vee.json` lists each clip: name, slot, cut, hand shapes.

## 1. Hands first (every clip is judged through them)
- Lit close-ups of Vee's knife hand and her empty left hand as they are now (`Handoff/anim/scripts/hand_shots.py`),
  palm side and thumb side, each finger visible.
- Expected: they fold toward the back of her hand. Evidence so far: her thumb sits on the other side of the knuckle
  plane from where the stored curls move the fingertips; `Handoff/characters_in/meshy_20261113/scripts/cast_hand_check.py`
  reads `Handoff/held/grip_curls.json` `veev3` as flexion of -20 to -100 degrees; the picture
  `devlog/img/2026-11-13-vee-game-curls-fold-backwards.jpg`; the human saw it on her left hand.
- **Do not use `joint_limits.py` for her fingers**: its palm sign was calibrated on Axon and reads Vee the wrong way round.
- If backwards: re-write her grips from `Handoff/characters_in/meshy_20261113/fitted/grip_curls_v2_fixed.json`
  `veev3` (`Handoff/held/scripts/ue_write_grips.py`), then move the knife's handle (`ac.KnifeGrip`, `ac.KnifeWrist`):
  it was placed inside the loop the old curl made. Close-ups before and after, side by side.

## 2. The clips, each behind a switch, today's clips still the default
- Per entry of `set_vee.json`: `bash Handoff/anim/scripts/kimodo_to_vee.sh Handoff/anim/vidmo/<bvh> <Clip>`
  (`vidmo_slash1.bvh Vid_Slash1`, and so on).
- Add the ten names to the candidate list in `ACFighter.cpp` (beside `Cand_Cut1`). The existing switches then take
  them: `ac.VeeCut Vid_Slash1`, `ac.VeeSweep Vid_Sweep`, `ac.VeeThrust Vid_Thrust`, `ac.VeeGuard Vid_Guard`.
- The other six need a switch each, for Vee only: `Vid_Parried` for `Atk_Parried`, `Vid_HitLight` for `Hit_Light`,
  `Vid_HitHard` for `Hit_Front` and `Hit_Hard`, `Vid_Stagger` for `Stagger`, `Vid_Plead` for `Plead`, `Vid_Knees` for
  `Fall_Knees`.

## 3. Make them land
- All ten were performed with a reverse grip (blade out of the bottom of the fist): Vee needs the reverse-grip hold
  while a `Vid_` clip plays, as `Handoff/anim/HANDOVER.md` describes for the `Cap_` clips.
- Land time of each blow: the moment the knife's tip is nearest the opponent, not the hand's fastest moment; the
  parry sparks tied to it (his complaint on the capture clips: sparks before the blade arrives). First guesses from
  the solved hand: slash 0.45 s, sweep about 0.75 s, thrust about 0.55 s after the clip starts.

## 4. Check before he sits down
- In play, per clip: no elbow, knee or wrist past its limit; hands in close-up at the blow's extreme.
- Known fault: her forearms pass 2 to 7 cm through each other in the wind-up of the slash, sweep, parried and stagger.
- One film of the bedroom fight, old against new, from the player's camera; a list of the console lines that turn
  each new clip on.

Time-box three hours. If the reverse-grip hold is not right by then, the clips stay behind their switches with the
forward grip, and the note to him says so.

## Batch 2 (Nov 14, 00:30-01:00): Clyde, Axon, two crowd reactions. Not for this install; on his word
Eleven more clips by the same road, on his word ("you should still continue generating more video ... for our other
characters and scenes"): `set_batch2.json` (who, which of his notes each serves, cut, what is odd about each),
`vidmo_clyde_*.bvh`, `vidmo_axon_*.bvh`, `vidmo_surprise_*.bvh`. Solved, cut, measured and filmed as stick figures
only (`devlog/video/vidmo_batch2_reel.mp4`): never on a body, not in the game. Clyde is left-handed with the knife
(blade down) and holds the pistol in his right. To bring one in, `kimodo_to_vee.sh` is the pattern, with that body's
own mesh, folder and retarget pose in place of Vee's; check hands with `cast_hand_check.py` first.

## Later, on his word only
His wife's two takes of the judge (26 s: every standard-cut scene; 10 s: the fourth charge) are in
`D:\t\judge_takes` (a real person: outside the repo, never in git or the dev log). Not solved: a GEM-X run was
started and stopped when the one-session rule came in. Upper body only (her legs are out of frame, she leans back on
pillows, a hood hides her neck): take arms, paper and gavel from it, keep his seated legs, straighten the spine,
let the look-at carry his head. More clips by the generated-video road (the judge's set, Clyde standing over Vee,
Clyde's shot) wait for his word too: recipe in the two `DEVLOG.md` entries signed claude-vidmo.
