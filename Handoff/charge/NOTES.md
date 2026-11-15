# The 114 — lane/charge notes (claude-charge)

Checkout `D:/code/UGJ-lane-114`, branch `lane/charge`, editor port 18061 (proven 14:55: answers with this
checkout's uproject). The lead folds this into `DEVLOG.md` at merge.

## 1. The fallback (Nov 14, 14:55–15:10 local) — built, self-played windowless, not played by him
Today's montage, minus what he banned or called unreadable:
- **No sword.** Beat 21 starts him with the knife and the pistol (`UseTool(Knife)`), as in every fight. The kill
  poses are his: the riposte and thrust (knife), the shot and the aim (pistol, with its sound and the light of the
  shot). The firm holds pistols and knives, never swords.
- **The four background figures** (the human's Meshy models, fitted by claude-cast) replace the red-headed
  mannequins: the crowd's `Crowd` tag now gets the same body mix as the court's gallery (`ACFighter.cpp`, one
  condition in `SetBody`).
- **The last frame reads** (his note 45): `Shot_DreamJudge` moved low behind Clyde's shoulder, looking up at the
  judge with the gavel raised; a cold key on the bench and two rims (`make_sets.py`, the hall now in its own function
  `build_dream_hall()`).
- Tested: windowless self-play from `-ACBeat=21` to the end card, no error. Frames: `devlog/look/charge/fallback_1530.jpg`.
- Files: `ACDirector.cpp` (Rampage enter + `NextKill` only), `ACFighter.cpp` (one condition), `make_sets.py`
  (`build_dream_hall`). The driver merges it and rebuilds `L_Main` with `make_sets.py`.

## 2. The vent, first playable (Nov 14, 15:10–15:40 local) — built, self-played, NOT played by him
How to play it: `Handoff/charge/PLAY.md` (one command; the keys; the `ac.Charge*` numbers).
- **Code:** `ACCharge.h/.cpp` (the scene: his verbs, the firm's minds, the hall, the overlay), `ACCrowd.h/.cpp` (a
  figure of the firm: an `ACExtra` that walks). Hooks: `ACDirector.cpp` Rampage case (opens on the hall's wide shot
  for 1.8 s, gives him the camera, ends on today's gavel cut with no press), `ACPlayerController.cpp` (left button
  and Space go to the charge while it runs), `ACHUD.cpp` (one call: lines of fire, the hit, the chain, the rounds),
  `ACFighter.h/.cpp` (`EyesLit`: the eyes go out on a kill).
- **His verbs:** the step through a figure (a kill gives the step back), the pistol far (one bullet one figure; a
  knife kill puts a round back), the long step through a rank (hold, let go), Space: a shot sent back down its
  line / a blade answered / else his sidestep. A hit: the chain and a stagger, a second of grace. No way to fail.
- **The firm:** made at the start (all 114, under the opening shot), 28 standing at once, the rest coming in out of
  the dark ahead, behind and from between the pillars. In twos and threes, talking; heads turn first; the near ones
  give ground; guns draw with a line of light (faint, then white in its last 28%); knives rush and flare before they
  strike. One to three guns aim at once as the count rises. The last figure waits at the court's doors and can only
  be reached as the 114th.
- **The hall answers:** the drum on every kill climbs with the chain, a boom every tenth; music level rides the
  chain and drops on a hit; lamps stutter and die to an ember behind him; the film's follow spot keeps him lit.
- **Measured** (windowless self-play, 1280x720, this PC with the driver's editor running): 114 in 43–44 s by the
  test hand; hall 15.5 ms mean / 21 ms worst vs the court 11.8 ms in the same run. Before the fixes it was 33 ms:
  the skinned bodies were in ray tracing (over the RT geometry budget) and bodies made mid-fight hitched 90 ms.
- **Not tested:** the long step (the test hand never holds), a human's hands, sound by ear (measured only),
  1080p, his laptop.
- Frames: `devlog/look/charge/vent_v1_sheet.jpg`, a returned shot frame by frame `vent_v1_return_sequence.jpg`.

## 3. After the first playable (15:40–16:05 local) — built, self-played, not played
- **The opening:** the firm gathers in the pools under the hall's lamps; the hall opens on their talk (`charge_firm`,
  a generated loop) and no music; the first kill cuts it to a gasp and the music.
- **The flourish** (`ac.ChargeFlourish` 15): the chain's reward; the HUD rule turns white while it is ready.
- **Physics falls:** physics assets made with the engine's PhysicsAssetToolset (`/Game/Charge/PA_Crowd*`, the meshes
  untouched). Bodies float up in some falls (not found inside the time-box): behind `ac.ChargeRagdoll 1`, off. Fall
  clips and a slide along the blow stand; no body falls to its knees (it read as pleading).
- **Frame rate:** hall lamps without shadows while the charge runs (VSM overflow warning gone), off-screen bodies do
  not animate, far ones less often. 1080p: hall 13.3 ms vs the court 11.2 in one run (before merging main).
- **Merged main into lane/charge** (16:00): one conflict (the figures' condition in `ACFighter::SetBody`, both had
  made the 114 wear his figures), resolved to cover the vent's `ACCrowd`. Main's own end of the 114 (the match cut
  onto the real gavel at the verdict's start) follows the vent's end unchanged. Self-played to the end card after it.

- **The last of them** draws when he is alone at the doors (the hall goes quiet): the end is an exchange.
- **The switch back:** `ac.ChargeVent 0` self-played to the end card on the merged head (16:05).
- **Weakest, as of 16:05 (for the next pass):** nothing has been played by a person; the step's motion is a lerp under
  a knife clip (not judged frame by frame at full size yet); physics falls off; the crowd walks silently (no feet).

## 4. The arsenal (his ask at 16:10: shotgun, katana, sword thrown through a few) — 16:10–17:10, built, self-played, not played
- **Rule note:** his Nov 12 ban ("no katanas", "the sword goes") was lifted by his own message for this scene. Clyde
  still starts with the knife and pistol; the blades and sawn-offs are the firm's, taken off the dead. `ac.ChargeArms 0`
  takes them all out.
- **Built** (`ACChargeArms.cpp`, hooks in `ACCharge.cpp`, F in `ACPlayerController::OnInteractKey`): pickups that
  glint; the sawn-off (two shells, a cone throwing up to five back, a cone of sparks, the lens punches, he is shoved
  back; empty, the gun is thrown); the katana (a longer step cleaving up to four more, its own swings and sounds);
  the throw (the katana carries everyone on its line to the first pillar, slow motion on the first, sticks, the
  carried slide down, it is a pickup again). Swordsmen (flare wide, longer reach, heavier hit) and sawn-off men (walk
  in, a fan of three lines, a sidestep lets it pass). A white stroke over each cut body (ink, no blood); the count
  flashes per kill; a many-at-once is counted beside it as a tally.
- **Made:** sawn-off and katana by Rodin (0.5 credit each, balance 400.0), fitted with `fit_held.py` into the pistol's
  and the sword's grip frames (the katana's blade narrowed in the fit: Rodin made it broad); 11 sounds (fal, $0.02).
- **Looked at frame by frame** (bursts from his camera, `-ACChargeBurst=<moments>`): the katana and sawn-off in his
  fist (close-ups from the side and behind), a skewer, a blast. Fixed on the way: bind-pose bodies (reinforcements
  that had never animated), the camera inside a body or behind a pillar (both lifted out now), the hit's red block
  (now a soft edge), the parry fan filling the lens, weapon glints spotlighting the floor.
- **Frame rate with the arsenal** (17:11, 1080p windowless, this PC shared with the driver): hall 15.7 ms mean, 33.5
  worst, one frame of 3,333 over 33 ms; the title 15.3 and the court 13.3 in the same run.
- **Not right yet:** physics falls (bodies float, off).

## 5. His first play (Nov 14, about 17:15): "that was fun, really cool ideas" — his five notes, all taken (17:20-18:20)
His words, in order: the space bigger so all 114 can be in one place; he should auto parry if he gets hit by
anything; a dash (finding the 114th across the room "wasn't great"); grunts more violent, he is beyond enraged; "slightly
improve fx work and animation work and maybe some cool lighting effects and more reactive enemy bodies and varying
effects". Then: "you fully own this task and are supposed to perfect this experience" (he checks in at random).
- **1. The hall:** 56 m by 36 m, colonnades along the walls, three rows of lamps, all 114 standing from the first
  frame (`make_sets.py`; the charge measures the width from the walls).
- **2. Auto parry:** whatever would hit him he knocks aside (guard clip, sparks, a beat), the chain kept; a Space
  timed to the white line still sends the bullet back. `ac.ChargeAutoParry`.
- **3. Dash:** a press of Shift, 6.5 m, untouchable, stops at a body; the last six come for him, edge markers.
- **4. Rage:** six snarls and roars and two long cries in his voice (ElevenLabs speech, $0.03), cut to the strongest burst.
- **5.** Physics falls on: the floating was the hit-stop's microsecond physics steps (measured: bodies thrown up to
  20 km); physics now takes no step under a millisecond while the charge runs; 113 of 113 at rest on the floor. A
  flash of warm light at each body; lamps flare on the flourish, pulse each tenth of a chain; neighbours flinch and
  are shoved; a blast lifts and staggers; the step's cut chosen by the line (thrust straight through).
- **Frame cost, profiled** (`-ACChargeProfile` starts the engine's csv profiler from the charge): game-thread bound
  (GPU 7.5 ms); the crowd's animation and feet were ~6 ms; cut by distance (far bodies 8 Hz, feet still) and by
  state (still ones never tick their feet; bodies in physics stop animating); lamps were re-sent to the renderer
  every frame (fixed). Measured on a shared PC: the numbers move run to run; not yet on a quiet machine or packaged.

## 6. Self-review rounds (18:20-18:40): what the frames showed, what changed
- The horde closing round him hid him: the camera now rides back and up in a press (eased).
- A flourish fired seven sets of sounds in one frame: cut, drum, fall spaced 50-90 ms (a roll, not a wall).
- In the wide hall the lamps "dying behind him" darkened the whole floor by the twentieth: a lamp now goes out when
  everyone in its light is dead (the hall empties into dark; the last ones stay lit).
- Blood: a brief spray on a blade's kill, as the other fights have (stains gone in 3 s); `ac.ChargeBlood 0` off. On
  the board as his to veto.
- Variation: the kill flash in the weapon's colour, strokes at their own angles, a held breath every seventh.
- **Frame cost, profiled again** (1080p, the charge's own csv capture): game thread 9.9 ms, render thread 8.1, GPU
  6.9; the 20.6 ms frame equals the title's in the same session (held by the offscreen run on a shared PC, not by
  the hall). Not measured packaged or on his laptop.
- The two new keys taught once in his first seconds ('LMB through them. SHIFT dash.'); F mid-step is kept (it was dead).
- Checked for a packaged crash by reading: assets loaded by path are all in cooked folders (/Game/Charge added to
  DirectoriesToAlwaysCook, /Game/Audio already); the physics setting is restored on EndPlay; no list is resized
  while it is walked; test switches only run on their command line. Not packaged here (the driver's job).
- Main merged in again (18:20; one conflict in `gen_voices.py`, both kept). His word on main: the lane is not merged
  tonight; the fallback (3316ae3) stands for the 19:30 package.

## 7. Round after his "keep going" (18:40-19:10)
- **Regression:** all seven switches (`StartArm 1/2`, `Ragdoll 0`, `AutoParry 0`, `Arms 0`, `Alive 28`, `Dash 0`)
  self-played to the end card, no ensure. Found: `Arms 0` still made one swordsman (fixed).
- **Frames:** the camera was left behind on a long dash or step (him a speck down the hall): it follows tightly while
  he moves fast now. The last one standing before the glowing bench reads as the brief asked.
- **The take line** as the 114th falls ("114 in 0:33. Longest run 114."); the keys on the game's own pencilled key
  line for nine seconds.
- **The heavy:** two cuts or bullets (the first a clash, the step given back), one blast/flourish/long step/throw.
- **A regression found by it:** since all 114 stand from the start, the roles chosen by kill count gave no sawn-offs
  and no heavies; now chosen by depth in the hall. A sawn-off man no longer rushes in with a thrust after firing.

## 8. His guns and hands after the merge of main (19:15-20:00)
- Main now keeps his pistol under his coat until he wants it; in the charge (which fires the gun itself) the sawn-off
  vanished from his hand and every shot left an empty hand. Two public flags on `ACPlayer` (`bGunInHand`,
  `bCarryAim`; the driver's file, told on the board) keep the gun out and show his Aim pose while he carries the
  sawn-off.
- Frame by frame on the way: `Pistol_Aim` on his body is a 9 s low ready that starts at rest; every blend in has a
  0.16 s floor. The blast snaps the arm out first (a zero blend is a cut) and fires 40 ms later from the muzzle:
  framed, the sawn-off fired from the arm, level. The firm's gunmen show their Aim pose too.
- His knife in his right hand in the hall (his cuts swing the right arm, an empty fist since the coat):
  `ac.ChargeKnifeRight`; seen at a distance only, not yet in close-up.
- The test hand gives up on a weapon it cannot reach (a run took 189 s).

## 9. Close-ups and the floating furniture (20:00-20:15)
- His knife in his right hand, now seen close (`-ACChargeClose` puts the camera beside the hand through each burst):
  the handle sits in the fist, the blade forward. The close-up test had never run: `FParse::Value` stops at a comma,
  so `-ACChargeBurst=step,close` read as `step` (and `blast,heavy` matched `last` inside `blast`). The list is now
  split into whole names.
- The dream hall's floating bed, table, door and dock hung at 3-6 m: the bed stood in his camera over the crowd and
  the dock sat in the follow spot's beam, so he went dark in some frames. Lifted to 7-8 m (still in the wide shot,
  over his lens and the spot) and they cast nothing. Framed again from the player's camera: lit through the dash.
- **Packaged Shipping (20:10):** `tools/package.ps1`, 2.5 min, 660 MB zip; run offscreen from `Packaged/AsCharged/Windows`
  with `-ACBeat=21 -ACAutoPlay -ACAutoShots -ACAutoQuit`: the 114 to the end card, no crash, bodies fall and rest by
  physics as in the editor. Beat 21 at 1080p on this PC: mean 10.8 ms (92 fps), worst 33.9 ms, 1 frame over 33 ms
  in 2,776. His RTX 4060 laptop: not measured.
- The packaged run's last frame of the 114 was black: the lamps had died with their people and the follow spot went
  out with the 114th. Now the house lights come up as the 114th falls (a set after "cut"; lamps back to full in
  0.7 s) and the spot stays on him until the cut to the judge.
- The mix, by numbers (no ears here): his rage takes measured about 3 dB under the charge music at its old top level
  (0.94). The music now climbs only to 0.74 with the chain, and the rage takes play at full volume. Not heard.
- Tried and taken out (20:20): the hall's lamps as cones straight down, for a pool of light round each group (7 m up,
  the point lamps light the ceiling about twelve times more than the floor). Framed: the red walls and ceiling went
  black and the pools were faint; the hall lost its look. Reverted in `make_sets.py`; the charge still accepts either
  kind of lamp (a point light, or a cone pointing straight down).
- Repackaged at 20:27 (`Packaged/AsCharged/Lane114_AsCharged.zip`, current code): ran to the end card again, no
  crash. Its frame times are not valid: the driver's packaged self-play ran at the same minute, and both games write
  `%LOCALAPPDATA%\AsCharged\Saved` (my files removed from it, the driver told on the board). Before a packaged run:
  check no `AsCharged*` process is running.

## 10. "Nothing to improve left?" (his challenge, 20:35-21:15)
Three things a player would feel, in order of fun bought:
- **The pass:** Shift at a line of them goes through up to four; their eyes go out as he passes, sparks at each, they
  stand held (time on them nearly stopped) and fall together 0.4 s later, his blade going home (`charge_sheath`,
  fal $0.002). A cutting dash waits 0.8 s for the next (0.35 s otherwise). The test hand dashes through now and then:
  3-5 passes a run, no error. Seen in frames: the held group and the sparks; the fall reads; the hold is short.
- **His own light** (`ac.ChargeHisLight`, 700 cd, 3 m, figures only, close on the lens side): the follow spot casts
  shadows, so in a press he stood in theirs and at the hall's dark end he was a silhouette. Tried 260 (too dim), 800
  at 4.2 m (the press round him went chalk white); 700 at 3 m, 0.9 m from him, reads in every frame checked.
- **The dead react** (`ac.ChargeNudge`): bodies on the floor are thrown aside by his dash and step and swept by a
  blast, once a moment each (stacked shoves once threw bodies across the hall). The end report now says where the
  dead lie: in four runs all settled bodies within 61 cm of the floor (34 in three of them) and none outside the hall.
- **Dying lamps** pop and rain sparks. Not caught from his camera (a lamp dies over or behind him); the pop shows as
  the floor brightening.
- Paused 20:45-21:00 at his word (he was testing): nothing of the lane ran on the PC.
- **The 114th gets a closing shot** (the scene's one cut, a major beat; `ac.ChargeEndShot`): as the last falls the
  camera drops low beside him, looking up, pushing in slowly, held until the film cuts to the judge. Five runs framed:
  his last shot, his knife, the sword across his shoulders. Fixed on the way: his camera flashed back for a frame before
  the judge's cut; his last step once carried him onto the lens (closer than a metre he is not drawn), so the shot now
  places itself again.

- **Packaged again (21:52), measured clean** (nothing else running; the driver's frame file put back after): beat 21 at
  1080p mean 12.4 ms (81 fps), worst 63 ms, 4 of 3,488 frames over 33 ms. Tonight's additions (his light, the shoves,
  the pass) cost about 1.6 ms against the 10.8 ms of the first package. His RTX 4060 laptop: not measured.
- A one-time tip at the tenth kill if the pass has not been found: "SHIFT through a line of them."

## 11. His wife's and brother's play (Nov 14 night): five notes, all taken (22:00-23:15)
They "loved the finale scene". The build they played was main at 3435ea5 (the lane merged at 20:20: no pass, no
light of his own, no closing shot). Main has since made the count 141 (`AACDirector::CountFour`, his word); merged in.
1. **The gun lines** were distracting with every shot knocked aside: off; a gun's tell is a glint at its muzzle in the
   moment before it fires (Space still sends that bullet back). `ac.ChargeTellLines 1` restores the lines.
2. **They spam-clicked and the hall went by too fast:** a kill gave the cut back at once and an early press became a
   pistol shot. Now a 0.3 s beat after each kill (`ac.ChargeKillBeat`), a press in it waits for it, and the hit-stop is
   0.11 s (was 0.085). The test hand: 141 in 40-46 s (114 in 30-35 before).
3. **Clyde's words on entering** (voiced in his voice, $0.012): "Which one of you is the handler?" over the opening
   picture, the firm goes quiet, then "You put her in my house." as he begins (from the script: the office placed Vee
   and Axon with him; "They all wore the same face").
4. **What is different here:** one sentence over the keys for nine seconds, "Nothing here can touch him. Forget the
   guard: cut, and dash through them."; the key line is LMB cut / SHIFT dash / F throw (one verb a key: the Workprint
   reads the last word as the verb).
5. **The judge's end** ("not posed correctly or angled correctly"; his "also an animation/posing issue"): from behind
   his shoulder he held both blades up, which read as giving up, and his head was out of the picture. Tried: a
   three-quarter low view (the bench stood in front of him) and his heavy clip (it begins in a crouch). Now square from
   the side: the judge over the bench on the left, Clyde under it on the right with one blade raised over his head,
   the strike pose starting 0.2 s before the gavel lands, his light on through the shot. Framed; the gavel's own swing
   is small at this size.
- **141 packaged, measured** (23:10, alone on the PC): beat 21 mean 13.7 ms at 1080p, worst 32.4 ms, none over 33 ms.
  The PC was busier than at 21:52 (beat 22 at 11.6 ms against 6.6), so 141 costs about what 114 did.
- Two lane editors were found open at once (a stop reported success and left it running); both closed, the level
  rebuilt in one. Check the count after a stop.

## 12. His play of the 141 (Nov 14, 23:20): ten notes, all taken (23:20-00:20)
- **"You put her in my house" twice:** the take itself was two takes back to back (two bursts of voice, measured).
  Now screamed once ("You put her in my house!", over the opening picture); the handler line gone ("he doesn't wanna
  know"); as he takes control the whole hall turns on him (`AACCharge::Roar`), the talk stops, the nearest shout.
- **The camera went high on every melee hit:** it rode back 170 cm and up 110 in a press; now a quarter of that
  (`ac.ChargePress` 0.25).
- **His screams in the fight:** ten lines in his voice ("I loved her!", "You animals!", "What haven't I done for you?!",
  "Why me?!", "Eleven years!", "She was my wife!", "Look at me!", "Who's next?!", "You took everything!", "He was my
  brother!"), one every 4.5 s at most, each once before any repeats. Three were trimmed by their shape (a long breath
  before one, one said twice). Not heard.
- **The sword's parries:** with the katana, what comes at him is cut aside with one fast stroke (cut or sweep in turn),
  sparks off the blade, the steel ringing; the knife keeps its deflect.
- **The firm walked without walking:** the walking clips under whatever pose each holds (a gun stays up).
- **The firm speaks:** twenty shouts in five stock voices no one else in the film has, a woman's for the women's
  bodies ("Call security!", "Who is this?!", "Not me, not me, not me!", "He's got a blade!", "Run!" ...), one each
  at most, more in the seconds after his scream. "Not me" is a plea: the brief said nobody pleads; his word now.
  One line ("Shoot him!") was refused by the voice service's content filter; "Somebody grab him!" instead.
- **"A lot more blood":** every blade kill throws two sprays (about three times the drops), shots and blasts too, red
  where white sparks were (`ac.ChargeBleed`). Still brief and nothing stays (Teen, CLAUDE.md rule 4).
- **Black and white, only the blood red:** see `make_charge_look.py`: the scene's blood in a key green, a post-process
  that turns everything grey but that green, which becomes red. The first grey was nearly black (the hall is lit in
  red); the grey now leans on each pixel's brightest channel. On through the dream judge; the court is in colour.
- **The judge standing, no background, the side view breaking the illusion:** seated (set 30 cm lower behind the
  bench, as the court's judge is), seen from low behind Clyde's left shoulder with the red wall and the bench light
  behind; Clyde's own cut paced across the shot to land a beat after the gavel. Fixed on the way: a step still
  running at the end pulled him out of the shot; his light lit the bench behind him.
- Voices: fal ElevenLabs, about $0.05 for 31 lines.

## 13. After his ten notes (00:20-01:40, Nov 15)
- **The driver's gun pass merged** (every pistol body's arm aims at Clyde by itself). Their check flagged the 141's
  gunmen 20-45 times a run. Measured from my side: gunmen edging sideways while they wait walked with the aimed pose
  above walking legs (23-30 degrees off); they now carry the gun down while they walk and raise it when they stand
  (68-88 flags a run, then 12). The 12 left are still bodies facing Clyde with nothing of the charge acting on them;
  sent to the driver with names and the command. Tried and taken out: every frame for gun-out bodies (no better).
- **Packaged Shipping** with the black and white: to the end card, no crash; the green-keyed blood and the grey both
  survive cooking; beat 21 mean 13.6 ms at 1080p (the PC busy: the other beats as slow).
- **His lines heard:** mastered 3 dB under his grunts and under the music bed; now louder, the music steps back under
  each, and one about every 4 s (was every 12). A run: 11 of his lines, 26 shouts from the firm.

- **Checked in frames (01:40-02:00):** the katana's parry (a cut through what came at him, sparks off the blade;
  the burst made a notch smaller, it hid him for a frame); the hall turning on him at his scream (within a second the
  firm comes from all sides); dead lamps keep a little more glow in black and white (the far hall went black). New: the
  last of them goes down in the scene's biggest spray under the low closing shot. Test switch -ACChargeKeepSword.

## 14. His second play of the 141 (Nov 15, 02:10): "a delight to play ... I LOVE IT!"
His notes: the dialogue a little hard to make out (and, his word, an audio balancing issue: some effects a tad loud);
death sounds; the blood to drop on the ground, stay and bleed around; Clyde laughing now and then for the madness.
- **Hearing him:** his fight lines are subtitled as he screams them (the director's Speaker/Line, cleared after);
  the per-kill drum (it was the loudest thing in the scene, 4-5 dB over the voices), the boom, the cut and the hit
  come down, and down again under each of his lines with the music; the firm's shouts up a little.
- **Death cries:** ten in the firm's five voices, cut short, one a beat in a multi-kill (one refused by the voice
  service's filter, "a gasp and a moan", rewritten).
- **Laughs:** three takes in his voice, after a run of three or more at once or after a pass falls, one a 7 s at most.
- **Blood on the floor:** drops where the spray lands, a pool spreading under each body once it lies still (over 3 to
  4.5 s, to 55-80 cm). His word was "stay": CLAUDE.md rule 4 (Teen) says blood is brief and leaves nothing behind, and
  pools under 141 bodies in a grey picture could read as more than a Teen rating's limited blood. So every stain fades
  after 10 s (`ac.ChargeStainLife`); told him plainly, his call if he wants them to stay.
- Voices: fal ElevenLabs about $0.02 (13 lines).

## 15. His third play of the 141 (Nov 15, ~01:40): F is "SICK"; seven notes
- **Stuck at 116 in an auto-parry loop** (mine): each knocked-aside shot turned him to the shooter and pushed him back,
  a move that held his next cut; late in the hall four guns kept him in it. Now an auto-parry costs nothing (no push,
  no turn), one deflect a quarter second, at most three guns at once, the katana's parry upper-body only.
- **"Crashed" after N:** not a crash. His log ends "Closing by request" (UGameEngine::HandleExitCommand), no crash
  report. Told the driver (theirs: N stops at the end card, the end returns to the title, NOW.md C0).
- **The knife in his other hand:** one thing in his hands at a time (katana or sawn-off alone; the pistol alone for a
  shot; the knife moved to his left for a knife parry, whose deflect is the left arm's).
- **The cut "a white rectangular bar":** first a crescent (then "a bunch of hills from a distance": one size, bowed
  up); now a blade's swing measured in the world at the body, diagonal high to low, a comet's shape, red inner edge.
- **The counter "visually sucks":** redrawn as one block in the HUD's own type and grease pencil (ACHUD friends the
  charge; the director's count hidden in the vent): COUNT FOUR, the number large and kicking, a ledger of tally marks
  in fives, the chain as a pencil line, what is in his hand under it.
- **The mix:** every sound the 141 plays measured (loudest 400 ms) against its volume; the frequent ones that sat 4-8
  dB over his voice brought to about -19 to -22. The game-wide balance is the driver's (NOW.md C1, a gain table).
- **The camera "doesn't feel dynamic or intelligent":** it reads the fight now: closer and lower when he chases, back
  and higher when they press round him, the frame led toward where he goes and where they stand, a 70 degree lens.

## 16. His fourth play of the 141 (Nov 15, ~02:30): "very fun ... We are making something really fun here"
His notes and what was done (commit `dead1b8c`; framed offscreen, not played):
- **The dash "is subpar"; "auto zoom straight to them regardless of distance".** SHIFT is a flash step to whoever is in
  front of him at any range. It cuts everyone on the line (up to six), with a thrust, two tracers, sparks, its own sound
  (`charge_flash`) and the lens punching in. 0.55 s between steps (`ac.ChargeFlashStep 0`: the old dash).
- **"A cool down based little super attack".** Q is his fury: up to eight of the nearest within 16 m, one step each in a
  tenth of a second, all held cut, then falling together. It darkens the picture's edges and has its own sound
  (`charge_super`). It comes back in 15 s (`ac.ChargeSuperCooldown`). The HUD shows "Q  FURY" when it is ready. The hook
  is in `ACPlayerController::OnQuitKey`, after the menu and choice checks (the driver's file).
- **"Hard to tell why I have the katana sometimes".** The HUD names what he holds and what it does ("KATANA  F throws
  it", "SAWN-OFF  2 shells", "KNIFE  PISTOL 6"), red for a moment after a pickup. Weapons on the floor within 26 m get a
  red pencil ring.
- **"I don't see any blood spilled on the floor".** Each kill leaves a splash, then a pool spreads under the body from
  0.6 s (85 to 125 cm over two seconds).
- **The throw's effects and sound.** It has its own sound on the blade (`charge_throw`) and spins on its length. It has a
  short white tail and leaves rings of torn air that widen and fade, on the world's clock, so they freeze in a hitstop. A
  first, red-edged streak nine steps long read as a laser; it is gone. A skewer bleeds and stops time for 0.05 s; hitting
  the wall gives 48 sparks and a camera kick. The rings could not be told apart in offscreen frames (0.4 s apart): his
  play judges them.
- **The dream judge "doesn't match the one in the court"; "the hammer orientation is completely wrong".** The standing
  swing clip is gone. From the last kill he presides seated, the gavel's head on a sound block (the court's mesh). The
  blow is the court's routine (`AACCharge::TickDreamGavel`, after `ACDirector::TickBench`): his arm is solved to the
  block, and the head is raised face down and brought down flat, slowed to 0.8 s. It rests on the block afterwards. The
  dead near his bench are hidden for the shot (a corpse's legs stood up over it).
- Still open: in the judge shot Clyde shows only as the top of his head under the bench (the camera is
  `Shot_DreamJudge` in `make_sets.py`). Lowering it needs a level rebuild.

## 17. His fifth play of the 141 (Nov 15, ~15:10): "Awesome work though, I am in love!"
The judge's sync and the throw were good. His notes and what was done (framed offscreen, not played):
- **Q "isn't as grand as I was hoping for, visually, SFX or animation".** The fury is a held breath now
  (`ACChargeFilm.cpp`). Time stops with a white flash, a deep hit and a high ringing tone (`charge_fury_in`), and film
  bars close in. He gathers into the heavy wind-up while up to ten of the nearest get red corner marks one by one, each with a
  rising steel tick (`charge_fury_mark`). Then he cuts through them at about 15 a second; a white brush stroke traces his way
  and each mark is struck through. He stands past the last one, back to them; his blade goes home (`charge_sheath`).
  They all fall at once (`charge_fury_fall`, a flash, every one bleeding) and the bars open. Heavies die too.
  `ac.ChargeFury 0`: the quick run; `ac.ChargeFuryCount` (10).
- **The last kill with a handgun: "Clyde's arms didn't quite look right".** The slow beat started on the shot's first
  frame and held the arm in its blend (folded, the pistol flat at his hip). A shot's slow beat now waits 0.17 s for the arm,
  and the end shot looks over his right shoulder down his arm at the one falling (the far one was not in the old side
  shot at all).
- **"Our camera work and or cut timing or edit ... isn't quite right".** The end is cut as four shots
  (`AACCharge::TickEdit`): close on him turning to the bench; the judge from where he stands, the lens rushing in as the
  gavel rises; him under the bench from behind, blade going up, the gavel held high; the gavel close, framed as the court's
  `CloseOnGavel`, so the blow cuts to the real gavel in the same frame. A sawn-off is put down at the turn (its carry put
  the barrel through his head in the close). This also answers "Clyde shows only as the top of his head" (section 16).
  `ac.ChargeEndEdit 0`: the one shot.
- **"The way we enter that scene needs to be better, you just kinda summon in".** Doors in the hall's back wall, closed,
  the firm talking; they are kicked open with a bang, white light floods in, he stands in the doorway in silhouette with
  his shadow down the floor, then walks to his mark (his own walk, about 1.5 s); then the wide shot and his line. The
  doorway stays lit behind the fight, its light fading. The count and keys are not drawn until the camera is his.
  `ac.ChargeEntrance 0`: the old opening.
- **"Spawn more people ... I just feel like the fight ends too soon."** 197 in the hall (`ac.ChargeMore` 1.4); the count
  runs to 141 over all of them and the 141st is the last body. "Longest run" is in the count's numbers.
- Tested: built, three bot runs to the end (67 to 82 s, no errors), frames of each part. Not played.

## Ledger (paid calls)
| When | Tool | What | Cost |
|---|---|---|---|
| Nov 14 15:30 | fal, ElevenLabs SFX via `gen_sounds.py` | charge_drum x3, charge_boom, charge_lamp x2, charge_return (prompts in `gen_sounds.py`) | about $0.02 |
| Nov 14 15:55 | fal, ElevenLabs SFX loop via `gen_sounds.py` | charge_firm (the firm talking, 15 s) | about $0.03 |
| Nov 14 16:25 | Rodin Gen-2.5-High via `Handoff/held/scripts/gen_held.py` | SawnOff (prompt in `Handoff/held/pieces.json`) | 0.5 credit (401.0 -> 400.5) |
| Nov 14 16:40 | fal, ElevenLabs SFX via `gen_sounds.py` | charge_sawnoff x2, takes, swings, slices, skewer, thunk, clonk | about $0.02 |
| Nov 14 17:00 | Rodin Gen-2.5-High via `gen_held.py` | Katana | 0.5 credit (400.5 -> 400.0) |
| Nov 14 17:50 | fal, ElevenLabs speech via `gen_voices.py` | gr_clyde_rage_1..6, gr_clyde_cry_1..2 (his voice) | about $0.03 |
| Nov 14 20:40 | fal, ElevenLabs SFX via `gen_sounds.py` | charge_sheath | about $0.002 |
| Nov 14 22:20 | fal, ElevenLabs speech via `gen_voices.py` | vo_hall_handler, vo_hall_house (Clyde's voice; retired 23:30) | about $0.012 |
| Nov 14 23:25 | fal, ElevenLabs speech via `gen_voices.py` | vo_hall_scream, gr_clyde_bark_1..10, gr_firm_*_1..4 (31 lines; one refused and rewritten) | about $0.05 |
| Nov 15 02:15 | fal, ElevenLabs speech via `gen_voices.py` | gr_clyde_laugh_1..3, gr_firm_*_die_1..2 (13 lines; one refused and rewritten) | about $0.02 |
| Nov 15 02:40 | fal, ElevenLabs SFX via `gen_sounds.py` | charge_flash, charge_super, charge_throw | about $0.01 |
| Nov 15 ~15:20 | fal, ElevenLabs SFX via `gen_sounds.py` | charge_fury_in, charge_fury_mark (first take silent, asked again), charge_fury_fall (first prompt refused by the checker, rewritten) | about $0.012 |

Commits: the first (3316ae3) carries the brief's "Claude Fable 5.2" co-author line; this session is Claude Opus 5.5,
and later commits say so.
