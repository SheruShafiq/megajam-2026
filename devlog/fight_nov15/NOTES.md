# The fights, Nov 15 night (claude-fight, lane/fight) — hand-in and dev log entry

Branch `lane/fight`, three commits on top of `main` at 2cff2e84. Built in the lane's own editor (port 18065).
**Built, seen in the editor with the test hand, not played by a person.** No package was made.
Tools: Claude Code (code), faster-whisper locally (to find the stammer in the voice takes), the project's
`tools/strip.py` for the frames. No paid generation.

## What he said, and what was done

His seven notes of the evening:
1. *"They told me" said twice.* It was in the take itself: the open voice says "They told me you'd... they told me
   you'd come quietly"; the old voice reads its stage direction aloud first. Both cut clean at the second "They"
   (`SourceAudio/vo_b_quietly2*.wav`, new sounds `S_vo_b_quietly2`, `S_vo_b_quietly2_w`; the old ones untouched).
2. *Axon walks through the wall to leave.* Two causes. His one goal was the mark on the landing, beyond the wall; and
   the door was opened for him only by the second fight's steps, so when the fight moved on while he was still
   crossing the room it stayed shut and he walked into it. Now he goes by the door's own mark, the landing, the stair
   head, works round furniture, and opens the door himself. Seen: from the far corner he crosses the room, the door
   swings, he is gone on the landing (positions logged every 1.5 s).
3. *The tip should say feet, and why.* "Clyde doesn't have it in him to kill Axon. Aim for his feet." Up for the
   first half minute while Axon stands, back for five seconds after each shot he turns away. While Clyde aims,
   Axon's legs are bracketed and marked FEET.
4. *Blood on the floor.* The stain was given up whenever a body stood under the trace. It now finds the floor past
   bodies; three stains and one or two drops, gone in under four seconds. (The first try pooled on the rug: toned down.
   The sheet `vee_last_phase_and_roof.jpg` shows the first try, before it was toned down.)
5. *Only one lamp can be shot.* The ceiling shade takes no bullets, so the shot went on into the ceiling, too far from
   the bulb to count. A shot that passes through a shade now puts its lamp out. Not seen in a frame.
6. *Vee's bar.* Lower, wider (640), thicker (16), on a dark plate, brighter red, shakes when struck; under it a word
   for what just happened (GRAZED, HIT, STEADY SHOT, SENT BACK, RELOADING, GUARD BROKEN).
7. *The roof is too easy.* Braced, Axon is only grazed by a plain shot (half); every bullet Clyde meets goes back for
   two; he reloads after each string and is open then; past half he fires quicker, longer strings; four more points.
   A perfect test hand needed more than seven seconds (it was under five before, by holding the trigger).

His message at 22:30 (the fights are "sluggish and clunky", the tools "don't complement each other", "aiming in
removes half your vision"). What could be done in the time, without new animation:
- One thing to work on, her guard, and three ways to do it: shots wear it, parries wear it more, and **when it breaks
  and he is near, the fire button is the knife**: a lunge that counts for much, and pressed again it chains.
- The pistol fires every 0.34 s (was 0.55).
- In a fight he moves 1.45 times quicker walking, aiming and guarding.
- The aim in a fight stays back and wide (arm 165, side 76, lens 66; was 110, 48, 55). The exhibits keep the close one.
- Shift is a quick step in a fight (the knife's fights had none). Wired to the step that existed; its motion not judged.
- Vee's last phase is 24 strong (14 fell in seven seconds to the quicker pistol and the knife).

What this is not: new animation for Clyde or Vee. The blows, the parry and the step are the same clips; only their
use and timing changed. If the knife's lunge reads badly with the knife moved to his right hand, `ac.FinishReach 0`.

## After the driver's reading of notes 1 to 4 (23:00)
Two things in it were new and are in: the floor blood uses the 141's unlit stain in red (`ac.BloodUnlit 0`: the lit,
dark decal), so it shows on dark boards and on the roof; and only a light that casts shadows and carries no light
function can be shot out (the figures' kickers and the fills burst from ceiling hits, and the path rule would have made
that worse; the moon outside the window is spared). Seen: modest red drops on the bedroom's rug and boards. Not seen:
blood on the roof (he stands ten metres off), a lamp shot out.

## After his first play of the branch (23:10)
His words: the movement and the play "immediately feel a lot less sluggish"; the feet hint "great" but too big; Vee's
bar "WAAY too big"; the knife into her when she is down "great fun, but animated horribly"; Clyde's parry and reload
"godawful"; "I parried Axon's last shot and it ended the fight, and I also saw blood coming off of me"; "Axon fight
doesn't feel like a real fight like Vee".
- The bar is 440 by 10 on a thin plate (was 640 by 16); the feet mark is thin steady corner ticks and a small word.
- The roof runs on Vee's system: braced, Axon turns plain shots away and they wear a guard (5), a bullet knocked back
  wears it most (2.5), and when it breaks he is down on a knee for 3.6 s: run in with the knife or shoot for double.
  His own bullet can no longer be the hit that ends it. He carries `ac.RoofAxon` + 10. A perfect test hand: 16 s,
  three guard breaks. `ac.FightV1 1` still gives the old roof.
- No blood on the shot that makes him give up (the film cuts on it and the spray hung in the next shot).
- The knife's first blow is the thrust clip over 0.30 s, not the riposte cut over 0.24. A swap of library clips, not a
  fix: seen in side-on stills only (a deep lunge, arm out), its motion not judged.
- Not done: Clyde's parry and reload. They are the same clips (the reload is a 2.55 s clip played in 0.9 s). New
  motion for them is a generator pass and a retarget, not something to do blind in the last hour.

## Switches (all `ac.*`, his to set)
`ac.FightV1 1` the roof's rules, the bars, the blood and the lamps as before · `ac.RoofPlain 0.5` · `ac.RoofReload 1.25`
· `ac.VeeStrength 24` · `ac.FireInterval 0.34` (0.55) · `ac.FightMove 1.45` (1) · `ac.FightAimArm 165` (0: the old
close aim) · `ac.FightAimSide 76` · `ac.FightAimLens 66` · `ac.FinishReach 330` (0: no knife) · `ac.FinishDamage 2.5`
· `ac.FightStep 1` (0: no step).

## Tested and not
Seen in the editor from the player's camera, with the test hand: both bedroom fights with Axon and Vee, the kneeling
scene after (unchanged), the roof to its end, Axon's way out from the door and from the far corner, the leg marker,
the bar, the tip, the fight's aim camera, the floor blood (first try).
Not seen: the lamp through its shade; the clean voice line heard in the game (checked as files only); the knife's
lunge as a motion (one still: he is at her with his arm out and the prompt up); the step's motion; anything in a
package. Not played by a person: every feel number above is a first guess.

## For the driver
- Files: `ACEnemy.cpp/.h`, `ACCombatSubsystem.cpp`, `ACPlayer.cpp`, `ACHUD.cpp` (the foes' block), `ACDirector.cpp`
  (LegsOnly, the DuelTwo, DuelThree and RoofDuel cases), two wavs, two new sound assets, this folder.
- Outside my parts, three small hooks in `ACPlayer.cpp`: the walk speed line (fight multiplier), the aim camera's three
  numbers (fight values), `InputSprint` (the step). In `ACDirector.cpp` the door block left DuelTwo's steps for
  `ACEnemy`'s crawl.
- `ac.RoofAxon` is untouched (10); the roof adds 4 to it under the new rules.
- `L_Main` and the materials `make_sets.py` re-saved in this checkout are not committed.
