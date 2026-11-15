# His animation notes, Nov 13 night (for his own session with Fable; no AI session starts these unasked)

He leads the animation approach himself. These are his notes from the full play-through after the driver installed
the second cast (numbers are his).

- 2. The judge's face and body are bent all over the place through the whole court scene (retarget of the new
  judge onto the old skeleton). The judge is going back to his previous model on his word (note 5); check whether
  this goes away with it.
- 6. All the judge's animations need redoing; only the gavel strike is good.
- 9. Standard cut (the court's version), Vee's exhibit: Clyde holds the weapons all wrong and stares straight ahead
  while Vee kneels below him. He should look down at her, the pistol on her.
- 10. Standard cut, Axon's exhibit: hands, grips and alignment on the weapons all wrong.
- 13, 35. At the fire, Clyde hits a weird pose when space is pressed / when he sets the house on fire.
- 16. Axon is constantly looking away (his look-at). (His square belly is a model fit issue: the cast session.)
- 17. Vee's arms cut into her own skirt, and she mostly just stands there.
- 29. On the final shot Vee plays a drop to the floor, then teleports back to kneeling.
- 30. On the last hit Axon disappears, and in the last cutscene his pose is wrong.
- 31, 38. Clyde holds the guns wrong again in that scene; the last space press shows mangled weapons in a broken pose.
- 34. On every cut to a new shot Clyde visibly switches poses: hide it (pose set before the cut, or a blend held off
  camera).
- His standing ask: fingers, hands, wrists and elbows never bend a way a human's cannot; a thorough logic check with
  screenshots of every pose before anything is called good.

What already exists: `Handoff/anim/HANDOVER.md` (the animation session's note: pipelines, Kimodo, GEM-X capture,
the reverse grip), `ac.WristMax` (wrists held at 80 degrees, 0 turns it off).

## Added by claude-notes from the review of every beat (Nov 14, about 02:30; frames from the player's camera, the test hand playing)
Animation only; the code faults found in the same review were fixed in the driver's session.
- R1. Court opening: three strikes are now asked for (code); judge them in motion: the gavel's head lies tilted on the
  block between strikes in stills, the hand above and behind it.
- R2. Exhibit 1 and Vee's fall: Clyde aims one-handed with his head level, not down at her (your 9). The exhibit is now
  played from over his shoulder, so his back and right arm are what is seen.
- R3. Vee in the exhibit uses her fall's Plead clip held (from 1.2 s); for a moment she reads half-standing before she is down.
- R4. Axon in the bedroom now drops to a leg shot and drags himself to the door (code). There is no drag clip: he is held
  in Plead while the capsule slides. A crawl or drag clip is the missing piece.
- R5. The washstand ambush (code): Vee's blow from behind uses Atk_Thrust_K, Clyde reacts with Hit_Front and pushes
  with Deflect_Knife. A grab-from-behind and a shove would read better.
- R6. Clyde's shot: a recoil kick is laid over the right forearm and hand by code (13 and 9 degrees); the fire clip itself is small.
- R7. Roof: Clyde's hands and Axon's two-handed aim as in your 10 and 31 (unchanged).
