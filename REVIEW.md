# Global review — As Charged, Nov 13, 14:10-14:45 local

By the review session (Claude, started by the human as the project's quality agent, with the brief to question
everything, his own words and the agents' instructions included). Read-only on the game: no editor use, no game
code touched. What I changed is listed at the end. What to do next, in order, is in [NOW.md](NOW.md).

Clock when written: **51 hours to the feature freeze** (Nov 15, 18:00 local), 58 to the submit target (Nov 16, 00:00
local), 61 to the hard deadline (Nov 16, 02:59 local).

## The verdict in six lines
1. The idea is strong and the theme fit is the best thing we have. The judge, his voice, the bench menu, the kitchen
   and the composed frames are at or near the bar. Nothing else is.
2. The fights, which decide Fun and Gameplay (Fun breaks ties), are where they were 20 hours ago: a proposal. They
   are slow by their own numbers, a tapped parry fails where a held one works, and the climax is one button
   pressed 37 times.
3. The cast's look, the bright rim and outline that makes the dark figures a style, **never reached the game**. It
   exists only in the test films. This is the cheapest large win in the project.
4. The words the human called awful on Nov 12 **are still the words in the game**. The rewrite is written and partly
   voiced, and nothing shows or speaks it.
5. Day 2 repeated day 1's mistake in a new shape: ten sessions each widened its own lane, nobody owned one finished
   minute, and nothing was put together into a build a person played. It also spent the account's usage for the day.
6. Two rebuilds of a day each (the fights, the house) are waiting for a yes while two days remain. Both cannot
   happen as written. My call: the fights get the day; the house gets a third of its plan.

## A. Three things that are at risk right now

**A1. Nothing since the new cast went in has been packaged or run outside the editor.** The last package is
`Packaged/AsCharged/Dev_AsCharged.zip` of Nov 13, 01:10, and it was never started; the last build that played
itself to the end card was at 01:01 (`Packaged/AsCharged/selfplay`). Since then: the new cast (01:35), 40 generated
props in four sets, new fire, sparks and blood, about 70 new sound and voice files. Day 2's own target is a
packaged Shipping build that launches on a clean run. Codex's attempt (13:20-13:48) could not
finish: its sandbox cannot write the staging marker under the engine folder, cannot reach the editor, cannot commit.
This engine is a preview, and the packaged path has already failed twice in ways the editor never showed (the movie
player crash, hit lighting at 8 frames a second).
- The cause is an over-reading of the human's words. At 01:40 he said "no more self-plays today" about a
  three-minute run that opened on his screen while he worked. Agents turned that into "no packaged launch on
  Nov 13". A cook runs in the background. A launch can be tried with `-RenderOffScreen -Unattended` (no window), or
  run when he is away from the PC.
- Do: package by the normal path (`tools/package.ps1`) from an ordinary shell now; then one self-play, unseen or
  with his yes. **Ask him once, plainly**: may the nightly package be run unseen?

**A2. 250 changed and 306 new files sit uncommitted, from at least five sessions that stopped mid-work**, and four
commits are not pushed. Codex cannot commit at all. The rule "never commit another agent's changes" plus sessions
that die at a usage limit leaves work that belongs to nobody. Rule 7(h) wants an honest, continuous history; a bad
checkout would lose hours.
- Do: every session's first act when it resumes is to commit its own files. Work whose session will not resume is
  committed by the lead, one commit per session, saying whose it was. Then push.

**A3. Usage is now the scarcest budget, above every credit.** At 13:07 the main account hit its five-hour limit with
about ten sessions open; at 14:19 a weekly limit was reported as well (its reset was shown as 05:00). Each new session spends
tens of thousands of tokens only to find out where things stand, because the status is spread over a 2,400-line
dev log, a plan from Nov 11 and three half-superseded design files.
- Do: at most three sessions at once. `NOW.md` (60 lines) replaces "read the dev log" as the way in. No fan-outs
  of sub-agents. Cheaper models for placing props and wiring cues; the strongest one for the fights.

## B. What a judge would meet today (from the game's own frames, code and logs)

**Good, keep and protect**
- The premise: the court's cut against the night uncut. It is the theme, not a coat of it.
- The judge: voice ("so good", the human), new body, gavel grip, head nods; the bench as the main menu.
- Composed frames: the kneeling fragment by the blue window, the house front alight, the roof.
- The kitchen: warm, coherent, the props sit together (`devlog/look/_frames/home.png`).
- Sound groundwork: a measured mix (speech -19 LUFS), effects on most actions now (unheard by a person so far).

**Not good**
| What | Evidence | Why it matters |
|---|---|---|
| Fights are call and answer | `ACEnemy.cpp:402-470`: an enemy waits for a turn token, plays a string, then backs away "to give room to read". DuelOne ends when her posture breaks, DuelTwo when his meter fills (`ACDirector.cpp:1712, 1752`) | "No identity", "no agency": the player fills a bar by pressing on a flash |
| He is slow and heavy by design | `ACPlayer.h:147-150`, `ACPlayer.cpp:84-88`: walk 170 cm/s, knife up 120, aiming 95, acceleration 820 ("slow to start"), turn 330 degrees a second | "Laggy controls". A step (430 cm/s for 0.4 s) is the only quick thing he owns |
| Guns tickle | `ACPlayer.h:151-152`, `ACDirector.cpp:800`: one shot every 0.55 s for 1 damage; the brother on the roof has 16 | His own question: "do we shoot the enemy? ... that's an immediate kill". In the game it is the opposite |
| The camera is far, high and off to the side | `ACPlayer.cpp:27-32`: arm 335 cm, 105 cm to the right, lens 72 degrees, in rooms 2.9 to 3.0 m high | The real cause of "the house is so cramped" and of fight frames that show floor |
| A tapped parry fails | `ACPlayer.cpp` about `:248, :952`: a released tap keeps the knife up 0.12 s and a parry needs it up at impact, so a tap 130 to 220 ms early is a hit while the same press held is a parry. The test hand's tap lasts 0.30 s (`:41`) | "Parry sucks". Every measured pass of the fights was made by a hand that cannot make this mistake |
| Clicks are dropped in silence | `ACPlayer.cpp` about `:674, :813, :822`: left mouse does nothing inside 0.55 s, with the knife up (the guard the game teaches), mid-step or staggered; only the guard press is remembered | "Laggy controls" |
| Shots miss up close by geometry | The bullet runs along the camera's line, 105 cm to the right of his body; the crosshair is a 5 px dot at 40% (`ACHUD.cpp` about `:476`) | "Hits don't land" |
| What ends a fight is hidden | DuelTwo ends only when an unlabelled 5 px meter fills, about ten parries; driving the brother off advances nothing. The first duel can be won by backing away nine times, because any miss of hers costs her posture (`ACEnemy.cpp` about `:717`). The roof needs no parry: fourteen plain shots win | "Where is the difficulty", "no identity" |
| The game says one thing and does another | The tip says "He will not fire through her"; his bullets ignore a body in the line once a string has begun (`ACEnemy.cpp` about `:634, :530`). Her knife lands from 230 cm. Slow motion slows the player too (`ACCombatSubsystem.cpp` about `:327`). The steady shot, the one link between knife and gun, is never shown | Rules a player cannot learn |
| No weight | No camera shake exists anywhere in the source; no hit-stop when his own bullet lands | Hits that do not feel like hits |
| Swords still on screen | The practice partner, a sheathed sword in his hand in the kitchen (`ACDirector.cpp:690`), the last charge | "No katanas anywhere" |
| The last charge is one button, 37 presses, with a sword | `ACDirector.cpp:1206-1263`: each press teleports him and a prop into poses and cuts; the count runs ahead of the hand by ones, threes and fives to 114. `:782` `DrawSword()` | No agency and no way to fail in the climax, against the project's own rule ("press on time is not gameplay"), holding the weapon he threw out |
| The cast has no rim, no outline | No `/Game/Look/Figure`, no overlay or material code in `ACFighter.cpp`, `install_bodies.py` sets no materials; `Handoff/anim/INSTALL_NEW_BODIES.md:32`: "The game has its own look; check them under it." Nobody did | Dark glossy figures in dark rooms: faces and limbs vanish (`devlog/look/bedroom_tripo_shots.png`, `street_tripo.png`). In `Handoff/art/figures_v3_in_action.mp4` the same bodies are striking |
| First-draft words | `ACDirector.cpp:1686, 1694` still show "That is the cut the court was shown." and "This is the night, uncut."; `:1995-2016` the old kitchen lines; speakers are "HIS WIFE", "HIS BROTHER" | The human's sharpest note on writing, 20 hours old. `SCRIPT.md` draft two answers it and is not in the game |
| The bedroom is a hall | `make_sets.py:764-765, 791-848`: 13 x 9 m under a 3 m lid, lit by four small lamps (170 to 520 cd) and a row of kickers | Enlarging the room answered "cramped" with emptiness (`devlog/look/bedroom_fix2_shots.png`) |
| One exposure for every set | `make_sets.py:1170-1171` fixed at 5.0 | The clerk's corner is black (`devlog/look/court_tripo_room.png`); fights are muddy; the rim values tuned in the probe (0.8) are invisible at this exposure |
| Mixed prop styles | chunky-brick Tripo hut beside flat painted walls and a flat disc moon (`devlog/look/roof_fix_shots.png`) | "We don't have an art style" |
| Kitchen to bedroom is "SPACE go up" | `ACDirector.cpp:2021-2026` | His note 4 (walk upstairs); a session started it, uncommitted (`Scripts/blender/make_stairs.py`) |

## C. Decisions I recommend (one worked answer each, with its cost)

### C1. The fights: take COMBAT.md's identity, build its cheap half, cut its expensive half
Keep the line: **"A bullet kills. He is the one man who can cut a bullet out of the air."** It is the human's own
favourite idea ("parrying bullets away with your knife sounds AWESOME"), it reads in one second, and "cut" is the
theme's own word.

The proposal leans on takedowns, disarms, feints and circling: all animation, our weakest craft ("extravagant melee
animations" are not within reach at quality in two days: say so and route around it). Gunmen need only an aim, a
shot and a fall, which exist. So make guns the meat and the blade the exception:

Build, in this order, each played by him before the next:
1. **Hands first, then feel (3 h).** Three faults before any tuning: a tapped right mouse parries for its whole
   window; left mouse is never silently dead (one press is remembered, and he can fire with the knife up); the
   bullet leaves the muzzle for the point the camera aims at, with a crosshair he can see. Then the numbers: in a
   fight he jogs at about 400 cm/s with acceleration near 2,400 and turns at 720 degrees a second; the slow walk
   stays for the kitchen and the street. Camera: arm about 220, 55 to the side, lens 78-80. Hit-stop, a camera
   kick and a shove on everything that lands, his own bullets included. These are starting values as console
   variables (most are `const` today): he sets them by hand in one sitting.
2. **The aim line and the cut (3 h).** A thin red line from each gunman to its target, tightening for 0.7 s, then
   the flash. The aim locks when the line appears, so walking out of it works (today only the step's 0.28 s
   avoids a bullet), and the line is checked again for every shot of a string (today a bullet passes through
   Vee). Right mouse on the flash cuts the bullet away (exists). In the last 0.15 s it goes back down its own line
   (the code for that exists, gated on the old sword). One bullet kills a faceless gunman; Axon takes three.
3. **Tells by light (1-2 h, after D1 below).** The attacker's outline flares before a blow or a shot and pulses
   while they are open. A tell that does not depend on animation quality, visible from behind his shoulder.
4. **Pressure (2 h).** Blade enemies stop backing off between strings (`RestDistance`, the retreat at
   `ACEnemy.cpp:412-415`); rests shorten. The turn token stays: it is what makes a crowd fair.
5. **Open, then shoot (1 h).** A blade knocked aside leaves the attacker open for 1.2 s (today she recovers in
   0.26 to 0.65 s and goes on); left mouse at an open enemy is a point-blank shot with the heaviest hit-stop we
   have. No takedown clips. Vee in phase one stays as she is in rules (he will not fire; three clean cuts break
   her), only faster, and backing away no longer wins it.
6. **Say what ends each fight (1 h).** Her guard breaking, his line on Axon, the count: shown, or the hidden meter
   goes. The steady shot after a cut is shown too; it is the one link between the knife and the gun.

Cut from COMBAT.md: disarms, paired takedowns, feints, circling, the slow-time chain.
Total: about a day of one session, with two sittings of the human. The fallback tag stays as it is.

### C2. The last charge: a real fight if step 2 above is good in his hands by Nov 14 midday, else the montage stays
- **If yes (6-8 h, the largest single job on the list):** the dream hall as an arena on the same rules. Three
  waves of faceless: gunmen with lines first, knife rushers if time allows. One bullet or one returned bullet
  each. The count runs with every kill and jumps on a gavel cut between waves, so 114 is reached in about 90
  seconds. Ends at the judge with the gavel, as now. What exists: the gunman's logic, the faceless body and its
  blade clips, the turn token. What does not: a faceless enemy (the crowd today are props, `AACExtra`), a spawner,
  and room for more than one attacker (the token and the player's parry both assume one).
- **If no:** the montage stays as it is in structure (37 presses, the count running ahead of the hand, about half
  a minute), with the pistol and the knife in his hands and in the poses.
Either way the sword goes.

### C3. The house: build its spine, not the house
`Handoff/house/HOUSE_PLAN.md` asks for a two-storey house of 15 x 13 m with five rooms, a roof terrace, new
architecture meshes, twelve textures, twelve more models, walking transitions and a light pass, in "about a day".
Estimates from these sessions have run two to three times over, it fights the combat work for the same hours and
the same file (`ACDirector.cpp`), and its rooms (12.4 x 9 m) repeat the mistake of the 13 x 9 bedroom.

"Cramped" is the camera first (C1 step 1 fixes most of it), ceilings second, floor area last. So:
- Kitchen, a hall with the stair, a landing and the bedroom as **one connected shell**: walk in, eat nothing, go up,
  open the door. That is his note 4 and "explorable" for every metre the story uses. The roof and the fire stay
  cuts (they are story beats).
- Ceilings 3.4 m. Bedroom back to about 10 x 7.5 m, furnished to the walls, cover where the fight wants it.
- The plan's good parts stay: surfaces from a tiling-texture generator (under $1), no programmer-drawn fabric, a
  light pass per room judged in the game's frames (lamps that glow, one real shaft through the window, warm inside
  against blue outside).
- Time-box: six hours to a slice he walks through. If the stair is not good by then, the teleport stays and only
  the camera, ceilings and light changes ship.

### C4. What gets cut or parked today
- Parked unless the Nov 14 evening build is green: **the street walk** (a new set, dusk light, nine voiced
  thoughts). It is the human's own wish and a good one; it is also the only scene whose absence breaks nothing.
- Cut: carrying the bodies (two-body animation). Kneeling stays if it is one held key on the existing pose;
  lighting the fire stays as the one press it is.
- Frozen: settings, launch, menus, the board, new tools and probes, cloth on coats, Nanite, OIT, world cache,
  more Kimodo experiments beyond a clip a fight needs.

## D. Wins that cost hours, not days

**D1. Bring the rim and the outline into the game (2 h).** Port `Handoff/art/scripts/ue_figure_materials.py` to the
game's bodies: `M_FigureRim` on every slot, `M_FigureOutline` as the mesh's overlay material, set in
`AACFighter::SetBody` at play start (never in a constructor). Brightness in the film's terms: the picture is
exposed for a mid grey of 5, so start the rim and the outline near 6-10, not 0.8 and 1.5. One colour per set (cold
white at night, warm in the kitchen, red in the dream). Check the judge's coat and the cloth pieces. This is the
art style he asked for, it is his own design, and it makes the fights readable.

**D2. Put the second draft in (2 h, source only: Codex can do it).** Replace the cards and lines in
`ACDirector.cpp` with `SCRIPT.md` draft two, speakers by name (Vee, Axon, Clyde; "THE COURT" and "THE ACCUSED" in
court), the voiced files wired (`vo_c_*`, `vo_clerk_read`, `vo_k_*`, `vo_b_*`, `vo_r_*`), each line held for its
clip's length. He reads the script by playing the first two minutes. Trim the grunts first: several hold two or
three utterances (Codex's audit).

**D3. The trigger is the theme (1 h).** In the court's fragments the one press is SPACE. Make it the trigger
(left mouse): the court's cut makes the player fire. In the night uncut the same button is refused ("He will not")
until the story turns. Same input, opposite meaning: the theme in the player's own finger.

**D4. The exhibit's timecode (1-2 h).** Each fragment carries a timecode and stops one frame before the shot, on
the gavel. When the night reaches that moment, the same frame and the same timecode come up, and this time the
numbers keep running. The moment a judge understands the game. Already in `STORYBOARD.md`; not built.

**D5. Exposure and grade per set (1 h).** One post-process volume per set instead of one for the film: the court
cold and a stop brighter in its corners, the bedroom with lifted shadows for play, the dream red. Cuts stay hard.

**D6. Weight in the court (1 h).** The player stands when told to (his first input is obeying the court), may look
round from the dock, the gallery answers (the sounds exist), the clerk speaks (the file exists).

## E. Where I disagree with the human (his words, questioned as asked)
1. **"no more self-plays today".** Right about the interruption, wrong as a ban: it cost the day's packaged build.
   Unseen runs, or runs while he is away.
2. **"it should be all explorable".** Yes for the path the story walks; not five rooms two days before the end.
3. **"work chronologically, perfect one thing at a time".** It gave the menu, the settings and the launch about
   eight hours of polish while the fights stayed broken. Order by score: the fights and the first two minutes
   first, the menu last. "One thing at a time" stays.
4. **Ten sessions at once.** It felt like speed. It produced ten lanes, no build, and an empty usage meter.
5. **Making the cast himself at night.** The cast is better for it. But his play and his yes are what every gate
   waits for: from here his hours are worth most spent playing, deciding and doing the entry's paperwork.
6. **"no expense spared in user customisation".** Six pages of settings exist. They are done. Not one more.
7. **"Can we do extravagant melee animations??"** No, not well, in the time. Guns, light and timing instead; the
   few clips we buy or generate go where every player sees them (his cut, the point-blank shot, two falls).

## F. Rules and paperwork (the guard's list)
- **The cast's look** began from a named character of a franchise ("the counterstance look"); he then narrowed it
  to "body shape, face and eyes ... none of the starry skin". Rule 8 and 15(d) forbid look-alikes. Do: one
  close-up of each face in the dev log, a check against the cautions given (no horns, no star texture, another eye
  colour), and a line saying what went into the generator (words only, or pictures, and which).
- **End card**: "Made in four days for the 2026 Epic AI MegaJam, by one person and one AI." It names a trademark on
  screen (our own reading of 15(d) says not even words) and "one AI" is no longer true. His to set.
- **Rodin pool**: winners who used Rodin share $10k, and about 400 credits expire on Nov 20. Props moved to Tripo
  and the cast to Meshy. Make sure Rodin pieces still ship (pistol, knife) and are named in Tools used.
- **Ledger**: Tripo's 800 credits (40 models) are log lines, not ledger rows; the budget lines disagree (Rodin 208,
  412, 431; Meshy 1,000, 1,100). One table of balances at the top of the ledger.
- **Sourced assets**: Meshy library clips and the engine's mannequin clips are listed; the brother's later clips
  are not. Kimodo output is generated, not sourced: say so.
- **Submission**: every box is open. Team name, the itch.io page, the Epic account email, the video plan: his, by
  the evening of Nov 14, not on the last day.
- **Glass Box**: 2,400 lines is the raw record, not a dev log a judge reads. On Nov 15: two pages and twelve
  pictures in front of it (what he did, what the agents did, what was thrown away and why), linking to the rest.

## G. What I changed (files only; no game code, no editor)
- `CLAUDE.md` rewritten: from 339 lines of mixed rules, stale status and tool notes to a short rulebook (goal, how
  we work, the STOP rules, spending, usage, coordination). Reasons are in its own text.
- `docs/FACTS.md`: every engine, tool and project fact from the old `CLAUDE.md`, word for word.
- `NOW.md`: the one page that says what is being built, by whom, in what order, what is cut, and which decisions
  wait for the human with a default if he does not answer.
- `AGENTS.md`: the same for Codex, with what its sandbox cannot do.
- `DEVLOG.md`: an entry for this review.

## H. How this review was made, and its limits
Read: `PLAN.md`, `SCRIPT.md`, `STORYBOARD.md`, `COMBAT.md`, `HOUSE_PLAN.md`, the Nov 13 dev log, a digest of Nov 12,
the board, the human's notes as the sessions recorded them, the fight, player, enemy and director code at the
lines cited, the level script's bedroom and look sections, and about twenty of the game's own frames and one film.
Not done: I did not play it or drive the editor, and I heard nothing. Four of six parallel audits (the film's
flow, animation, sets and light, menus and launch) were cut off by the usage limit and replaced by my own narrower
reading; the menus, settings and launch code are the part I looked at least.

The fight audit (every line of the player, enemy, combat and controller code, read by a sub-agent; nothing run)
finished after the first version of this file and is folded in above; its line numbers are the working tree at
14:32, while Codex was editing the same files, so they are marked "about". **A correction:** the first version said
the last charge was 114 presses. It is 37; I had read the kill count as the press count.

---

# Review two — Nov 14, 00:15-01:00 local

Asked for by the human after a long evening of work. Read: the 25 commits since review one, `NOW.md` as it stands,
his night notes (`Handoff/anim/HIS_NOTES_NOV13_NIGHT.md`), the fight-as-an-argument draft, his play rounds in the
dev log, the house in the engine (`devlog/look/house_ue/house_sheet.png`), the whole-run sheet of the 18:34
package, and the code for six things review one asked for. Not done: I did not play it, hear it or drive the
editor; the newest look (his note 19) is uncommitted work in progress and I have not seen a frame of it.

Clock: **41 hours to the freeze; 18 to gate three** (the whole film from a package, twice, Nov 14 at about 19:00).

## The verdict in five lines
1. A great deal moved, and in the right places for what a player first meets: the words and voices, the sound, the
   hands on the controls, the cast, Vee's motion, the house, the size of the build, a package every night.
2. The three things review one put at the top of the score are where they were: **the fights have no rule of their
   own** (no aim line, no bullet sent back, no opening to shoot), **the climax is still 37 presses with a sword**,
   and **nothing shows the theme in play** (the trigger, the exhibit's frozen frame, the opening picture).
3. The cause is how the work is chosen now. It follows his numbered notes from playing, so a fault he can see is
   fixed within the hour and a thing that is missing never becomes a note. Twelve of the last twenty-five commits
   are cast and animation; none is a fight rule.
4. There are about eighteen working hours of one session before gate three, and what is still wanted is about
   seventeen. So it fits only if nothing else is added and the order below is kept. Something on the list will
   fall off; the list says what must not.
5. The new road for motion (a generated video, then GEM-X) is the find of the day. Point it at the frames a judge
   stares at, not at more fight clips.

## What moved (so it is not undone)
| Area | What is true now |
|---|---|
| Words | Draft two in, every line voiced; his story calls (Axon is Vee's brother, the court never sees the night); the exhibits speak |
| Sound | Every effect had been playing at 3% (a shared id with a picture setting): found and fixed; the whole game 8 dB up; one-shots trimmed to their transient; a stone-hall tail on the court; three gavel strikes |
| Controls | A tapped parry works, clicks are remembered, the bullet leaves the muzzle for the crosshair's point, a crosshair he can see, feel numbers as switches, a death menu, ammo in figures |
| Cast | His second cast for Clyde and Axon, the judge back on his earlier body; every rig measured against its skeleton (15 to 145 degrees off) and refitted; Vee looks at her opponent |
| Motion | Ten clips for Vee from generated video through GEM-X, measured and filmed on her (not yet in the game); Kimodo takes; his Mixamo guard and stab on her own bones |
| House | Kitchen, hall, stair, landing and bedroom as one; he walks up and the door opens; no "SPACE go up" |
| Build | The zip from 884.7 MB to 613.4 MB; a package and an unattended run to the end card twice in the day; history pushed |

## What did not move
| Review one asked for | State now (checked in the code) |
|---|---|
| The aim line, the aim locked, the line re-checked per shot | Nothing: no line anywhere in the source |
| A cut bullet goes back down its line | Still gated on the old sword (`ACPlayer.cpp`, `bSwordOut && From && bShot`) |
| Open, then shoot; blades that press; what ends a fight shown | Not built (opponents now show a name and a bar, which is half of the last) |
| The last charge without the sword | `DrawSword()` and sword poses still there (`ACDirector.cpp:1058, 1582`) |
| The rim and the outline | In progress tonight as his note 19 (matte bodies, an ink outline, eyes that glow): `ACFighter.cpp` `ApplyFigureLook`, uncommitted, unseen |
| A way past a fight for a judge who cannot parry | No: a death offers this take again, the fight from its start, or the title |
| The trigger in the exhibits, the frozen frame and its time, the picture opening, the wireless | None |
| Light and exposure per set | No: the kitchen burns out and its lamp hangs at head height in the house frames |
| Ragdoll, trails, blows retimed on a curve | None |

## New findings
- **The camera in the house's narrow parts.** In the hall it sits in his hair and on the landing it looks at a wall
  (`house_sheet.png`, frames two and five). The rooms are fine; the passages are 2.6 m wide.
- **The court is one angle.** In the run sheet three frames in a row are the same medium shot of the judge. Ninety
  seconds of the first two minutes are that picture.
- **The parry's flash floods the frame** (run sheet, fourth row): a white burst over half the picture.
- **Vee has a health bar in the fight where he will not hurt her.** It says the opposite of the scene.
- **"That is the cut the court was shown."** is still a card, before his new one ("This is the night, uncut. No one
  in that court will ever see it."). His new card does the work alone; the old one is the line he called on the
  nose on Nov 12. His call.
- **Budgets:** Meshy 224 credits, at its 20% line; fal about $22; Rodin 401; Tripo 200, at its line.
- **Uncommitted:** 355 files under `Handoff/anim` (the motion work's own files) and eight source files (the driver,
  mid-work). No one's finished work is at risk; say so on the board when a session stops.

## The ship list: what the last hours are for
One session, in this order. Hours are estimates and have run long before.

**Must be in before gate three (about 9 h):**
1. Finish his note 19 and give the outline one more number, how much it glows, so it is ink in the court's light
   and a line of light in the dark, and so a tell can flare and a death can go out (1 h).
2. The aim line, the aim locked, a bullet cut in its last moment sent back with the knife, one bullet kills a
   gunman who is not Axon (3 h). This is the sentence the game is built on and it is not in the game.
3. A way past a fight after three takes (30 min).
4. The last charge without the sword, as the montage it already is: his cut, figures that stand surprised, the
   line going out on each, the count (2 h). A new way of moving through the hall does not fit the time.
5. Exposure per set, the kitchen's lamp, the hall's camera (2 h).
6. The day's package and unattended run (30 min).

**Should be in, in this order, as far as the hours go (about 8 h):**
7. The held shots he flagged (his notes 9, 10, 13, 29 to 31, 34): Clyde's aim over Vee, Axon's exhibit, the fire,
   the pose that changes on a cut. A judge looks at each for seconds (3 h).
8. The trigger in the exhibits, the frozen frame with its time and stamp, the picture opening at his card (2.5 h).
9. The fight as an argument (1.5 h, idea 55).
10. The ten Vee clips into the game behind switches (1.5 h).

**Stops now:** new bodies or refits beyond Axon's reimport and the four background figures already begun; new
clip sets for the fights; the street; anything from the ideas not named above. After gate three: fixes only.
Nov 15: the video, the page, the short dev log, the final package by 18:00.

## Where I would push back on him now
1. **The hunt for wrong wrists has a floor.** In the held shots and on the judge it matters, and those are on the
   list. In a fight seen from three metres it does not decide a score; the missing aim line does.
2. **Freeze the cast.** A second set of bodies at ten at night cost the evening in refits. No body changes again.
3. **Gate one never closed.** Playing and noting in a loop with the driver is fast and it suits him, but then no one
   says "enough". Gate three has a time. Hold it, even if the list is not finished.
4. **One card, not two,** at the Director's Cut, and no bar on Vee while he will not hurt her.
