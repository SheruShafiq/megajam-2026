# NOW — what is being built, in what order, by whom

**Read this first, every session. One page.** If your task is not on it, say so to the human and on the board before
you start. Only the human or the review session changes the order; whoever does a line ticks it.

Last edited by the review session: Nov 14, 14:50 local (review three: [REVIEW.md](REVIEW.md), last part). The page
was cut from 308 lines to this; the Nov 13 queue, the ideas' order and the morning lists are in git history and in
`REVIEW.md`. His notes of this morning, word for word: [Handoff/HIS_NOTES_NOV14.md](Handoff/HIS_NOTES_NOV14.md).

## His first pass of the 05:12 build (Nov 15, 14:25-14:44, 21 notes): all addressed in the 15:10 build (driver: claude-main)
Liked: the street opening ("makes the experience 50x better"), the new key hints, hold F to strike the match.
Done, with what was seen: the death slate's keys (the window-loss hold hid the held screen under the slate; held now
draws on top, no hold while fallen, a click is always another take) · walls and doors lifted by a shot now always come
back (a stale flag; and doors/stairs/glass never lifted) · the screech was the telephone (8-12 kHz, flat in his ear):
muffled and quieter; the knife draw -10 dB · the parry's pencil cut and red stroke off (`ac.ParryMarks 1`) · the burn
replaced by a smooth fade and a dimming frame (`ac.FilmBurn 1`) · the street's Home mark, F opens his door, the front
door and the hall, the kitchen door shuts behind him (seen in the editor) · F to talk to Axon (seen) · one voice per
speaker (`SpeakAs`) · Axon's lines on his first strings, not on the roof, not at the plea · the kitchen moon at half ·
Axon 15 cm off the counter (the cabinet not reproduced) · `lane/charge` merged (the 141 after his plays), L_Main rebuilt.
**Waiting on him:** his notes on the street's call; then N2 (his "Try N2 after my test"), only if the clock allows
after his second pass (the fixes come first; freeze 18:00).

## Every note he has given, checked (his word, Nov 15 01:40: "no tests from me until every single feedback point I already gave has been addressed")
Driver: claude-main. Sources: `Handoff/HIS_NOTES_NOV14.md` (48 notes), his second play (below), his third notes and
the blind play (`DEVLOG.md`), the gun pass, the tone note, the light pass, the street. "Seen" = in the packaged run's
frames of 01:23 (`selfplay`, one or more a scene) or in close frames; nothing here has been played by a person.
**Seen done:** 1/7 judge steady (generated); 2/46 page sound gone; 3/8 ink on skin only, clothes their own; 4 judge out
of the desk; 5 eyes glow; 6 gavel on the block; 9 Vee's exhibit a two-shot, she kneels; 10 no speaker names; 11 the
key row; 12 shot on the click, no gavel on the cut back; 13 charge whole, then the scene; 14 end of reel, the slate;
20 small atmosphere (steam, clocks, drips, plate); 22 the wash, her blow from behind heard; 24/42 the gun pass (P1-P7);
27 damage on arrival; 29 blends; 30 Axon without the camera; 33 his apology in sight, voices placed; 35 she strikes
on the approach; 38 the room answers shots; 40 no vanishing at the cut; 41 no bar in cut-scenes; 44/45 the 141's
figures and last shot (the lane's, merged); 47; 48 the end title smooth. Second play: reticle, key row, end card,
gavel's face, judge's outline and gaze, grief not battle cries, the slate serious. Third notes and blind play: as
`DEVLOG.md` lists them (141, the dock's framing and bowed head, stairs marker, court prompt, roof fall, apply button,
Vee's end, audio levels, combat tips). Tone: no marker face, no wiggle.
**Open, in this order (driver):**
- [~] P8. **Performance before alignment** (his yes, Nov 15 02:53; driver: `claude-main`; first slice built 05:05,
      **waits for his yes before it widens**): the end of the bedroom, his raise on kneeling Vee is one generated take
      on his body (`Vid_ClydeRaise`), the solve only bending its last 20 degrees onto her; the shot kicks in his arm
      before the black. Film for his yes: `devlog/video/p8_vee_before_after.mp4`. Switch back: `ac.ClydeRaise 0`.
      Settle: not shown (the black falls 0.1 s after the shot, killing implied); the take ends aimed.
- [x] A1. The kitchen's window sky and light, the kitchen lit like the stair (15, 19): never checked.
- [x] A2. The bedroom's sky through the window (25): the hotel across the yard painted as a moonlit backcloth (it was a void).
- [x] A3. The camera at walls (31): three bedroom corners, the camera stays in.
- [x] A4. Bars and a lost HUD mid-fight after Vee killed him (second play): found in the code (story-shot flags outliving the shot); the HUD now follows the real camera, retakes and the roof start in his hands.
- [~] A5. Things vanishing with ray tracing on (second play): not reproduced (kitchen and bedroom with ray-traced shadows and hit lighting on); the package's run will try it too.
- [x] A6. The menu flashing back after "As charged" (second play): checked, the end holds its title and camera report and waits for F.
- [x] A7. Vee standing, then snapping to her knees: the exhibit opens on a splice's black that lifts with her down.
- [x] A8. Clyde turnable by mouse in an exhibit (second play): the mouse no longer turns him there; his hand is the gun pass's.
- [x] A9. The kitchen: they look at him, the loops blend (in the code since Nov 14).
- [x] A10. Steps and splashes down (C1), water from the jug at the washstand.
- [x] A11. Axon's limp at its own pace, gone only out of sight (in the code since Nov 14).
- [x] A12. The fire: he rises from the match's crouch and stands watching it burn; the fire heard from the flame (to be seen in the package's run).
- [x] A13. "F — walk away" in the court's fire exhibit (and on by itself), "F — answer" at the verdict, "Axon is gone" once he is. The stray "L" before the bedroom's key row: found (Nov 15, 03:45): the off-screen foe chevron, pointing down and aside at the bottom left, read as an L; now a solid arrowhead on a ring round the middle, never over black (`ac.FoeMarker 0`: the old mark).
- [x] A14. The light pass: L1's embers light the floor, L2, L3, L4 (below).
- [x] A15. (lane `claude-street2`, his yes ~03:10; merged into main 27162120, L_Main rebuilt by the driver) The street opening S1-S5 (below).
- [x] N1. (lane `claude-fg`, not the driver; proven on `lane/fg` 03:20: packaged run presented generated frames, on by default, his feel call, DEVLOG Nov 15 02:27) (his yes, Nov 15 02:30, via claude-nvidia) DLSS Frame Generation + Reflex, the rest of DLSS 4.5 for the RTX
      Award. NVIDIA's zip (`D:\t\dl\plugin.zip`) has `StreamlineCore`, `StreamlineDLSSG`, `StreamlineReflex`; the
      Nov 11 probe compiled them on 5.9 after `tools/dlss59-port.ps1` and they reported supported and loaded. Copy
      them into `AsCharged/Plugins`, enable in the `.uproject`, on by default where the card supports frame generation
      (RTX 40/50), a switch beside the DLSS one, Reflex on with it. **Time-box 3 h; fallback: off, today's DLSS
      alone.** Proof: a packaged run's log showing frame generation active. Also, free: the next package's log must
      show `Creating NGX DLSS Feature` (DLSS Super Resolution has never been proven in this game's package).
- [x] N2. (claude-main, Nov 15 15:20-15:35: r.RayTracing.Nanite.Mode 2 on, every mesh already Nanite, CLAS 22 MB of a
      128 MB buffer, r.RayTracing.Culling 1; the kitchen looks the same on and off; in the 16:10 package, not played.
      For the entry form: the engine's own cluster ray tracing, not NvRTX.)
      **(his word, Nov 15 ~13:35, asked on the test list: "Try N2 after my test". Driver: claude-main, after his
      test and its fixes, nothing on the PC while he plays.)** (same yes) RTX Mega Geometry through the stock engine: `r.RayTracing.Nanite.Mode 2` (cluster acceleration
      structures, NVIDIA's NVAPI cluster ops; see `NaniteResources.cpp`, `WindowsD3D12Device.cpp`) with
      `Scripts/nanite_props.py` run on the dense generated props (written, never run). Judge on frames from the
      player's camera and a package (zip size, frame time); may bear on A5. **Time-box 2 h; fallback: Nanite.Mode 0,
      props as today.** On the entry form describe it exactly so: the engine's cluster ray tracing, not NvRTX.
      Not reachable on 5.9 (checked): RTXDI, RTX GI, RTX path tracing, LSS Hair (NvRTX stops at 5.8), ACE (plugin
      stops at 5.7; our bodies have no face shapes for Audio2Face).
- [x] N3. (lane `claude-fg`, not the driver; done on `lane/fg`, framed in `devlog/look/nov15/fg_settings_*.jpg`, not played) (his ask, Nov 15 02:45) The settings' upscaler text plainer, no vendor names (rule 15d): "AI upscaling renders
      fewer pixels and rebuilds the full picture with a neural network on your graphics card's AI cores" plus "On this
      machine: running / not available, the engine's upscaler is used" from `ACUpscale`. Frame generation the same
      way if N1 ships. 20 min. The award answers that name NVIDIA: `devlog/ENTRY_FORM_draft.md`.
- [ ] His: P4's sheet (`devlog/look/nov15/p4_gun_sheet.jpg`), yes or no per tile; the lane's newer 141 (merge is his call).
- [ ] **His test of the 05:12 build** (his ask, Nov 15 ~13:20: "Give me a complete list of everything to test for ... I'll
      conduct extensive testing"): the list is `Handoff/PLAYTEST_NOV15.html` (171 lines in play order, the IDs he
      reports by; published privately for his phone). Nothing loads the PC while he plays. Codex's three left over
      (the match on pad Y, P on a fall's slate, main menu after a fall; K1-K3 on the list) are edited in the source,
      not built: built and checked when he stops playing. Y6, the RTX award: his answer "Try N2 after my test" (N2
      below). Started for him ~13:40 from a fresh unzip (`D:\t\playtest_0512`); the two idle lane editors (street 48%
      of the GPU, 114 11%; both checkouts committed, both sessions idle since ~03:00) closed first. **Not in this
      build:** `lane/charge`'s 32 commits since its Nov 14 merge (his second to fourth plays of the 141); merge is his
      call (its blood: a brief spray, the floor's drops gone in 3 s, so inside the Teen rule).
- [x] Codex's review (02:53): silent easing removed (his ruling Nov 14 14:45; `ac.RetakeEase 1` restores); claude-fg's
      crash (five raw static assets) rooted; shots finding the marked foe within 6 m kept on purpose (his note 15: shots
      must land where he aims with Vee close; a muzzle-blocked check brought that back at doorframes). The package's
      self-play now saves and restores his saved settings and progress around itself.
- [x] A1 done 02:10 (the pendant a pool, the fill cut, the sky lifted, moonlight in): framed, not played.
**His question, Nov 15 02:05: are we using every trick of action games and films (camera, lens, post, UE features)?**
The driver's answer, from the code: no. In: fixed exposure, grain, vignette, bloom, letterboxed story shots on long
lenses, an aim lens, a hand-held night, hitstop and slow beats, Lumen with hardware rays, virtual shadows, volumetric
fog, Niagara, the upscaler. Missing, built in this order with A4 to A13 between them where they are fights:
- [x] C0 (checked: N stops at the end card, the end waits for F; the quit he saw was the exit command, a menu line) The end: the film returns to the title, never quits; N stops at the end card (his play, relayed by
      claude-charge: he took the quit for a crash). Also A6.
- [x] C1 (the levels done, `ac.SoundLevels`; room reverb NOT done, by choice: one reverb under every sound, the court's voice he praised included, could not be judged without listening; it waits for an ear) The mix (his: "our audio suite across the board needs better balancing"): every sound measured once
      (loudest 400 ms) and given a gain so each lands at its kind's level (speech -16, impacts -20, gunfire -18, beds
      -24 dBFS); and each room its own reverb (small rooms, the hall, the court, open air).
- [x] C2 (`ac.Punch`, `ac.RunWiden`, `ac.CamAssist`, rumble) The fight camera: the one attacking him kept in frame (the camera eases its turn so both read), a punch-in
      of a few degrees on an exact parry and a bullet cut, a little wider on the dash, a real camera shake on blows
      given and taken, and the pad's rumble with them. Each a console variable.
- [x] C3 (`ac.Focus`) Focus: depth of field in every composed shot (story shots, exhibits, the dock, Vee's and Axon's ends),
      focused on who speaks or acts; a little while aiming. `ac.Focus 0` restores.
- [x] C4 (`ac.Grade`) A grade per reel, for the theme: the court's version flat, cool and paler (evidence); the night, the
      director's cut, deep blacks and the warm and cold of its lamps and moon; the fire and the 141 their own.
Not now (too late to do well): Sequencer rewrites, shot-reverse-shot for every line, motion matching.
**If the clock runs short before 14:00, the street (A15) is the one cut,** as its own line allows (fallback: today's
opening); the decision is his.

## The clock (local time, UTC+1)
- **Today 19:30: lanes merged, package, unattended run. 20:00: gate three, he plays the package on his laptop.**
- Nov 15: his morning play; fixes only; gate four about 14:00; **freeze 18:00**; video, page, short dev log.
- **Submitted by the human Nov 16, 00:00.** Hard deadline 02:59.

## Who works where
- **The driver, claude-main: this checkout and its editor (port 18059).** Nobody else builds, saves or plays here.
- **Lanes in general: no** (the human, 14:45, on hearing each agent needs a checkout of its own: "it doesnt work
  as well as I was hoping. So nevermind that"). No house lane: the house stays the driver's (item 5).
- **One exception, started 14:55 on his yes: `claude-charge`, an agent on the 114 alone** ("if it's possible for an
  agent to just endlessly make the most fun combat possible by himself without disturbing the driver yes. That
  includes animation, sfx, HUD everything"). Its own checkout `D:/code/UGJ-lane-114`, branch `lane/charge`, port
  18061; rules in `CLAUDE.md`, "Lanes". **The 114 is off the driver's list.** For the driver: (1) when the board
  says its fallback is pushed (the montage with no sword and the new figures), merge `lane/charge` before the 19:30
  package; (2) the full scene is merged only after he has played it from that checkout and said yes, at the latest
  Nov 15, 12:00; otherwise the fallback ships. Its hooks in shared files are small and inside the Rampage code.
- **Three more lanes, his word Nov 15 ~03:00: "start parallel lanes that won't conflict or wait on each other".**
  (1) `claude-fg`: N1 and N3 (frame generation + Reflex, the settings' upscaler text), its own checkout
  `D:/code/UGJ-lane-fg`, branch `lane/fg`, port 18062; files: `AsCharged/Plugins/Streamline*`, the `.uproject`'s
  plugin list, `ACUpscale.*`, the upscaler lines of `ACSettings.cpp`. **N1 and N3 are off the driver's list;** the
  driver merges `lane/fg` before the package if its board line says proven. (2) `claude-sound`: files only, no
  editor: the street's call (S4: lines for his yes, then voice), the street's air, A10's tap and running water, A12's
  fire before the flame, into `Handoff/sound/lane/` with a wiring list; the driver imports and wires. (3)
  `claude-writeup`: `devlog/HOW_IT_WAS_MADE_draft.md` into the Glass Box page and `devlog/VIDEO_SHOTLIST_draft.md`
  into a cut list, from `DEVLOG.md` and `devlog/look/`; no editor, no game files.
  (4) `claude-street2` (his yes ~03:10): the street opening S1-S5, its own checkout `D:/code/UGJ-lane-street`,
  branch `lane/street`, port 18063; files: `/Game/Street/` assets, its own `build_street_lane()` function in
  `make_sets.py` called by one line, the opening beat's hook in `ACDirector` kept small. **A15 is off the driver's
  list;** the driver merges `lane/street` and rebuilds `L_Main` if its board line says good by its hour.
- **Usage is no longer the limit** (14:20: five-hour window 11% with three sessions, weekly 2%). The driver never
  stops for usage; background jobs and sub-agents for work off the editor are fine again.

## Today, Nov 14 from 13:30: his play of the night build (48 notes), the queue. Driver: claude-main, in its own session
His verdicts: **Axon's new voice yes, Clyde's argument yes** (both default now); his wife's judge take shakes: the
generated judge (`ac.JudgeVid 1`) instead; everything else he did not object to stays on. **The exhibit lines come back
in the night: yes** ("a huge oversight"). **Animation is the driver's today** (his answer, 13:40). **HUD:** the mockup
is "good" but too busy: "minimalist, very animated, in theme ... cool little touches ... be clever about it".
Mouse over Moonlight: Moonlight's absolute (remote-desktop) mouse mode, not the game (log: capture and raw input on).
Done = ticked here; a line not reached by 23:00 says so. Numbers are his notes.
1. [x] (claude-main, built and framed, not played) Opening: judge on the generated clips (1, 7), his shake measured and smoothed, Clyde's too (8); out of the desk
   (4); the gavel meets the block (6); the ink on skin only, clothes and hair as they were (3, 8); the eyes really glow
   (5); the page-turn sound rare and quiet (2, 46).
2. [x] (claude-main, built and framed, not played) Court cuts: the charge read whole, then the scene's lines (13); Vee's exhibit a two-shot, she kneels and looks
   up at him, his gun on her (9); the shot's sound on the shot, no gavel on the cut back (12); no speaker names (10);
   "end of the court's cut" and the night opened by a slate with a take number that counts his retakes (14); the end
   card's zoom smooth (48).
3. [x] (claude-main, built; framed in part: the camera at walls (31) not checked) Fights: damage when the knife arrives, not before (27); each attack telegraphed (26); she can strike on the
   approach (35); she stands on the floor (23); Axon comes in without taking the camera (30); "I'm sorry" while he is
   in sight, voices placed in the room (33); no vanishing at the cut (40); no red line in cutscenes (41); the camera
   never outside the walls (31); the music through the bedroom door (21); a sound on her blow from behind (22); the
   room answers shots and blades (38).
4. [~] (claude-main: video clips for wash, limp, kitchen, the match, over her; pistols turned, not right in every pose; blends floored) Animation: hands on the grips (24, 42); blends between moves (29); Axon limps out (32); washing his face (22);
   the kitchen alive (17); the fire's pose (43).
5. [~] (claude-main, 22:45 check: HUD, the exhibit lines in the night, the fire lit by his match, small atmosphere: done;
   the 114's figures: the lane's, merged; NOT checked: the kitchen window's sky, the kitchen lit like the stair) House: the skies through the kitchen and bedroom windows (15, 25); the kitchen lit like the stair (19); small
   atmosphere (20). Fire: no burning before the flame; the fire as something he does (43). The 114: the new figures
   (44); the last shot reads (45). HUD as above (11). The exhibit lines in the night.
6. [x] Package and unattended run. (claude-main: eight packages Nov 14, each to the end card; his word 22:45: no more unless he asks.)

**His word, Nov 14 17:00: the 114 lane stays an experiment and is not merged into tonight's build.**

## His second play, Nov 14 16:15 (driver: claude-main), in this order
Liked: the judge steadier, Clyde's ink and eyes, the wash with sound, the window view, the fire's clip, the ending,
the HUD strip, the reload turn. To fix: guns held by the grip (Clyde and Axon) and put away when not in use; a
cut-scene bar and lost HUD mid-fight (Vee kept killing him); the fight too slow; the reticle a single reactive dot;
the key row redone; the end card overflowing; the menu flashing back after "As charged"; the gavel striking with
its side; the judge in the desk, too dark, a thick outline on hair (Clyde too), his eye and aimless head; he could
look at the cursor; Vee seen standing then snapping to her knees; Clyde turnable by mouse in the exhibit and his
hand in his side; Axon's exhibit hides Clyde; the kitchen's loops jump, nobody looks at him, an empty stove;
footsteps and splashes too loud, a tap and running water; Axon limps too fast and vanishes in the doorway; Clyde
faces the house to light it; grief, not "hiyaa", in the fight; the take slate less jolly.

## The blind-play build, Nov 14 ~21:15 (his ask, 20:40: "a full game test run including the 114 scene and all your work so far, my wife will be doing a blind play through")
`lane/charge` merged into main (conflicts: the eye glow, both kept; the fal log). Level rebuilt. Shipping zip
`Packaged/AsCharged/Dev_AsCharged.zip` (660.5 MB): from a clean folder, unattended, to the end card through the 114
(114 / 114), no crash, 16.6 ms mean with the editor closed. Unzip anywhere on the other PC and run `AsCharged.exe`.

## While he was away, Nov 14 18:00-20:00 (claude-main; built and framed, not played)
His third notes all built (`DEVLOG.md`, 17:00-19:30). Then, his "test it rigorously ... come up with new ideas":
flaws found by looking (the stove's steam had never run, the pot hung 12 cm up, Vee stirred the air, the clock on the
architrave, the first unattended run stuck at the kitchen door) fixed; small things: the kitchen clock's tick and
second hand, the street through the bedroom window, the hall clock by distance (idea 70), the telephone and the
creak (69), the film holds when the window loses the front (67, tested), the camera report after the end title (73).
**Known, not fixed:** Vee's long hair swings out stiffly when she bows her head (skinned to the head; two re-weights
in Blender tore it, reverted; the fix is hair bones, a refit). **To ask him:** count four says 114 (his note said 141).

## The gun and pose pass: the driver's next job, before the idea store's lines (his word, Nov 14, 22:30)
His words: "5 sessions were told many times to fix how Clyde holds his guns, and even now it's barely sensible. I
really want the human motion to look and feel good." Asked who does it: "Give it to claude-main." Looked at by
`claude-poses` in the 22:05 package's own frames at full size: `devlog/look/nov14_day/gun_holds_run_2205.jpg` (the
exhibit on Vee: an open flat hand, the pistol under it; point blank: the pistol tipped 45 degrees out of the fist,
aimed over her head; the two-shot: in front of the knuckles; lowered: off his cuff; Axon at the door: perched
between two fists; "He raises it": muzzle at the floor, the knife held at its guard).
**Why it never held:** the pistol is turned inside the fist every frame (`ACPlayer.cpp:249`, up to 35 degrees), so
a close-up while aiming straight passes and every other angle breaks; the hand was never posed round this gun
(`ACFighter.cpp:1040`: a formula from a sword's grip point and rest-pose knuckles, curls made for other things);
the player, the enemies, the exhibits' forced aim, the lowered gun and the 114's arsenal each hold it their own
way; and the one who changed it judged it, by eye, at sheet size. An agent's eye does not settle a hand.
In this order; time-box: guns right in every scene by 05:00, or `ac.GunHold 0` (today's hold) stays the default:
- [x] (claude-main, Nov 14 23:30: solved per body against the real meshes, `ACGunHolds.inl`; not played) **P1. One hold, made once, rigid.** In Blender, on each body that holds a pistol (Clyde, Axon, the faceless
      gunmen): the hand posed round the real pistol mesh (the web of the thumb high on the backstrap, three fingers
      round the grip, the index along the frame, the barrel parallel to the forearm and above it), exported as a
      socket and that body's finger pose. Also posed once each: lowered at his side, and the support hand.
      The in-fist turn, the knuckle formula and `ac.PistolTurn` go. Switch back: `ac.GunHold 0`.
- [x] (claude-main: about the shoulder, 12 passes, 120 degrees; the wrist held straight) **P2. The arm aims, not the gun.** After the clip, the right arm solved (the two-bone solver already at
      `ACAnim.cpp:833`) so the barrel's line passes through the target; the left hand pinned to the support point
      when two hands hold it. One function in `ACFighter`, used by the player, `ACEnemy`, the exhibits and the 114.
- [x] (claude-main, Nov 15 00:30: whole film unattended, 2 lines left, both a read race in the 114) **P3. Proof by numbers, in the self-play log** (named here, so it is allowed: no new tool, lines in the run's
      own log): whenever a pistol is out, barrel to forearm under 15 degrees, barrel to target under 2 degrees while
      aiming, grip's middle to the palm under 1.5 cm, wrist inside the limits `cast_hand_check.py` already has. A
      breach prints the beat and the time. Not done until an unattended run prints none.
- [~] (claude-main, Nov 15 01:25: the sheet is `devlog/look/nov15/p4_gun_sheet.jpg`; no reload caught; waits for his yes or no per tile) **P4. His eye, once:** one sheet of twelve close-ups from the game's camera in the game's light (the six
      moments above, the roof, the 114, a reload, a walk with it lowered). He says yes or no per tile. "Built, not
      played" until then.
- [x] (claude-main: Clyde's left a hammer grip, Vee's right reverse, solved like the guns) **P5. The knives the same way** (Clyde's left, Vee's): the handle in the fist, not the guard.
- [x] (claude-main: Axon's plea, Clyde's knife stance, Clyde before the house, from generated video) **P6. Only then, the worst five body poses,** not a pass over everything: Axon on the roof (both fists up,
      nothing in them), Clyde idle in the 114 (both arms hanging stiff, away from his body), and three the driver
      picks from the same run. His dock pose stays: he loves it.
- [x] (claude-main, Nov 15 00:55: in the figure material; framed lowered, dark and close; not played) **P7. Clyde's glove can be read (his yes, Nov 14, 22:45: "Yes, add it"), before P4's sheet.** It is black on a
      black coat and cannot be seen lowered or in the dark. A grey knuckle line like the coat's seams: the edges of
      the fingers and the knuckles, in the ink the coat already has, no more than that; his model is not
      regenerated or reshaped. In the material first (the glove's own edge light, tuned at the film's grey of 5);
      if it has to be in the texture, through the image tool on his own map, never drawn by hand. Axon's gloves
      already read (frame 5 of the sheet): that is the level. Switch back: `ac.GloveInk 0`.
- [~] (claude-main, Nov 15 05:05: the first slice built, measured in play and filmed, `devlog/video/p8_vee_before_after.mp4`; waits for his yes) **P8. Performance before alignment** (his yes, Nov 15 02:53, after the reviewer council).
      **Owner: `claude-main`, end to end:** base animation, retargeting, procedural correction, weapon contact and
      camera. Others may supply assets, not independently patch the same performance. P1-P7's numeric and still
      checks do not establish that the motion is finished.
      - First slice only: Clyde facing kneeling Vee, lowered -> raise -> aim -> fire -> settle, with both bodies
        present. Use a suitable existing clip first; if none works, make or obtain this specific performance,
        not another generic pack. Inspect it retargeted to Clyde, in the game's own light.
      - Keep the fitted rigid grip. The base performance establishes shoulders, elbows, torso and support-hand
        contact; procedural aiming makes small corrections, not a hanging arm swung up by as much as 120 degrees.
        Larger gameplay aim changes recruit torso/body facing. Downward story aim needs an appropriate base pose.
      - Treat framing separately: read the threat and both reactions in story shots; check roof movement and cover
        from the real player camera so props cannot hide Axon. Fix blocking/camera/placement, not anatomy to suit a shot.
      - **Acceptance:** contact/alignment checks reject geometric faults; close-up motion proves stable contacts
        and plausible movement; the player-camera sequence proves readability; the human approves the performance
        and tone. A clean log or one still cannot replace any gate. Use existing capture tools; no new harness.
      - **First handover:** a short before/after of that complete Vee sequence for his approval, not a full-game
        playthrough. Only after his yes apply the approach to standing aim, walking with the gun and Axon.
      - **Time-box:** two hours for the first slice, then show the result and reassess with him; no automatic
        widening. Keep the current implementation recoverable; unapproved work is not called finished or propagated.
      - **Theme:** the complete night must make the act and its hesitation legible, not merely point the barrel.
      Added by Codex; documentation only, uncommitted. Board unavailable (sandbox local-network restriction);
      the human explicitly permitted this narrow update without a claim. No game code or editor changes.
**What waits for this:** widening P8 beyond its first approved performance. Hands are in every scene a judge sees.

## The street opening: the driver's, after the gun pass's P1-P4 (his word, Nov 15 small hours: "Yes, hand it over")
Built by `claude-street` in Blender only (commits a718678c, ac5c4849): 25 new Rodin pieces plus five from Nov 12,
161 placements, frames in `Handoff/street/preview/`. His brief: Clyde steps off a bus at the end of his street, on a
call from the agency, refusing ("I won't do it, no matter what"); he cuts the call and walks home. Dark street, lamps,
a small bar with neon, moonlight, stars. Theme: the night the court never saw, opened as the first take of his cut.
Time-box 4 hours from the start; fallback: the night opens as today, the street stays in the dev log and the video.
- [ ] **S1. Import** the fitted GLBs `Handoff/props/generated/SM_St*.glb` (plus `SM_StreetLamp`, `SM_Car`,
      `SM_Bicycle`, `SM_Dustbin`, `SM_Bench`) the way the Nov 12 pieces came in; ground from the three tiling
      pictures in `generated/fal/street_*` (road 3 m, paving 1.2 m, gardens 2 m a tile).
- [ ] **S2. Place** from `Handoff/street/street_layout.json` (Unreal cm and yaw, one entry per placement) in
      `make_sets.py`, with collision on houses, walls, cars, bus and lamps. `build_street.py` is the reference.
- [ ] **S3. Light it in the engine:** warm point lights at every lamp's lantern (about 4 m up), moon as a cool
      directional light, emissive on the windows (yellow parts of the texture) and on the three neon signs (their
      bright tubes), the film's grey of 5 in mind. Blender's glow is only the reference.
- [ ] **S4. The beat:** player spawned at the bus, the call as voice (fal speech, Clyde's voice, lines to write with
      him), hang-up, free walk to the door, the cut at the door. Feel numbers his.
- [ ] **S5. Frame it** from the player's camera, then his play. "Built, not played" until then.

## From the idea store, on his yes (Nov 14, 20:50: "I like all your ideas ... add them to the driver's work list")
Round four, `IDEAS.md` 67-74. Built already: 67, 69, 70, 73. Tried and taken out: 74 (breath does not show in the
roof's light). Left for the driver, tonight or before gate four; after 14:00 on Nov 15 nothing new goes in:
- [x] (claude-main: "C — Continue from" under the title; framed) **68. "Continue" on the menu** (30-40 min; his yes covers the menu work): the furthest scene reached saved as
      one number in the settings file; the menu's first line "Continue · the roof"; Begin still starts at the court;
      once the court has been seen, F runs a court line on. A crash on the roof must not cost a judge the court again.
- [x] (claude-main) **72. Cue marks** (20 min): a small circle top right as a scene's last line begins and a second before the cut.
- [-] (dropped: the pencil look was withdrawn by his tone note, Nov 14 night) **71. The menu's pointer as a grease-pencil cross** (15 min): with the UI theme if he says yes to it
      (`devlog/look/ui_theme/workprint.html`, the same pencil); alone if not.
**Round five, his yes Nov 14, 22:25 ("Yes, all of it"); the worked form of each is in `IDEAS.md`, 75-83.** In this
order, cheapest and surest first; what is not in by gate four (Nov 15, 14:00) is not done:
- [x] (claude-main, built; framed in part; not played) **75. The telephone again, at the fire** (10 min, `phone_ring` exists): it rings in the hall while the fire's
      prompt waits and stops when the hall takes fire.
- [x] (claude-main, built; framed in part; not played) **76. Her plate outside the bedroom door** (20 min; `KitchenPlate`, `NS_Steam`, one line in `make_sets.py`):
      on the landing from the moment she is in the room, steaming; no word, no prompt.
- [x] (claude-main, built; framed in part; not played) **77. The director's note on a retake** (30-40 min; a field on the player for what struck him, so a restart):
      under CUT, one pencilled line naming what ended the take and what answers it; six notes; from take two.
- [x] (claude-main, built; framed in part; not played) **79. Stage directions for the story sounds** (20 min): "(downstairs, the telephone)" where the subtitle goes,
      for the six or so sounds that carry story; on with the subtitles.
- [x] (claude-main, built; framed in part; not played) **78. In the court his keys change nothing** (30 min): an exhibit's shot comes after four seconds if he has
      not fired; at the first plea he presses to answer and the reel ends on him (no press: after four seconds).
- [x] (claude-main, built; framed in part; not played) **80. This scene's keys on the pause screen** (15 min), as a margin note in the Workprint's pencil.
- [x] (claude-main, built; framed in part; not played) **81. He holds the match** (15 min): F held a second and a half, the circle closing; let go and it waits.
- [x] (claude-main, built; framed in part; not played) **82. The door he left open** (10 min, check first): open in the fire's shot, the hall's light across the path.
- [x] (claude-main, built; framed in part; not played) **83. A hand-held night, a locked-off court** (20 min; `ac.Handheld`, 0 is today): his number to set.

**The light pass: after 75-83, not before (his word, Nov 15, 00:20: "Only after 75–83").** The night is the uncut
film, so it gets real light; the court stays flat (theme). Night only, fights first. Estimate 3.5 h, so count 6; still
under the 14:00 rule: what is not in by gate four is not done. Each piece: frames from the player's camera, in
motion; slow and steady (no jitter: his tone rule). Through `make_fx.py` / `make_sets.py`, Niagara and materials only.
- [x] (claude-main, Nov 15: bent air, sparks that skitter, embers that light the floor; `ac.BulletCut`, `ac.EmberLight`) **L1. The bullet cut is the best moment in the game** (ideas 3 and 12, 1 h): a ring of bent air where the
      blade meets the bullet; the sparks collide with the floor and skitter; three or four carry a small light
      that lights the floor and his face as they die. Tuned for the film's grey of 5.
- [x] (claude-main, Nov 15 03:05: the shafts in the air, dust in them; `ac.Volumetric`) **L2. Air you can see** (idea 10, 1 h): volumetric light shafts with slow dust through the bedroom window and
      the kitchen. Costs frame time on his 4060: measured in a package. Switch: `ac.Volumetric 0`.
- [x] (claude-main, Nov 15 02:50: branches and rain in the moonlight, kitchen and bedroom; `ac.MoonMotion`) **L3. Light that moves** (idea 45, 1 h): a light function on the moon's lamp throws slow branch shadows and
      rain running down the pane across the bedroom wall. Switch: `ac.MoonMotion 0`.
- [x] (claude-main, Nov 15 02:40: framed in part) **L4. A trail on the knife** (idea 3, 30 min): a Niagara ribbon on the tip, only on a committed blow, so it is
      also the tell (note 26). Switch: `ac.BladeTrail 0`.
Not in: lamps shot out (idea 44, gameplay this late); the 114's light (the charge lane's).

## Added by review three: things that are missing, so they never become a note (driver; why: `REVIEW.md` A and B)
- [x] **R1. A way past a fight, on the slate, before any other fight work (30 min). Decided by him, 14:45:** "if u
      die thrice the game offers to skip forward. Not ease the fight silently or just skip forward." So: after the
      third death in a scene the slate carries a third choice (in his cinema terms: "Print it") and the film moves
      on to the scene's end. An offer, never automatic; the fight itself is never made easier behind his back.
- [x] **R0. The end card, decided by him, 14:45:** "Made in four days by one person and a room full of machines."
      (`ACDirector.cpp`, the `Credit` line; the launch card's "ONE PERSON AND AN AI" in `ACLaunch.cpp` to match:
      "ONE PERSON AND A ROOM FULL OF MACHINES"). No jam's name on screen.
- [x] **R2. Commit or restore the 231 house assets and seven rigs re-imported at 02:54** (uncommitted since): a
      lane that branches from the last commit does not have them.
- [x] **R3. The roof sends bullets back (30 min).** `ACPlayer.cpp:1132` still asks for the old sword
      (`bSwordOut && From && bShot`), so nothing is ever sent back in the beat named for it. A bullet cut late
      goes back down its line; three end Axon.
- [x] **R4. With 3 (26, 27) and 1 (5): the eyes are the tell.** (claude-main, evening: eyes flare to six times their
      glow and settle; the blade's light a third as strong and half the reach, it had washed her white. Framed; not played.) They flare when a blow commits, for `ac.TellLead`,
      with one rising sound; damage on the frame the knife's tip arrives.
- [x] **R5. No bar on Vee at all** (the "red line" of note 41 is hers): her state shows on her. (claude-main, evening:
      he asked for the bars on Nov 13, so they stay but show only while her guard or strength changes and 2.5 s after,
      then fade; none for Axon in the bedroom. Built, framed; not played.)
- [x] **R6. The HUD as the camera's** (claude-main, Nov 14 night: the Workprint, his yes 21:10; built and framed, not played) (note 11): five frames of film that burn, six punched holes, scene and take
      small in a corner, a prompt as a pencilled note only until he has done it once. No key-caps, no sentences.
- [x] **R7. With the exhibit lines: the exhibit's frame comes back at the same moment** (old step C4, idea 24).
- [x] **R8. Check before the package:** switching to fullscreen inside the game (it crashed on Nov 13). (claude-main,
      evening: every window change crashed the package; the cause found and fixed, see `DEVLOG.md`.)
- [x] **R10. Seen in the morning build's frames (`devlog/look/nov14_day/review3/`, `REVIEW.md` B0):** note 8 before
      any tell work (black on black: she cannot be seen behind him); in a duel the camera sits to the side she is
      not on; Axon's exhibit and "He laid them side by side" are nearly black frames; the kitchen's lines are
      spoken to a door while he climbs (the scene ends before he can leave it; what follows comes from below).
      (claude-main, evening, all re-framed: Clyde's coat reads, Axon's exhibit and the house front are lit, the
      kitchen door is shut until the scene is said.)
- [x] **R9. 19:30: merge what the lanes have, package, unattended run.** (claude-main: no lane merged, his word; packages
      at 18:20, 19:05 and 19:35 each reached the end card unattended.) A second package before he sleeps.

## Candidates and switches (changed today, his words: "How am I supposed to choose if they are ... off by default")
What you believe is better goes **on** for his next play, and the line that says so names the switch that goes back.
One version, your best: no sets of three to choose from.

## The one sentence the game has to prove
A court shows three cuts of one night and calls it murder; the player then plays the night uncut, where **a bullet
kills and he is the one man who can cut a bullet out of the air.**

## Decided by the human (still standing)
- **Fights:** every rule of `COMBAT.md` except the crowd, which does not fight (Nov 13).
- **The 114 (Nov 13 and Nov 14, 14:45):** "they had no idea he was coming ... surprised at his arrival, and we more
  or less blender through them"; "a much more freeier combat/vent session experience, with more mechanics, more
  movement, heck maybe even a whole brutal melee combat for Clyde"; "they are not innocents either, they run this
  corrupt underground mafia." So: **the vent.** After three fights in which he would not strike, he strikes. Free
  movement, his camera, no way to fail, the sword goes. The worked form: `REVIEW.md`, review three, part D.
- **The house:** door, stair, room, as one shell; stylised, keeps its shapes; the night after rain.
- **Story:** Axon is Vee's brother; Halloran and Wray; the court never sees the night; the exhibits' lines return
  in the night (Nov 14).
- **Cinema terms everywhere** (note 14): reel, slate, take.
- **Packaged runs:** unattended, his screen left alone.
- Order of work is by score: the fights and the first two minutes first.

## Not being built (do not start these)
New settings or menu work. New bodies or refits. Sets of takes to choose from. Carrying the bodies.
Cloth. A sixth set. New tools or probes. Anything in `PLAN.md`, `IDEAS.md` or the old queue that is not on this page.

## The human's own list (nobody else can do these)
- [x] The end card's line (14:45: "sure yeah why not" to the review's candidate; R0 above).
- [x] One agent on the 114 in its own checkout: yes (14:55). Everything else about lanes: no.
- [ ] When `claude-charge` says the 114 is playable (aimed at 19:30): play it from its checkout
      (`Handoff/charge/PLAY.md` there will hold the one command) and set its feel numbers.
- [ ] 20:00: play the package on the laptop. Say "enough" when it is.
- [ ] Tonight: team name, the itch.io page, the Epic account email.
- [ ] Read and correct `devlog/HOW_IT_WAS_MADE_draft.md`, `ENTRY_FORM_draft.md`, `VIDEO_SHOTLIST_draft.md`; one line
      on what went into the generator for the cast.

## Truth about the other design files
`PLAN.md` is the Nov 11 plan; its tables are history. `SCRIPT.md` draft two is the words (the court opens).
`STORYBOARD.md`'s first block overrides its table. `COMBAT.md` and `Handoff/house/HOUSE_PLAN.md` are proposals,
trimmed by the decisions above. `IDEAS.md` is a store, not a queue.
