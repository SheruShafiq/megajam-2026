# Animation pass: hand-over (claude-anim, Nov 13, 21:50 by the PC clock)

The human is switching to a new session/model. Everything below is committed and pushed; the DEVLOG entries from
19:00 on (claude-anim) carry the detail. Read NOW.md first.

## What is true now (in the game by default)
- Vee: her donor clips re-transferred to her own bones (ac.OwnClips 1, Anim/VeeV3); her own knife curl with the handle
  in the finger loop and the wrist at -30 (ac.CandKnife 1, ac.KnifeGrip, ac.KnifeWrist); guard = his Mixamo knife idle
  (Mx_KnifeIdleB), cut/thrust = Mixamo Stabbing cut before its empty-hand follow-up (Mx_StabB2, lands 0.75 s),
  backhand = Mx_AltB (0.63 s), walks = generated Cand_WalkF0/B0/L0/R0 at 165 cm/s, resting left hand; her head turns
  to Clyde's head while she fights (ac.LookAt 1, at most 60 degrees). 0 joint flags in 10 s of the fight (before the
  look-at and the stab cut; re-measure).
- Axon: two hands on the pistol, head up at rest, eyes along the barrel when aiming (ac.TwoHands 1, ac.Support).
  His approval: "Axon looks much better".
- Not on by default: ac.WindupCoil (wind up at full speed then hold, instead of slow motion); ac.RecoverRate is his.

## The rig finding (most important)
The cast wear their donors' skeletons with the bones re-placed: rest poses differ by 15-145 degrees (Axon's hand 145,
Vee's upper arm 37, Clyde's foot 36). Every donor clip and finger curl plays twisted on them. Fix = retarget the donor
clips onto each cast body's own mesh (Handoff/anim/scripts/retarget.py: source = donor mesh, target = cast mesh,
out_dir Anim/<Retargeted folder>; ACFighter searches ClydeV2 / VeeV3 / BrotherV2 / JudgeV2 first) and solve finger
curls on each body's own bones (Handoff/held/scripts/hinge_curl.py, ue_write_grips.py). Done for Vee only. To do:
Axon (BrotherV2), Clyde (ClydeV2), the judge (JudgeV2), and every new cast body claude-cast installs.

## Pipelines that work
- Kimodo text-to-motion: AsCharged/Scripts/kimodo_gen.py, Handoff/anim/scripts/kimodo_screen.py (arms clearance,
  speeds), loopfind.py + loop_bvh.py (one-stride loops), kimodo_to_vee.sh (GLB, import, retarget with arms 8 deg wider,
  root on the floor).
- Mixamo: never import the FBX with its character straight into Unreal (an animated frame becomes the rest: no elbow or
  knee bends). Use Handoff/anim/scripts/mixamo_to_vee.sh (fbx_to_bvh.py -> BVH in cm with the T-pose rest).
  Raw files: Handoff/capture_in/mixamo/raw (untracked, ~300 MB). Unused so far: the pistol pack (for Axon/Clyde) and
  the locomotion pack.
- GEM-X (video to motion, local): D:/t/gemx/repo/.venv/Scripts/gem-infer.exe motion-video ... --camera-mode static
  (see D:/t/gemx/work/run_cap.sh), then Handoff/capture_in/gem_to_bvh.py, then kimodo_to_vee.sh. His wife's two takes
  (Handoff/capture_in/video, untracked: a real person, keep local, never in the dev log): IMG_1043 (front) converted,
  Cap_Guard / Cap_Slash / Cap_Stab on Vee as candidates; IMG_1044 (side) converted to D:/t/gemx/work/IMG_1044_motion.pt,
  not yet to BVH.
- Checks: Handoff/anim/scripts/joint_limits.py (in play), joint_limits_clip.py (per clip), hand_shots.py (close-ups
  from the hand bone), AsCharged/Scripts/watch.py (--pre, --who <Tag>, --up). Videos: the human picks; only picks go in.

## His verdict on his wife's capture (Nov 13, 21:55)
"It actually looks mad nice, except that the parry shine is in before the hit even came, her knife is still on its
way when I see the sparks." Two likely causes, not yet checked: (1) each Cap_ clip's land time (0.75 s) is the knife
hand's fastest moment, measured mid-swing, which can come before the blade reaches him: measure where the knife tip
is nearest his body instead and use that as the land time; (2) the parry sparks may fire when the parry is pressed or
when the window opens, not at the blade's contact (in the film AutoParry 1 was on): look at where the deflect effect
is spawned (ACPlayer / ACEnemy, the Parried path) and tie it to the land moment. Fix this before the capture set goes
in by default. The same check applies to every blow clip (Mixamo, Kimodo).

**Grip: the capture was performed with a reverse grip** (blade down out of the pinky side of the fist), on purpose:
his words, "since Vee's a professional she wouldn't hold the knife like a housewife". Vee's knife is set up for a
forward grip (blade out of the thumb side: the KnifeForward mesh, Grip_Knife_R_V3, ac.KnifeGrip, ac.KnifeWrist -30),
so with the Cap_ clips the blade points the wrong way for the motion. Next: a reverse-grip hold for Vee when the Cap_
clips play: the knife turned 180 degrees in her hand (a reverse version of the KnifeForward grip transform, with the
handle still in her finger loop), checked in close-ups (hand_shots.py) from three sides, wrist within 80 degrees.
Decide with him whether the reverse grip becomes Vee's grip everywhere (her guard, all three blows).

## His words to act on
"we need a lot more logical correction systems like these so that all moments feel put together". Candidates, by
what he has complained about: the knife's blade aimed at the opponent in guard and along the swing; the blow's hand
reaching to where the opponent is at the landing frame (reach IK); the torso turned to the target during a blow; hit
reactions from the side the blow came; feet planted (no slide) and on the stairs; the free hand up in guard (pinned
near the face) and released in strikes; Clyde and the judge looking at whom they address.
