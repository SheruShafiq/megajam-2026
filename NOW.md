# NOW — what is being built, in what order, by whom

**Read this first, every session, before anything else. It is short on purpose.** It replaces reading the dev log
to find out where things stand. If your task is not on this page, say so to the human and on the board before you
start it. Only the human or the review session changes the order; whoever does a line ticks it.

Last edited by the review session: Nov 13, 19:25 local (his combat brief, the ideas, parallel work, the size of the
build). Why each line is here: [REVIEW.md](REVIEW.md). **New approaches, numbered: [IDEAS.md](IDEAS.md)**; the
queue below says which idea goes with which step.

## The clock (local time, UTC+1)
- Feature freeze **Nov 15, 18:00**. Submitted by the human **Nov 16, 00:00**. Hard deadline Nov 16, 02:59.
- Usage: the five-hour window ran out twice on Nov 13 (13:07 and about 15:10). Look at the usage card before
  starting a side job; the weekly limits were at 16% (all models) and 31% (Fable) at 14:46. Extra usage is off.

## How many sessions (the human's question, Nov 13; this is the rule now)
**Nov 13, near midnight, overriding points 2 and 4 below (the human): "I'd rather not have multiple parallel sessions but just one session taking care of all things one by one. Parallel consumes usage too fast."** One working session does every job in order, Blender and generators included; no side sessions, no sub-agents, no background jobs beside editor work. His own sessions are his to run.

1. **One session works in the game's editor at a time: the driver.** Nobody else builds, imports, saves or plays.
   With one driver there is nothing to lock; the lock on the board stays only as a sign of who it is.
2. **At most one side session, and only on work that needs no editor** (Blender, words, lists). It starts only
   when the usage card shows the five-hour window under half used, and it never touches C++ or the level script.
3. **A new job gets a fresh session that reads this page.** A session carrying hundreds of thousands of tokens of
   history pays for all of it at every step; the review session alone took a large share of one window.
4. **Work that needs no editor is done in parallel by the driver itself** (the human, Nov 13: "if there's work,
   like working in blender or getting some generations made etc that can be done parallel, then it's also done
   parallel"): generator calls, conversions and Kimodo runs as background jobs; Blender, audio and list work
   through at most two sub-agents at a time, each with a written brief (which files, what done looks like). The
   driver checks every result before it goes in. Never two things in the editor.

## Today, Nov 14 from 13:30: his play of the night build (48 notes), the queue. Driver: claude-main, in its own session
His verdicts: **Axon's new voice yes, Clyde's argument yes** (both default now); his wife's judge take shakes: the
generated judge (`ac.JudgeVid 1`) instead; everything else he did not object to stays on. **The exhibit lines come back
in the night: yes** ("a huge oversight"). **Animation is the driver's today** (his answer, 13:40). **HUD:** the mockup
is "good" but too busy: "minimalist, very animated, in theme ... cool little touches ... be clever about it".
Mouse over Moonlight: Moonlight's absolute (remote-desktop) mouse mode, not the game (log: capture and raw input on).
Done = ticked here; a line not reached by 23:00 says so. Numbers are his notes.
1. [ ] Opening: judge on the generated clips (1, 7), his shake measured and smoothed, Clyde's too (8); out of the desk
   (4); the gavel meets the block (6); the ink on skin only, clothes and hair as they were (3, 8); the eyes really glow
   (5); the page-turn sound rare and quiet (2, 46).
2. [ ] Court cuts: the charge read whole, then the scene's lines (13); Vee's exhibit a two-shot, she kneels and looks
   up at him, his gun on her (9); the shot's sound on the shot, no gavel on the cut back (12); no speaker names (10);
   "end of the court's cut" and the night opened by a slate with a take number that counts his retakes (14); the end
   card's zoom smooth (48).
3. [ ] Fights: damage when the knife arrives, not before (27); each attack telegraphed (26); she can strike on the
   approach (35); she stands on the floor (23); Axon comes in without taking the camera (30); "I'm sorry" while he is
   in sight, voices placed in the room (33); no vanishing at the cut (40); no red line in cutscenes (41); the camera
   never outside the walls (31); the music through the bedroom door (21); a sound on her blow from behind (22); the
   room answers shots and blades (38).
4. [ ] Animation: hands on the grips (24, 42); blends between moves (29); Axon limps out (32); washing his face (22);
   the kitchen alive (17); the fire's pose (43).
5. [ ] House: the skies through the kitchen and bedroom windows (15, 25); the kitchen lit like the stair (19); small
   atmosphere (20). Fire: no burning before the flame; the fire as something he does (43). The 114: the new figures
   (44); the last shot reads (45). HUD as above (11). The exhibit lines in the night.
6. [ ] Package and unattended run.

## The one sentence the game has to prove
A court shows three cuts of one night and calls it murder; the player then plays the night uncut, where **a bullet
kills and he is the one man who can cut a bullet out of the air.**

## Decided by the human (Nov 13, 14:45)
| # | Decision | His answer |
|---|---|---|
| 1 | The fights | His brief (Nov 13, 15:00): "I like all the ideas in Combat.md except 3, the crowd doesn't fight." So every rule of `COMBAT.md` for the wife and the brother, takedowns and the disarm included, built cheap half first (A2 to A6), takedowns after, by idea 9. |
| 2 | The house | "I wanna open the door, go up the stairs into a room." Yes to exactly that: kitchen, hall and stair, landing, bedroom door, bedroom, as one shell. Built by script in Blender as the side job. No downloaded house model (a sourced asset: unscored, needs a licence, has no interior that fits). |
| 3 | The last charge | Changed by him (Nov 13, 15:00): "the crowd doesn't fight, the framing is they had no idea he was coming, they should idle and non hostile, surprised at his arrival, and we more or less blender through them." No arena, no enemy logic, no way to fail; he moves freely. The review's form for it and one caution are in step A7. The sword goes. |
| 4 | The street walk | Parked until the Nov 14 evening build is green. |
| 5 | Packaged runs | Yes: one package and one unattended run at the end of each day, never after each change. |
| 6 | The second-draft script | Goes into the game; he reads it by playing the court. |
| 7 | The night and the neon (Nov 13, 18:15, to the side session: "You are the boss") | Decided by the side session: **the night after rain** (cold, wet, moon between clouds, low fog, a light wind; no falling rain), a hotel's pink sign across the yard seen through the bedroom, landing and kitchen windows, a picture house's amber sign on the roofs. Why and what each part costs: `Handoff/house/INSTALL.md`. He has not answered on the weather. On style he has (19:15: "I wanna remain stylised"; 19:45: "Yes, keep the shapes"): the house keeps its shapes and is matched to the film by the game's paint material and hard light at step H (`INSTALL.md`, "Style"). |
Order of work is by score (his word: "I'll leave the scoring to you"): the fights and the first two minutes first.

## To do from the reviews (review two, Nov 14, 00:50; `REVIEW.md` "Review two" says why)
**The human's word on this list (Nov 14, about 01:30): note it in the to-dos; "am sure we'll get to them
eventually." So his notes come first and these wait their turn, in this order, as slots open.** They are the
things that are missing rather than broken, which is why they do not turn up as notes from playing.

**The review's first six:**
1. His note 19 finished, and one more number on the outline: how much it glows (ink in the court, a line of light
   in the night; a tell flares it, a death puts it out). Idea 56.
2. A2 below: the aim line, the aim locked, a bullet cut in its last moment sent back with the knife (the code is
   gated on `bSwordOut`), one bullet kills a gunman who is not Axon.
3. Idea 49: a way past a fight after three takes.
4. A7 as idea 61: the last charge without the sword, as the montage it already is.
5. Exposure per set, the kitchen's lamp at head height, the camera in the hall and on the landing (idea 58 is one
   answer, behind a switch).
6. The day's package and unattended run.

**Then, in this order:**
7. The held shots he flagged (notes 9, 10, 13, 29 to 31, 34), with idea 59 for their motion and idea 64 for a
   sheet of their hands.
8. C4 below with idea 31: the trigger, the frozen frame with its time and stamp, the picture opening at his card.
9. Idea 55: the fight as an argument (`Handoff/words/FIGHT_LINES.md`); no bar on Vee while he will not hurt her.
10. The ten Vee clips into the game behind switches. Idea 57: five angles for the court.

**Also noted from round three of the ideas, for when there is room:** 58 (the walk up filmed from three fixed
frames, behind a switch), 60 (the crowd's surprise from generated video), 62 (the stair cools as he climbs), 63
(the parry's flash made smaller), 64 (one sheet of every held shot's hands). Nov 15: the video (idea 65: captured
from the gate three build), the page, the short dev log (idea 66: the review session writes it), the final
package by 18:00.

## The driver's queue, in this order
- [x] 0. (Done 15:20 by claude-main: builds clean, five commits of the stopped sessions' work, the test kept, Codex's lock broken. Not pushed: waits for his word.) Before anything: build. Codex stopped at 14:23 in the middle of an integration pass: four headers changed
      (`ACPlayer.h`, `ACEnemy.h`, `ACDirector.h`, `ACSoundBank.h`) and a new `Source/AsCharged/Tests` file exists;
      nobody knows whether it compiles. Finish or back out the test file. Then commit the stopped sessions' work,
      one commit per session, saying whose it was, and push. Codex's editor lock (14:21) is stale: break it with a
      message.
- [x] A0. (Built, not played: 618f8b6.) Hands first (faults, not tuning): a tapped right mouse parries for its whole window (today the knife
      drops after 0.12 s, so a tap fails where a hold works); left mouse is never silently dead (remember one
      press; let him fire with the knife up); the bullet leaves the muzzle for the point the camera aims at; a
      crosshair he can see. The test hand taps for 0.30 s and never moves: it cannot find these, a person can.
- [x] A1. (Built, not played: 331f75e. Vertical sync: he types `r.VSync 0`.) Feel: fight speed, acceleration, turn rate, camera arm, side offset and lens as `ac.*` console variables
      (most are `const` today). Hit-stop, a camera kick (none exists) and a shove on every landed thing, his own
      bullets included. Vertical sync is on by default: let him try the fights with it off.
- [ ] **Gate 1: he plays the practice room and the bedroom and sets the numbers himself.** (Under way since 15:45: he plays `tools/play.cmd`, describes, the driver tweaks. Practice room is the combat sandbox: 1/2/3 tools, T new take.)
- [ ] AN. The animation pass (the driver now, by his word). Before more clips are bought or keyed, the cheap ways
      in `IDEAS.md`: 2 (blows retimed on a curve: held wind-up, a two-frame strike, held follow-through), 1 (ragdoll
      on death, pushed along the blow), 3 (a trail on the knife and the gavel), 7 (heads turn to their target).
      Beside it, off the editor: 5 (he performs six moves on his phone, a video-to-motion service, the Kimodo
      intake path) and 6 (Kimodo in-betweens the poses we solved: one 90-minute try on his cut).
      **5b (his yes, Nov 13, 22:00 and 22:25: "a resounding success ... let's get the complete Vee set going";
      claude-vidmo, side):** the same intake fed by a generated video instead of a phone. Ten clips for Vee are
      solved, cut and filmed on her body in the probe (cut, sweep, thrust, parried, two hits, stagger, guard, plea,
      knees): `Handoff/anim/vidmo/` (`set_vee.json` lists each clip, its slot, its cut and its hand shapes).
      **Built, measured, filmed; not in the game, not played.** Rule learnt the hard way: every generated video is
      looked at frame by frame at full size before GEM-X (one came back with three arms and was redone).
      **Next, for the driver:** bring the ten in behind switches (`kimodo_to_vee.sh <bvh> <Clip>`; the clip names
      go into `ACFighter.cpp`'s list), the reverse-grip hold, land times measured at the knife's tip.
      **Fingers (his ask, Nov 13, 23:00):** a solved body has no fingers, so the game's curl layer owns them.
      Two things for the driver: (1) **Vee's own curls fold the wrong way**: by her bones (the thumb's side of the
      hand) `Handoff/held/grip_curls.json` `veev3` Rest_L, Rest_R and Knife_R fold toward the back of the hand, and
      he saw it on her left hand; claude-cast's `fitted/grip_curls_v2_fixed.json` `veev3` folds toward the palm.
      Check with a lit close-up in the game (`hand_shots.py`) and re-write her grips. (2) Five hand shapes per body
      (rest, grip, blade, splay, open) picked per clip and moment from `set_vee.json` `hands`, blended over 0.1 s.
- [ ] B1. The rim and the outline on every body in the game, at the film's brightness, one colour per set. Source:
      `Handoff/art/scripts/ue_figure_materials.py`; the overlay is set in `AACFighter::SetBody` at play start.
      With it (`IDEAS.md`, first section): a tell is the line flaring; death is the line going out.
- [ ] A2. The aim line on every gunman, the aim locked when it appears, the line checked for every shot of a
      string (bullets pass through Vee today); the cut; a bullet cut in its last 0.15 s goes back down its line
      (the code exists, gated on the old sword); one bullet kills a faceless gunman. Ideas 4 (the bullet splits in
      two) and 18 (a rising tone for exactly as long as the line tightens).
- [ ] A3. Tells by light on the outline. A4. Blades press: no backing off between strings; backing away no
      longer wins the first duel. A5. Open, then shoot; the roof: Axon takes three, not fourteen. A6. What ends
      each fight is shown; the steady shot is shown; swords off the screen (practice partner, the kitchen).
- [ ] **Gate 2 (Nov 14, about 12:00): he plays the bedroom slice.**
- [x] Z. (Built: 0e38411, zip 691.4 MB before the house; claude-drive, Nov 13 22:25.) **Size, before the house goes in.** The zip is 884.7 MB against the 1 GB limit (about 115 MB of room if
      the limit is counted in thousands), and the house's 38 pieces, depth maps and clutter are not in it. The
      weight is pictures: Characters 430 MB and Props 347 MB of source, 4K maps of 15 to 19 MB each, and some look
      imported twice (same size: `Image_0` and `Image_01`, `Image_2` and `Image_21`). Cap character maps at 2048
      and prop maps at 1024 by folder, by script; drop the doubles and the first day's bodies from the cook;
      package; read the size. Aim: under 700 MB with the house in.
- [x] H. (Built, not played: 64a4e6f, claude-drive, Nov 13 23:05. The walk up and the door he opens are in; light pass, exposure per set and ideas 26/10 not done.) The house goes in: the side job's pieces placed by `make_sets.py`, the Home beat ends at the bedroom
      door he opens himself (no "SPACE go up"), ceilings 3.4 m, a light pass, exposure and grade per set. Ideas 26
      (doorways that swallow the light, for the way to the roof) and 10 (dust in the shafts of light).
- [ ] C4. The fragments' press becomes the trigger. Idea 24: the exhibit freezes, takes a typed timecode and the
      stamp, and in the night the same frame runs on. Idea 23: sound arrives before the picture on every cut.
      Idea 28: the loading graphic is a film leader, at launch and again at the Director's Cut card.
- [ ] A7. The last charge (decision 3): free movement through an idle, surprised crowd that does not fight. The
      review's form: the step is the attack (he goes through them), the line goes out on each figure behind him,
      bodies fall by physics (idea 1), heads turn as he comes in (7), the murmur thins to silence (21), the count
      runs. **Caution (rule 8, teen-appropriate):** unarmed figures and a man with a pistol reads as a workplace
      shooting. Keep it abstract: the dream hall, faceless figures, the blade and the light, no gunfire on the
      unarmed, no desks, no pleading or cowering, no blood.
- [ ] **End of every day: package (`tools/package.ps1`), one unattended run, the result in the dev log.** (Nov 13, 20:00: OK, end card reached, 843.8 MB.)
- [ ] **Gate 3 (Nov 14, about 19:00): the whole film from a package on his laptop, twice.** After it: fixes only.
- [ ] Fix list so far (his play, Nov 13): switching to fullscreen inside the game crashes it; the brother's fingers on his entry pose; Vee's walk and most attacks look poor (only the spin is good); the judge's paper hand bends wrongly and his gavel strikes sideways; a shot now and then flies off the crosshair's line (seen twice); sword grip; Vee's hair (cloth, 2 to 4 h, after the animations). Next big step by his word: animations.
      Animation pass round 1 (claude-anim, Nov 13 19:35, built, not played): Vee's knife walk, guard and three knife blows (Kimodo; the spin kept); Axon's grip and free hand; the judge's gavel head and page hand. Left: Clyde's parries, Vee's hair.
      Round 2 (claude-anim, Nov 13 21:30, his yes: "I like everything more about the new fixed Vee"): Vee's guard and stab from his Mixamo files through her own bones, her own knife grip, her donor clips re-transferred to her bones, Axon's two-handed aim and level head. Next: re-transfer Axon's, Clyde's and the judge's donor clips (their rests are 15-145 deg off); the new cast bodies need the same. 21:50: Vee looks at Clyde (ac.LookAt); his wife's capture (GEM-X) on Vee as candidates (Cap_*); next: more correction layers (his ask), Axon/Clyde/judge re-transfer.
- [x] C3 (Nov 13, 16:50-19:00): the second draft is in and every line is voiced, with his story calls (Vee's brother Axon, Halloran and Wray, the court never sees the night). Built, played by him in part.
- [x] His Nov 13 night notes, waves A and B (claude-notes, Nov 14 00:35 by the PC clock): built, frames taken, not played.
      See DEVLOG. B1's outline and matte bodies are in (`ac.FigureLook`); the line's tells and death are not.
      Open: the roof's "brick hut" (the stair housing; the generated hut scaled to 4.2 m so its door fits a man, so it
      reads as a cottage). Recommendation: a squat flat-roofed stairhead from the house script in Blender (free, about 1 h).
- [ ] Nov 15: the fix list; gate 4 at about 14:00; freeze 18:00; final package, video, the short dev log, upload.

## Ideas: all approved (the human, Nov 13, 19:30: "I love all your ideas, yes go for them!")
The steps above already carry ideas 1 to 7, 9, 10, 18, 21, 23, 24, 26 and 28. Round two (31 to 54 in `IDEAS.md`)
needs no further yes: each can be undone in under two hours, so take one when a slot opens and show it at a gate.
**The order for free slots:**
1. 49: a way past a fight, offered after three takes. Judge-proofing: do it first.
2. **Approved to try by the human (Nov 13, 19:55), each behind a switch so he can flip between old and new at a
   gate:**
   - 31, `ac.Frame 0/1`: the exhibits boxed to 4:3 with their label and a time of night, each shot re-framed
     closer so both figures stay in; the court under its wide bars; at the Director's Cut card the bars slide
     away in about a second and a half and the picture fills the screen for the first time.
   - 40, `ac.Wireless 0/1` (does not wait for the house): in the kitchen the home tune comes from a point at
     the wireless, small and boxy; in the first duel there is no score, only that tune low and muffled from
     below the floor; the duel piece enters when Axon comes through the door; the rest of the music as it is.
     If the tune reads as comic under the fight, it is off: only his ears settle that.
3. 13 and 43: the gavel moves the room, the gallery answers. The first two minutes.
4. 25: a death rewinds the film, with a slate. 41: the judge's voice for pause and quit only, never inside the
   night (his story call: the court never sees it).
5. 36 and 37, once B1 is in: voices light their speakers; listeners look at the speaker.
6. With step H: 44 (stray bullets put the lights out), 45 (light that moves), 46 (the door at his own speed),
   47 (the walk out, with the wireless still playing if 40 is kept).
7. One sound job off the editor: 16, 20, 42 (trim to the transient, the court's tail, weight under the gavel)
   (built, not heard: 37 WAVs in `AsCharged/SourceAudio/` changed Nov 13 evening by claude-sound, driver to re-import; the
   court's lines are about 1 s longer and the scenes wait for them, see the DEVLOG entry);
   the driver finishes 17 (foley from the bones).
8. The twenty-minute ones: 34 (the stamp as the last image), 33 (cue marks), 52, 51, 30.
9. 32, 50, 38, 39. Then 19, 8, 11, 27, 22, 29 with 35, 12, 14, 15.

Off the editor, any time: 5 (his phone: the shot list is at the end of `IDEAS.md`, files into
`Handoff/capture_in/`), 6 (Kimodo between our poses), 53 (the video's shot list), 54 (the page).
One rule for every piece of screen furniture: **the court is paper, the night is film.**

## The side job (one session, Blender only, when the usage card shows room)
- [x] **Built, not in the engine, not played (claude-house, Nov 13, 18:20-18:55 by the PC clock).** The whole spine
      as 38 GLBs with a placement list: `Handoff/house/INSTALL.md` is the page for step H; pictures in
      `devlog/look/house/`. The bedroom and kitchen keep today's inside sizes and door places. New in the fight
      room: a second window, a chimney breast on the north wall, a 340 ceiling (check the marks). Still to do in
      this lane, if it runs again: the street when decision 4 lifts.
- [x] **Second pass, 19:00-19:40 (claude-house): his steer "remain stylised", and small things.** Surfaces cut to
      a few flat tones, no relief maps; seven generated props placed (boots, coats, umbrella stand, slippers, books,
      wireless, coal scuttle). Built, not in the engine, not played. Stopped with the usage window at 54%.
- [x] **Third pass, 19:20-19:50 (claude-house), after he renewed the Rodin login:** a longcase clock and a hall table
      with a telephone under the landing, a plant on the landing (1.5 Rodin credits, 401.0 left). Built, not in the
      engine, not played.
The house's spine as pieces: kitchen, hall with the stair, landing, bedroom, a front door and a bedroom door that
swing. Walls 20 cm, ceilings 3.4 m, doors 1.4 x 2.4 m, rooms sized for a camera arm of about 2.2 m (kitchen about
8 x 6 m, bedroom about 10 x 7.5 m), one mesh per wall run, true-scale UVs. Start from the uncommitted stair work
(`AsCharged/Scripts/blender/make_stairs.py`). Looked at in Blender from the player's camera height. Hand over:
GLBs in `Handoff/house`, a placement list (positions, marks for the door and the stair top), surfaces from the
tiling-texture generator (under $1, logged). It does not touch the editor, `make_sets.py` or C++; the driver
installs it (step H). Time-box: six hours. If it is not good by then the old rooms stay, with the camera, ceiling
and light changes only.

## Not being built (do not start these)
New settings or menu work (the launch gets idea 28 and nothing else). New tools, probes or test harnesses. Carrying
the bodies.
Cloth on coats. Nanite, order-independent transparency, the world cache. More Kimodo trials than a fight needs.
A sixth set. Anything in `PLAN.md` "Open" that is not on this page.

## The human's own list
- Play at the gates; listen to the new sounds and voices at the first.
- By the evening of Nov 14: team name, the itch.io page, the Epic account email, the end card's line.
- One line for the dev log on what went into the generator for the cast (words, pictures, which).

## For his morning, Nov 14 (the night's work, waiting for his ear and eye; drivers add theirs here)
**claude-vidmo** (motion from video; in the game behind switches, today's clips the default; all pushed):
- [ ] **Vee** (installed by claude-notes): `ac.VeeVid 1` all ten; film `devlog/video/vee_ingame_today_vs_vid.mp4`
      (left today, right new). One at a time: `ac.VeeCut Vid_Slash1`, `ac.VeeSweep Vid_Sweep`, `ac.VeeThrust Vid_Thrust`,
      `ac.VeeGuard Vid_Guard`, `ac.VeeParried`, `ac.VeeHitLight`, `ac.VeeHitHard`, `ac.VeeStagger`, `ac.VeePlead`, `ac.VeeKnees`.
- [ ] **The judge, court (beat 2)**: `ac.JudgeVid 1` generated, `ac.JudgeVid 2` his wife's take; film
      `devlog/video/judge_ingame_today_gen_her.mp4` (left today, middle generated, right hers). Seat height by
      `ac.JudgeVidLift` / `ac.JudgeHerLift` ("forward up" cm, 11 24 and 17 38).
- [ ] **Clyde and Axon, blades and bullets (beat 13)**: `ac.CastVid 1`: Clyde's shot, Axon's aim, shot, hit and his
      drag on the floor after the leg shot. The self-play film does not show them (the camera faces the door): play it.
- [ ] Any clip in any slot: `ac.ClipSwap "Body:Slot=Clip;..."`, e.g. `"Judge:Preside=Vid_JudgeRead"`. Clips not yet
      in the game: Clyde's cut, guard, hit, standing over Vee, the match; two crowd reactions (`Handoff/anim/vidmo/`).
- [ ] **Not measured yet** (needs the editor; for the driver's night queue): joints per clip with
      `Handoff/anim/scripts/joint_limits_clip.py --skeleton <body> --clips /Game/Anim/JudgeV2/A_Vid_JudgeOrder,...`
      (fingers only with `cast_hand_check.py`), hand close-ups (`hand_shots.py`), feet on the floor.
**claude-side** (off-editor; all pushed; nothing replaces a default without his word):
- [ ] **Clyde's argument** in the style he picked (real_b, notyou_b): listen to
      `devlog/audio/side_nov14/clyde_argument_in_order.wav`. In the game behind `ac.ClydeTakes 1` once the driver wires it.
- [ ] **Axon's voice**: the old one is band-limited at 5.5 kHz (measured, the cause of "muffled"). All 16 of his lines
      in a younger voice: `devlog/audio/takes_nov14/*_w.wav` and `CANDIDATES.md`; quick A/B:
      `devlog/audio/side_nov14/axon_old_liam_then_new_will.wav`. Behind `ac.AxonVoice 1`.
- [ ] **HUD look** "the record of the take": `Handoff/hud/hud_mockup_fight.png`, `hud_mockup_door.png`; built behind
      `ac.HudV2 1` if the driver gets to it (spec `Handoff/hud/SPEC.md`).
- [ ] **Axon's chest**: the shelf under the collar evened on top of the driver's slim, `axonv3c_ue.glb`; side-on proof
      `devlog/look/review_nov14/axon_chest_profile.png`.
- [ ] **The roof's stairhead** (his "brick hut reads as a cottage"): squat, flat-roofed, the house's brick, an iron
      door: `devlog/look/review_nov14/roof_stairhead.png`; behind `ac.Stairhead 1`.
- [ ] **A decision (claude-side's script read): the exhibits' words never come back in the night.** Beats 16 and 18
      are "the fragment, whole", but Vee's "I meant everything I said. Everything." and Axon's "Clyde, wait. I'll
      tell them you ran." are said only in the court (`ACDirector.cpp` 2122, 2169); in the night the same moments
      carry other lines, so the player cannot recognise the court's clip inside the whole: the film's whole idea.
      **Recommendation:** the night plays both lines in their place, no new voice: Vee says hers as she dies, after
      "Some of it was only me" (the court heard a plea for her life; the night shows a confession of love); Axon says
      his on the roof as a feint, then raises the pistol (the court heard a boy begging). About 1 h for the driver,
      with idea 24 (the exhibit's frame runs on). Theme scores; nothing else the night does shows it as plainly.
- [ ] **Three weak lines, candidates:** "Better than us" (twice "They'll send others" in a minute), Axon's last line
      (a riddle), "He's our baby" (odd for nineteen): `devlog/audio/takes_nov14/CANDIDATES.md`, last table.
- [ ] **Sound, ideas 19 and 36:** a felt-piano note and a phrase in the duel's key for his cuts (`Handoff/sound/
      cut_phrase.json`), and every voiced line's loudness curve for the speaker's outline (`voice_envelopes.json`).
- [ ] **Submission drafts to read and correct** (none replaces the dev log): `devlog/HOW_IT_WAS_MADE_draft.md` (the
      Glass Box way in: who did what, what went wrong, the pipeline; three facts marked for him to check),
      `devlog/ENTRY_FORM_draft.md` (tools, sourced assets with licences, pre-jam), `devlog/VIDEO_SHOTLIST_draft.md`
      (50 s, gameplay first, cut on the gavel; for the evening capture, idea 65).
- Added without a switch (variety only): second and third takes of the stone and roof footsteps, near miss,
  ricochet, casing and fall; the court's voice on the menu stamps and the pause (idea 41).

**claude-notes (the driver, the night of Nov 14; all built and pushed; switches default off unless said):**
- [ ] **In by default (fixes or his picks):** his two takes ("Eleven years" B, "Not you too" B); the four background
      figures in the gallery (the suit woman added; `ac.NpcCast 0` for the old); Axon on claude-side's chest
      refinement (`SK_AxonV3c`: 30% less deep, the collar shelf evened; side-on in `devlog/look/review_nov14/`); the
      eyes' glow in a 2.2 cm sphere (it caught her hair at 3; `eyes_lit.png`); the extra sound takes.
- [ ] **Switches to compare, each one line on the command line (`-DPCVars=ac.X=1`) or the console in the editor:**
      `ac.ClydeTakes 1` (claude-side's whole argument in your style), `ac.AxonVoice 1` (his younger open voice),
      `ac.MenuVoice 1` (the court answers the menu's stamps), `ac.Stairhead 1` (the squat stairhead on the roof;
      framed: it reads as a stair housing, not a cottage), `ac.VeeVid 1` (Vee's ten clips, reverse grip),
      claude-vidmo's `ac.JudgeVid 1|2` and `ac.CastVid 1`.
- [ ] **Tried and not good enough yet (left off, said plainly):** `ac.HousePaint 1` (the house in flat paint, each
      surface its own average colour) reads pale and loses the floor's grain; `ac.DeepShadows 0.7` barely darkens
      (neither the bounce nor the sky light is what fills these shadows). Frames: `house_paint_try2.png`. The next
      honest step is a grade per set, with you looking.
- [ ] **Measured:** all twenty generated-video clips against joint limits (each body's skeleton): no elbow, knee or
      wrist past its limit; arms pass through each other 2-7 cm in Vee's parried, stagger and sweep wind-ups, and
      Axon's sleeves touch (<1 cm) in his two-handed aim and shot.
- [ ] **Not proved:** the mouse over Moonlight (the game now re-takes the hold whenever it drops, logged `ACMouse:`);
      only your full circles prove it.

## Truth about the other design files
`PLAN.md` is the Nov 11 plan with later notes; its day table and score table are history. `SCRIPT.md` draft two is
the words (its "order of the film" is superseded: the court opens). `STORYBOARD.md`'s first block overrides its
table. `COMBAT.md` and `Handoff/house/HOUSE_PLAN.md` are proposals, trimmed by decisions 1 and 2 above.
