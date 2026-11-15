# Combat feel for a short third-person cinematic action game (knife duels, bullet deflection, no-fail crowd brawl)

Read this first, because it says how much of the sourcing is thin. Public frame data for the games below is mostly community-made (wikis, forum comments, datamining), not developer-published. Where a number has a URL it is what that page says. Where it has none it is marked **ESTIMATE** and is my own judgement from general knowledge of the genre. Nothing here is tied to a developer talk I could open, because the GDC Vault pages did not come back in search; what I found for Arkham, Doom Eternal and Sekiro came from secondary articles. The project's own values below were read from the source by grep and are accurate to the files read, not played.

What already exists in the code (read-only grep of `ACTuning.cpp`, `ACCharge.cpp`, `ACEnemy.cpp`, `ACPlayer.cpp`):
- Duels: `ac.ParryWindow` 0.20 s, `ac.ParryLockout` 0.28 s, `ac.LateGrace` 0.07 s, `ac.TellLead` 0.26 s, `ac.Hitstop` 0.07 s, `ac.HitstopFinal` 0.20 s, `ac.CutTail` 0.55 s, `ac.CutSlow` 0.35, `ac.FightPace` 1.3 (wind-ups and rests divided by it; wind-up floor 0.28 s, `ACEnemy.cpp:40`), `ac.PlayerPace` 1.3, `ac.ShowTiming`, `ac.AutoHuman`.
- Camera: `ac.Punch` 6 degrees, `ac.RunWiden` 4, `ac.CamAssist`, `ac.Kick`.
- Brawl (`ACCharge.cpp`): `ac.ChargeStep` 720 cm in 0.13 s, `ac.ChargeCooldown` 0.5 s after a step that killed nothing, `ac.ChargeHitstop` 0.085 s (shots 40% of it), `ac.ChargeTell` 0.8 s for a drawn gun's line of light, `ac.ChargeParry` 0.3 s, `ac.ChargeAlive` 113 (all at once), `ac.ChargeAutoParry` 1, `ac.ChargeFlourish` every 15 kills, `ac.ChargeChainWindow` 3 s.
- Not found by grep: any attack-token or slot system, any input buffer, any gap-closer rule for duel enemies, any adaptive assist after deaths.

## Pass two, read first: what the code really does (this corrects parts of the first pass)

After the first pass the coordinator asked for the roof duel's and the bedroom duel's real values. Reading `ACEnemy.cpp`, `ACPlayer.cpp`, `ACCombatSubsystem.cpp`, `ACGameMode.*` and `ACCharge.cpp` showed that several first-pass actions are already built. Where the first-pass text below says otherwise, this block wins. The first-pass text is kept unchanged so nothing is lost; the status table after the ten actions says which are built, partly built or open.

Facts read from the source (file and line are as of today):
- **One attacker at a time already exists in the duels.** `UACCombatSubsystem::RequestAttack` hands out a single `TurnHolder` (`ACCombatSubsystem.cpp:336`); in the bedroom Vee and Axon take turns, they never swing together. In the hall there are caps: `Shooters = 1 + Count/38` and `Blades = 1 + Count/50` (`ACCharge.cpp:1290-1291`), so one gun and one blade at the start, three of each by the last kills. So "an attack-token pool of 3" is built, in a form that ramps.
- **A posture economy already exists for Vee.** `MaxPosture` 9 in phase one, 0 in phase two (she cannot break), 5 in phase three; a parried blow costs 1 (heavy 2, exact +0.5), a blow stopped on her guard 0.5; at the limit she goes `Broken` for `BrokenTime` 6.0 s / 2.6 s (`ACEnemy.cpp:156,181,203`, `Spend`, `TakeBlow`). Standing ready she blocks anything, and after two blocks within 1.6 s she counters (`BeginCounter`, windup 0.46, rest 0.9).
- **The exact parry exists.** `bLastParryPerfect = Lead <= 0.075 s` (4.5 frames, `ACPlayer.cpp:1297`). It buys a lens punch, +0.5 posture damage, and for bullets a riposte. The normal parry window is `ParryWindow() + 0.02` = 0.20 + 0.02 + 0.035 per assist step + 0.035 per ease step. A blow also waits `ac.LateGrace` 0.07 s for a press that is just late. So a press is good from 0.07 s after to 0.22 s before the blow (about 17 frames in all).
- **Assist exists as a chosen setting, not as a silent rubber band (corrected in pass two, second half).** `Retake()` adds an assist step only if `ac.RetakeEase` is non-zero (`ACGameMode.cpp:287-297`); the default is 0 after the human's ruling of Nov 14 14:45 ("no silent easing"). A review had found the retake raising the assist on every retake; in this checkout that is now behind the variable and off. What is on: the settings screen sets a floor of 0, 3 or 6 steps (`ACSettings.cpp:428`, level times 3), each step +0.035 s window and +0.03 s tell lead, so a chosen level 2 gives a 0.43 s window and a tell 0.18 s earlier. The teaching blows carry `Ease` 1 to 4 steps with the same effect, independent of falls (`ACTypes.h:66-70`, `ACEnemy.cpp:396,592`, `ACPlayer.cpp:735`). After the third fall in a fight scene the player is offered a choice (`IsAwaitingChoice`, `SlateTake >= 3`): retry from the first phase, go to the title, or "print it" (skip to the scene's end). So first-pass action 8 (teaching ramp) is built; action 9 (quiet rubber band) is built but deliberately off.
- **Input buffering exists.** A parry press that is a moment early is kept `PressKept` 0.28 s; a pistol press is kept `FireKept` 0.6 s; a blow pressed ahead chains after `NextAfter` 0.14, 0.16, 0.30 s (`ACPlayer.cpp:51,407`, `ACPlayer.h:228`).
- **Hitstop is a global freeze.** `Hitstop()` sets `HitstopLeft`; `Tick` then calls `SetGlobalTimeDilation(max(Base*Effect, 0.0001))` with Effect 0 (`ACCombatSubsystem.cpp:447-487`). So every actor, the hall's 113 figures included, stops together. Values: parry 0.07 s (4 frames), last blow of an exchange 0.20 s (12), bullet parry 0.04 s (2.4), blocked 0.035 s (2), his blow landing 0.05 s (3), heavy or riposte 0.09 s (5.4), brawl kill 0.085 s (5), brawl shot 40% of that.
- **Bullets are not projectiles.** The pistol blow on the roof is a hit test at the end of the wind-up (`Strike`, `ACEnemy.cpp:713`); "the bullet is a line of light for two frames". The deflect is decided by whether `IsParryLive()` at that instant, so it is frame-rate independent (up to one tick of lateness), but there is no flight to see or to cut in the air.
- **Brawl step magnetism exists.** `FindStepTarget` scores by distance times `(1 + 1.6 * (1 - dot))` inside a cone: the short step searches `Reach` at 60 degrees half-angle (sword 70), the aimed step 35 degrees, the long step 30 degrees (`ACCharge.cpp:616-651,716,736,2057`).
- **Restart.** `CutToRetake` is 1.5 s of black but only the practice room (`Rehearsal`) retakes by itself on it (`ACGameMode.cpp:23,176`); in the fight scenes the player chooses after a fall (`ChooseAfterFall`, `ACGameMode.cpp:236`), then `Retake()` resets enemies, the player to `Checkpoint` and calls `Director->RestartBeat()` with a slate. The time from a fall to the next blow is not set by one number in the code read; measure it in play.

Measured duel timing (the numbers every recommendation below is set against). `ac.FightPace` 1.3 divides blade wind-ups (floor 0.28 s) and every rest, shots included in the rests but not in the wind-ups.

| | blow wind-up (s, after pace) | recover (s, not paced) | rest between strings (s, after pace) | tell visible before impact |
|---|---|---|---|---|
| Bedroom phase one (Vee, teaching) | 0.73, 0.69, 0.60+0.38, 0.69, 0.96, 0.57+0.35+0.48, 0.52+0.32+0.81 | 0.26 to 0.65 | 1.69 (x3), 1.23, 1.15, 1.23, 1.23 | 0.26 + 0.03 per ease step (up to 0.38) |
| Bedroom phase two | 0.54+0.38, 0.51+0.34, 0.81, 0.51+0.32+0.38 | 0.28 to 0.60 | 1.85, 2.00, 1.85, 2.00 | 0.26 |
| Bedroom phase three | 0.51+0.34, 0.48, 0.48+0.31+0.73, 0.46+0.34 | 0.26 to 0.60 | 1.38, 1.31, 1.46, 1.38 | 0.26 |
| Roof (Axon, shots, not paced) | 1.15 (eased 2), 0.95+0.60, 1.00, 0.85+0.55+0.55 | 0.36 to 0.60 | 2.00, 2.15, 1.85, 2.31 | 0.42 (0.26 plus 0.16 for a shot) |
| Hall gunman | aim 0.80 falling to 0.60 | 1.1 to 2.0, then wait 0.2 to 1.0 | n/a | the line of light, whole aim |
| Hall blade | 0.50 thrust, 0.60 sword, 0.85 heavy | 0.6 to 1.0 | n/a | blade glint, whole wind-up |

Derived: from a parried last blow to the next blow landing is about 2.1 to 3.2 s in the bedroom (recover about 0.5, rest 1.2 to 2.0, wind-up 0.5 to 0.8, plus about 0.4 s of walking back in, because in `Idle` she gives ground when within 300 cm and her engage range is 230). On the roof it is about 3.5 to 3.8 s (recover 0.6, rest 1.85 to 2.3, first wind-up 0.85 to 1.15). Inside a string the blow-to-blow gap is 0.6 to 1.15 s in the bedroom and about 1.0 s on the roof.

## Top ten actions (first pass, status checked in pass two)

Ranked by score gained per hour. Minutes are doubled already, per the project rule. Frames are at 60 fps (16.7 ms). Every number is a starting value for the human to set by console variable, not a verdict.

1. **Cap the quiet between enemy attacks (duels and roof).** Add a pressure timer: if the player has not been threatened for 1.0 s, the enemy commits its next tell now, whatever its rest says. Also cap `RestAfter` (`ACEnemy.cpp:666`) at 0.55 s after a parried blow and 0.8 s after a blow that whiffed. Expose `ac.MaxIdle` (default 1.0) and `ac.RestCap` (default 0.55). 40 min. Risk: low; it only shortens waits. Lifts Fun, Gameplay. Why: "the fight too slow" is almost always dead air between threats, not slow animation (see Q2).
2. **Add one mix-up per fight: a delayed second blow.** After a parried first blow, the enemy chains a second blow with a tell lead of 0.26 s, but holds the pose 0.12 to 0.18 s longer before the strike on the third (a "hesitation"). Never shorten a tell below 0.26 s (15 frames); only lengthen. Rhythm-breaking is the skill test; shorter tells are just unfair (Q1, Q2). 60 min. Risk: medium, the camera assist and parry window must still cover the late blow (`ac.LateGrace` 0.07 already helps). Lifts Gameplay, Fun, Ambition.
3. **Reward the parry in three tiers, and put slow-motion only on the exact one.** Measure the press against the blow: exact = press within 0.08 s (5 frames) before impact: slow-motion to 0.25 for 0.15 s, `ac.Punch` full, the attacker opened for 0.6 s (the next player blow always lands and staggers), bright ring sound. Normal (inside the 0.20 s window): 2-frame hitstop, small spark, no slow, attacker opened for 0.25 s. Mashed (inside `ParryLockout`): no reward. `ac.ShowTiming` already measures it. Console variables: `ac.ExactWindow` 0.08, `ac.OpenExact` 0.6, `ac.OpenNormal` 0.25. 60 min. Risk: low to medium. Lifts Fun, Gameplay, Audio. Why: parry games differ on whether a parry nets stagger and a counter window; the debate is real (Q3).
4. **Change hitstop from one global freeze to weight tiers, and make it local in the brawl.** Light blow 3 frames (0.05 s), normal parry 4 to 5 frames (0.07 s, already there), final blow of an exchange 12 frames (0.20 s, already there), brawl knife kill 4 frames (0.07 s) with local time dilation 0.05 on the victim and the player only (`CustomTimeDilation`), not on the 112 others. Global 0.085 s freezes on each of 113 kills reads as stutter. Keep a global freeze only on every fifth kill and the flourish. 45 min. Risk: low. Lifts Fun, Visuals. Numbers: Q1, Q8.
5. **Brawl: an attack-token pool (kung-fu circle) of 3.** Only three of the firm may be in a wind-up at once; a fourth waits. Token holders get the tell (white line or eye flare); everyone else holds a ring 350 to 600 cm out, shuffling sideways. Min 0.35 s between two token starts so tells never land in the same frame. 90 min. Risk: medium (touches 113-figure update); gate with `ac.ChargeTokens` (default 3, 0 = today's behaviour). Lifts Gameplay, Fun, Visuals (the crowd reads). Why: crowd games limit simultaneous attackers to keep it readable (Q5). The closest, unsourced detail is marked as estimate.
6. **Brawl: magnetism for the step, and shorter dead time on a miss.** Snap the step's end to the nearest figure inside a 50-degree cone around the input direction (fall back to the camera forward), within `ac.ChargeStep`; shorten `ac.ChargeCooldown` from 0.5 s to 0.25 s and keep "a kill gives the step back at once". 30 min. Risk: low. Lifts Fun, Gameplay. A no-fail fight feels earned only if he chains kills without whiffing (Q5).
7. **Bullet deflection: tell, tracer time and aim-widening.** Rising whistle starting 0.30 s before the muzzle flash, flash 3 frames before the bullet leaves, bullet flight 0.20 to 0.30 s to the player at tracer speed 40 to 55 m/s over 8 to 15 m (distance divided by speed: tune so the flight is never below 0.18 s), deflect window 0.30 s centred on arrival (the brawl's `ac.ChargeParry` 0.3 already does this), widened by 1.5x when the camera aim is within 20 degrees of the shooter. `ac.DeflectAssist` default 1. 45 min. Risk: medium (the roof's real values were not read; check them in `ACRoof*` before editing). Lifts Gameplay, Audio. Q4.
8. **Teach the parry in 20 seconds without text.** First enemy blow of the first duel: the tell lead is 0.60 s, not 0.26; time scale eases to 0.5 during the tell, the sound rises, the eyes flare; the blow is held 0.3 s short of the player if he has not pressed (no damage on the first blow of the game). Second blow 0.40 s lead, third 0.26 s. `ac.TeachRamp` 1. 45 min. Risk: low. Lifts Gameplay, Fun, Level design and progression. Q3.
9. **Quiet rubber band on death.** After each death in a fight: +0.02 s on `ParryWindow`, +0.04 s on `TellLead`, cap +0.06 and +0.12; reset when the beat is won. Restart on the exact exchange start within 1.0 s of the death with no fade longer than 0.4 s. The three-death skip already exists; this makes it rarely needed. 30 min. Risk: low. Lifts Fun, Level design. Q7.
10. **Input buffer and recovery cancel for the player.** Remember a parry or step press for the last 0.12 s (7 frames) of the previous action's recovery; allow the parry to cancel the last 0.10 s of an attack's recovery. `ac.Buffer` 0.12. 45 min. Risk: medium (can double-trigger; clear the buffer on use). Lifts Fun, Gameplay. The single cheapest "responsive" fix in the genre, ESTIMATE of size.

Order of work, by value per hour: 1, 3, 4, 6, 8, 9 first; then 2, 7, 5; 10 last. (Pass two: most of 5, 8, 9 and 10 turned out to be built; see the status table.)

### Status of the ten against the code (pass two)

| # | First-pass action | Status | What is left, with real numbers |
|---|---|---|---|
| 1 | Cap the quiet between enemy attacks | Open, and the numbers are worse than guessed | Roof 3.5 to 3.8 s between strings, bedroom phase two 2.9 to 3.2 s. Target: roof 2.2 to 2.6 s, phase two 2.2 to 2.5 s. Section "Duel timing recommendations", items D1 and D2. |
| 2 | One mix-up per fight (delayed blow) | Open | No delayed or feinted blow exists; strings are fixed in order (`bStringsInOrder`). Item D4. |
| 3 | Three-tier parry reward, slow-motion only on the exact one | Partly built | Exact is detected and gets lens punch and +0.5 posture; the normal parry on a bullet gets the same 0.5 s slow beat as an exact one, which dilutes it. Item D5. |
| 4 | Tiered hitstop, local in the brawl | Tiers built, locality open | Tiers already 0.035 to 0.20 s; freeze is global. Larger pieces, L3. |
| 5 | Brawl attack tokens | Built (ramping 1 to 3) | Only the slot ring (positions, near and far groups) is open. Larger pieces, L7. |
| 6 | Step magnetism and shorter miss cost | Magnetism built | `ChargeCooldown` 0.5 s on a miss is the only open item; item D7. |
| 7 | Bullet tell, tracer and aim widening | Tell built, flight not | Hitscan at the end of a 0.42 s tell; a visible slow bullet is a larger piece, L1. |
| 8 | First-20-seconds teaching ramp | Built | `Ease` 4 to 1 and assist steps. Only verify that the first blow's tell is at least 0.30 s; item D3. |
| 9 | Quiet rubber band on death | Built but off by ruling | `ac.RetakeEase` 0 (default). The human ruled against silent easing; the skip after three falls and the settings floor are the help. Do not switch it on without him. |
| 10 | Input buffer and cancel | Built | The guard already cancels the recovery of a landed blow (`InputSecondary`, `Mode == Attack && bMoveLanded`, `ACPlayer.cpp:877`) and a press at any other time is remembered. Open only: cancelling the wind-up before the blow lands (item D8). |

## Q1. What timing numbers do well-regarded action games use?

### Takeaway
There is no single published standard; community-measured parry windows range from 2 frames (fighting game "perfect") to about 12 frames (Sekiro's default), and hitstop typically scales from about 2 to 4 frames for light hits to 8 to 16 for heavy ones. The project's 0.20 s parry window (12 frames) is Sekiro-sized and 0.26 s tell lead (about 16 frames) sits near human reaction time.

### Cited Findings
- Sekiro's deflect: datamined estimate of about frames 1 to 12 at 60 fps (not official); one wiki says a 30-frame default that drops to 7 frames if the guard was recently released; widely repeated figure of 12 frames (0.2 s); the sources disagree on the 30 versus 12 — [Fextralife](https://sekiroshadowsdietwice.wiki.fextralife.com/Deflection), [search summary of datamining and forum posts](https://old.fbpe.org/sekiro-parry-timing-visualized.html)
- Reader comments under a design essay give: Sekiro 12 frames, DMC 6 frames, Street Fighter III Third Strike 10 frames (red parry 3), Street Fighter 6 perfect parry 2 frames, Guilty Gear slashback 2 frames. These are comments, not developer figures — [Critpoints, "Parries are the Mindkiller"](https://critpoints.net/2024/03/30/parries-are-the-mindkiller/)
- A forum claim says Clair Obscur's parry is 0.15 s (9 frames); unverified — [Steam discussion](https://steamcommunity.com/app/1903340/discussions/0/567001738550196339)
- Sekiro: spamming the guard shrinks the window (to 7 frames after recent release per the wiki), which is why mashing does not work — [Fextralife](https://sekiroshadowsdietwice.wiki.fextralife.com/Deflection)
- Hitstop bands from guides: 2 to 4 frames light, 5 to 8 medium, 8 to 12 heavy or parry; another guide 2 to 3 / 4 to 6 / 6 to 10 — [search results summary, mygamedesign](https://mygamedesign-frontend.pages.dev/how-do-you-make-melee-combat-feel-crunchy-and-satisfying), [gamejuice](https://gamejuice.pages.dev/articles/hit-stop-frame-trick)
- Street Fighter V: example of 8, 12 and 16 frames of hit/block stop for light, medium and heavy (Capcom's own column; the page returned a 503 when I tried to open it, so this is from the search snippet) — [Capcom Fighters Network](https://game.capcom.com/cfn/sfv/column/131545?lang=en)
- Time-based starting values: 0.03 s light, 0.06 s heavy, 0.1 s rare critical — [uhiyama-lab, Unity guide](https://uhiyama-lab.com/en/notes/unity/unity-game-feel-hit-feedback/)
- Unreal example: hitstop by Custom Time Dilation 0.05 on the target for 0.07 s with global dilation left at 1; camera shake 0.15 s (blend in 0.02, out 0.08) Perlin pitch amplitude 1.0 frequency 25 at scale 0.5; knockback 600 cm/s horizontal plus 150 vertical. The author says it was not verified on hardware — [uhiyama-lab, UE5](https://uhiyama-lab.com/en/notes/ue/game-feel-hit-feedback/)
- Old Street Fighter II used about 14 frames regardless of button, as a counter-example to "scale with weight" — [Ultra Combo forum](https://forums.ultra-combo.com/t/why-isnt-hitstop-duration-standardized/24838)
- Doom Eternal's team sped up telegraphs "about two times" but kept "a strong tell"; some wind-ups are barely visible; arenas were enlarged for the faster player (January 2020 interview, intentions, not final values) — [Game Developer Q&A](https://www.gamedeveloper.com/design/q-a-evolving-the-combat-design-of-id-software-s-i-doom-eternal-i-)

### Inferences
- A 12-frame window opens from the press, so with `ac.LateGrace` 0.07 s the real forgiveness is about 0.27 s, which is generous. That is good for a jam game judged by strangers; the exact tier (Action 3) is where skill and spectacle live, not a tighter normal window.
- Human visual reaction is roughly 0.20 to 0.25 s (ESTIMATE, general knowledge). A 0.26 s lead gives almost no thinking time; it works only because the lead is the flare plus the rising sound, which allow anticipation of a rhythm rather than reaction. This is why Action 8 starts the first blow at 0.60 s.
- Keep per-weight hitstop distinct; the one source that says all hits use one value (SF2) is the older and now unusual approach.

### Gaps
- No developer-published parry window for Sekiro, Dark Souls, DMC5 or Bayonetta; DMC5 and Bayonetta dodge frames not found.
- Input buffer lengths and cancel windows: nothing citable found. Common practice 4 to 8 frames is ESTIMATE.
- No figure for the maximum gap between enemy attacks before a fight reads as slow: ESTIMATE of 1.0 to 1.5 s from my own judgement.

## Q2. Why a duel feels slow, and the cheapest fixes

### Takeaway
A duel reads as slow when the player has nothing to do for more than about a second: long enemy rests, long recoveries after the parry, and one-note rhythm. Fix with an idle cap, shorter post-parry reset, strings with a broken rhythm, and a player cancel.

### Cited Findings
- Doom Eternal's team made the AI "much more responsive" and shortened wind-ups while keeping a clear tell — [Game Developer Q&A](https://www.gamedeveloper.com/design/q-a-evolving-the-combat-design-of-id-software-s-i-doom-eternal-i-)
- A critique of an Arkham-style system: attack animations "all have sort of the same framedata", so they are not distinguished, and the fight turns into keeping up button presses (the author argues no trade-off between options) — [Critpoints, "Rebuilding Bam Ham Combat"](https://critpoints.net/2017/07/21/rebuilding-bam-ham-combat/)
- Arkham City moved from Arkham Asylum's one-at-a-time thug attacks toward simultaneous assaults for pressure (secondary summary; the page was a search result, not opened) — [Game Design Skills](https://gamedesignskills.com/game-design/batman-arkham-combat/)
- Designers say a parry that beats every attack with no cost becomes dominant; each enemy should have moves that cannot be parried — [Critpoints](https://critpoints.net/2024/03/30/parries-are-the-mindkiller/)

### Inferences
- Give every enemy two blow types with visibly different tells (a fast thrust and a slow sweep; the project already has `ac.VeeThrust` and `ac.VeeSweep` clip switches). Different frame data per blow is the cheapest answer to the "same framedata" critique.
- Mix-up ideas, cheapest first: the delayed blow (Action 2); a blow that cannot be parried and must be stepped past (her sweep: use `Space`, the existing step); a gap-closer lunge when the player backs off more than 350 cm (ESTIMATE, one root-motion-free translate over 0.2 s with a 0.30 s tell).
- Tempo ramp across the three duel phases (ESTIMATE): rests 0.9 s, 0.7 s, 0.5 s; strings of one, two, three blows.
- Post-parry reset: end the player's parry recovery 0.10 s after an exact parry so the counter arrives in under half a second.

### Gaps
- No source on the exact number of seconds of dead air that readers call slow.
- No frame data for Arkham's counter window or for the enemy flash timing.

## Q3. Rewarding the parry and teaching it without text

### Takeaway
Games split on whether a parry simply nullifies damage or buys a state change (stagger, an opening, position). The healthiest design makes the exact parry more rewarding than the normal one and keeps some blows unparryable.

### Cited Findings
- Sekiro: a deflect builds posture damage, a follow-up attack stacks more; thrusts cannot be blocked but can be deflected or countered with a dedicated counter; grabs cannot be blocked or deflected — [Samurai Gamers wiki](https://samurai-gamers.com/sekiro-shadows-die-twice/posture-system/)
- Dispute about Sekiro: one commenter says a deflect staggers and maintains pressure, another that it does not change enemy timing or stagger; missed parries tighten the window — [Critpoints comments](https://critpoints.net/2024/03/30/parries-are-the-mindkiller/)
- Nioh praised for giving situational benefits from a parry (back access) rather than just damage — [Critpoints](https://critpoints.net/2024/03/30/parries-are-the-mindkiller/)
- Metal Gear Rising chose parry over dodge because the character should not move back; the parry is forward plus attack as the enemy strikes; a good one leaves the enemy open to a finisher and a perfect kill refills health and blade meter — [Siliconera interview with the studio](https://www.siliconera.com/why-metal-gear-rising-revengeance-has-parrying-and-other-questions-for-platinumgames/), [PC Gamer](https://www.pcgamer.com/great-moments-in-pc-gaming-parrying-metal-gear-ray-in-metal-gear-rising-revengeance)
- Sekiro's attack rhythm is not tutorialised and is learned by trial and error (a commenter's claim) — [Critpoints](https://critpoints.net/2024/03/30/parries-are-the-mindkiller/)

### Inferences
- Because the player in this game refuses to strike her, the reward cannot be "kill her". Reward = her stance breaks (she staggers, the knife drops a few cm, her eyes dim) and the camera and light acknowledge it. Action 3 is built around that: the opening lets him step in and disarm, not hurt.
- Teaching without text: slow the first tell, make the sound loud and rising, let the first blow not hurt, then speed it up (Action 8). A glyph is allowed only if the rules allow text on screen; the project's bar is "player knows the keys within 30 seconds", so one-time button glyph on the first tell is likely acceptable. I found no source for a measured teaching time.

### Gaps
- No primary source for "teach in 20 seconds"; this is design judgement.
- No numbers for how long an opening after a parry lasts in Sekiro-like games.

## Q4. Bullet deflection

### Takeaway
Deflection games turn the incoming shot into a parry with a long, audible, visible tell and send the bullet back, sometimes to its owner. Fairness at 60 Hz comes from lead time, not window size.

### Cited Findings
- Ghostrunner makes reflect an unlockable ability: slash at the right moment to reflect bullets back; some enemies' projectiles cannot be reflected; in Ghostrunner 2 a deflected projectile ricochets back to the enemy who fired it — [GameRevolution](https://www.gamerevolution.com/guides/663814-how-to-deflect-bullets-in-ghostrunner), [AFK Gaming](https://afkgaming.com/gaming/general/ghostrunner-2-how-to-parry-oncoming-attacks-and-projectiles)
- Metal Gear Rising's parry is timed to the enemy's strike, the same input for blows — [PC Gamer](https://www.pcgamer.com/great-moments-in-pc-gaming-parrying-metal-gear-ray-in-metal-gear-rising-revengeance)

### Inferences (ESTIMATE; no developer numbers found)
- 60 Hz budget: the shot should be resolved by its flight time, not per-frame hit tests. Compute `t_arrive = distance / speed` at fire time and check the press against `t_arrive` (like the blades do) rather than testing overlap each frame. This is fair at any frame rate, including the 11 fps editor, and removes tunnelling.
- Give each gun a tell: the existing 0.8 s line of light for the brawl is good for a power fantasy; for the roof, 0.45 to 0.6 s of line, then flash and sound at 0.26 s before arrival.
- Ricochet to the shooter (Ghostrunner 2's choice) reads better than a vague return: draw the line back to the owner, curve nothing.
- The window widens by aim, as many shooters use aim assist: 1.5x when the camera is within 20 degrees of the shooter (Action 7).
- "Three end it": make each return bullet a clear, slowed beat (0.25 time scale for 0.3 s, `ac.CutSlow` style), since there are only three.

### Gaps
- No source found for bullet speeds, tell lengths or deflect windows in any shipped game.

## Q5. Crowd brawls: tokens, magnetism, hit reactions

### Takeaway
Crowd brawls stay readable by limiting how many enemies attack at once, snapping the player's attacks to nearby targets, and giving each kill a clear reaction. A no-fail fight feels earned when the player chains, not when enemies are weak.

### Cited Findings
- In Arkham-style combat the nearest enemy goes to hit the player and cancel a ground takedown, which pushes the player to use takedowns only when nearby enemies are far or stunned — [Game Developer, Batman Arkham design analysis](https://gamedeveloper.com/design/batman-arkham-design-analysis-part-1-)
- During an instant takedown other enemies do not attack and the animation cannot be cancelled — same source
- Designers avoid more than one or two special enemy types in a single fight — same source
- Enemies set up to attack can interrupt the player's animation, so managing group access is the real challenge; levers include adjacency, line of sight, range rings and projectiles — [Critpoints, "Rebuilding Bam Ham Combat"](https://critpoints.net/2017/07/21/rebuilding-bam-ham-combat/)
- Arkham's combat automatically moves to the next target after a kill, sometimes flashing across the room, to cut dead time — [Game Design Skills](https://gamedesignskills.com/game-design/batman-arkham-combat/)
- Arkham Asylum guaranteed that the last enemy in a fight dies in one hit at a 2x combo or higher — [Game Developer](https://gamedeveloper.com/design/batman-arkham-design-analysis-part-1-)

### Inferences
- "Attack tokens" and "kung-fu circle" are standard names for limiting simultaneous attackers; I found no citable primary source (a search for an Arkham combat-designer talk returned none). Numbers (3 tokens, 350 to 600 cm ring, 0.35 s between starts) are ESTIMATE.
- With 113 enemies alive, the screen is the problem; the token pool makes the three who threaten him identifiable by the white line or flare, and the flourish at 15 kills is the payoff.
- Magnetism: Arkham-style auto-next-target is the model for the long step (`ac.ChargeRank`); extend it to the short step (Action 6).
- Use ragdoll plus a 0.15 s knockback of 600 cm/s on killed figures (from the Unreal example) so the crowd opens around him, which also gives space for the next step.

### Gaps
- No primary-source numbers for token counts or ring radii.

## Q6. Enemy readability and damage feedback

### Takeaway
Keep tells that survive speed-ups; use one cue per channel (eye flare for sight, a rising tone for sound, a weapon flash for the moment), and colour code by threat only if the world is already monochrome.

### Cited Findings
- Doom Eternal kept "a strong tell" even as wind-ups were shortened — [Game Developer Q&A](https://www.gamedeveloper.com/design/q-a-evolving-the-combat-design-of-id-software-s-i-doom-eternal-i-)
- An Arkham critique: varied animations with the same frame data are poorly distinguished — [Critpoints](https://critpoints.net/2017/07/21/rebuilding-bam-ham-combat/)
- Camera shake and knockback numbers on hit: [uhiyama-lab, UE5](https://uhiyama-lab.com/en/notes/ue/game-feel-hit-feedback/)

### Inferences
- The brawl is monochrome with red blood: red is the only hue, so reserve it. Use white for "this one will attack" (line of light), red only for his own damage and for blood.
- Silhouette: the attacker raises the weapon above the head or draws it back across the body in a pose that is distinct from idle for at least 0.15 s (ESTIMATE of the minimum readable pose).
- The project's note on `ac.TellFlare` (burnt Clyde white at arm's length, now 70 cm at 0.55) is exactly the kind of tuning to hold: a tell that blinds the player is worse than none.

### Gaps
- No source for colour coding rules or minimum readable pose length.

## Q7. Difficulty and failure so a judge reaches the end

### Takeaway
Fast restart is the strongest single anti-frustration tool; hidden assists that grow with failure keep the fight winnable without a menu.

### Cited Findings
- Hotline Miami's instant restart keeps players in flow; checkpoints are called one of the most important innovations for easing death frustration — [Game Informer](https://gameinformer.com/b/features/archive/2011/01/07/video-game-stress-relievers)
- Resident Evil 4 adjusts difficulty from performance without a setting; Left 4 Dead's director changes enemy counts; Control offers assist options for enemy damage and aim — summaries from [Game Developer and others](https://www.gamedeveloper.com/design/how-punishment-systems-hurt-gameplay) (the page was a search result, not opened)
- Opinion that sparse checkpoints suit some games and ruin others — same search summaries

### Inferences
- The project already has a retake slate and a skip after three deaths. Add: restart within 1 s on the exchange's start, and the quiet widening of window and lead (Action 9). The brawl cannot be failed (`ChargeAutoParry`), which is the right call for a judge's last scene.
- Keep the widening invisible; announcing "easy mode" costs the Fun score for the player who notices.

### Gaps
- No numbers for acceptable restart time; 1 s is ESTIMATE.

## Q8. Camera, sound and weight (the juice layer)

### Takeaway
The cheap things that raise Fun and Audio together: match hitstop to weight, put a distinct sound on each tier, shake small and brief.

### Cited Findings
- Camera shake 0.15 s with 0.02 s in and 0.08 s out, small pitch only, scale 0.5; lower to 0.25 if too strong — [uhiyama-lab, UE5](https://uhiyama-lab.com/en/notes/ue/game-feel-hit-feedback/)
- The hitstop re-entry guard (a flag that stops a second freeze from overwriting the saved dilation) prevents the stuck-slow bug — same source
- Monster Hunter Wilds' lost hitstop was a widely read complaint, which shows players notice its absence — [PC Gamer](https://www.pcgamer.com/games/rpg/capcom-if-youre-listening-monster-hunter-wilds-needs-its-hitstop-back) (headline only; the page was not opened)

### Inferences
- The project's `CVarACHitstop` is global; local dilation on involved actors is the more modern approach and avoids freezing music or other enemies. Keep the audio component's pitch unaffected.
- Three distinct parry sounds: exact (bright, high ring, short reverb tail), normal (dull clash), mashed (silence or a soft scrape). The loudness normaliser (C1) is already in, so give each tier a different spectral centre, not a different level.

### Gaps
- No primary developer source on layering sound per tier.

# Pass 2 (saved in stages)

## Duel timing recommendations (pass two: each set against the real numbers)

How to read: "now" is the value read from the source; "to" is the proposed value; the basis line says which finding supports it and which part is my own estimate. Everything is an `ac.*` console variable or a one-line change for the human to set by hand.

**D1. Roof gunman cadence (open, highest value for "the fight too slow").** Now: rest after a string 2.00, 2.15, 1.85, 2.31 s; first wind-up 1.15, 0.95, 1.00, 0.85 s; recover 0.36 to 0.60 s. From a parried last shot to the next first shot lands is about 3.5 to 3.8 s. To: keep strings one and two as they are (they are the lesson: eased tell, long rest), then string three rest 1.1 s with first wind-up 0.80 s, string four rest 0.9 s with first wind-up 0.70 s. That gives about 2.5 s and 2.2 s between strings. Variable: `ac.GunRest` (multiplier on the rests of `Shot` strings, applied in `String()` at `ACEnemy.cpp:43`; today `Rest /= Pace` also divides them). The tell stays 0.42 s, so nothing becomes harder to read. Basis: an enemy in the genre attacks "every two-to-three seconds on average" ([Vossen, Game Developer, 2015](https://gamedeveloper.com/design/enemy-design-and-enemy-ai-for-melee-combat-systems)); a lone duellist carries the whole encounter, so the low end of that range is right. The 1.1 and 0.9 s are my estimate. Check: the player's pistol, 3 hits at `FireInterval` 0.55 s, kills him in about 1.1 s if every shot lands, so a cadence of 2.2 s makes the parry route and the shooting route equal; with double-count steady shots it is shorter still. Decide on the day which one the film wants.

**D2. Bedroom phase two and three rests, and the walk-out (open).** Now: phase two rests 1.85 to 2.00 s, phase three 1.31 to 1.46 s, and in `Idle` she backs away while within `RestDistance` 300 cm (engage range 230), so each string costs about 0.4 s of walking in again. To: phase two rests 1.3 s, phase three 1.0 to 1.1 s, phase one untouched (1.15 to 1.69 s, it is the teaching). Set `RestDistance` to 240 in phases two and three. Result: parried last blow to next blow about 2.3 to 2.6 s in phase two, about 2.0 s in phase three. Basis: the same 2 to 3 s average, taken at the low end for a duellist; Vossen also notes enemies attack no more often than the player can read, and that DmC keeps a clear area around the player. The numbers are my estimate; the structure (a tempo ramp across phases) follows how the fights are already built (9, 0, 5 posture; eased blows). Variable: `ac.RestCap` (a ceiling on `RestAfter` per phase).

**D3. First blow of a string is reactable, later blows may be quicker (open, small).** Now: the glint shows `TellLead` 0.26 s (15.6 frames) before the blow for every blow, plus 0.03 s per assist or ease step (`ACEnemy.cpp:592`). A press is good if it falls from 0.22 s before to 0.07 s after the blow, so a player reacting a fixed time P after the tell appears succeeds when `0.26 - 0.22 <= P <= 0.26 + 0.07`, that is P between 0.04 and 0.33 s. A person who reacts in 0.30 s has 0.03 s of slack. To: first blow of a string 0.30 s (window for P: 0.08 to 0.37 s, slack 0.07 s), second and third blows 0.22 to 0.26 s. Variables: `ac.TellFirst` 0.30 and `ac.TellNext` 0.24. Basis: Sucker Punch's tests found that responding to a visual stimulus takes "about 0.3 seconds"; they limited enemy attacks so the first hit in a string is reactable "but later hits can be faster because players can anticipate them" ([PlayStation Blog, June 2020](https://blog.playstation.com/?p=332432)). Counter-evidence on the number: a 2020 paper gives typical reaction times of 140 to 150 ms to sound and 180 to 200 ms to light, and finds that a simultaneous sound shortens the reaction to the light ([Scientific Reports](https://link.springer.com/10.1038/s41598-020-62450-9)); the game figure of 0.3 s includes deciding and pressing, the lab figure does not. Keep the tell's sound and glint on the same frame (they already are, `ACEnemy.cpp:596`).

**D4. One feinted or delayed blow, phase three and later only (open).** With the real numbers a small delay does nothing: a blow held 0.15 s after the expected moment is still inside the 0.22 s window and merely turns an exact parry into a normal one. A delay that bites must be at least 0.25 s: the early press then expires, `ParryLockout` (0.28 s) swallows the next press, and the blow lands in the lockout. The held guard is the fair answer, because `IsGuarding() && bFront && !bShot` blocks the blow and only wears the guard. To: in phase three, string three's second blow holds its glint lit for 0.30 s extra (wind-up pose held, glint pulses, tell sound loops once), once per string and never twice in a row. Variable: `ac.Feint` (seconds, 0 off). Basis: delayed blows are one of five named "fakeout" categories (animation cancels, delayed attacks, misdirection, over-telegraphs, pattern breaks), with the rules "introduce delays gradually", "give players counterplay" and "make every telegraph readable" ([Wayline](https://www.wayline.io/blog/the-art-of-the-fakeout-combat-design), a blog with no numbers). Randomised cooldowns between an enemy's attacks give "combat texture" without being felt as numbers ([Signals and Light, April 2024](https://signalsandlight.substack.com/p/how-does-enemy-attack-timing-work)); the project's rests are fixed per string, so a 0.85 to 1.15 random factor on each rest is the cheapest version of that.

**D5. Exact parry: slow-motion only on the exact one (partly built).** Now: for a bullet, any parry in the 0.22 s window calls `SlowBeat(0.5, 0.3)` and, with the sword out or an exact press, a riposte; for blades an exact parry gets the lens punch, +0.5 posture and the heavy spark. To: bullets, a normal parry gets `SlowBeat(0.2, 0.5)` and no riposte unless the knife is up; an exact one keeps `SlowBeat(0.5, 0.3)`. Blades, an exact parry gets `SlowBeat(0.12, 0.35)` (the first 0.14 s of the 0.4 s ease-out already exists). Variables: `ac.ExactSlow` and `ac.NormalSlow`. Basis: Bayonetta's slowdown after a timed dodge is "~0.25s" and God of War slows on every parry to add weight ([de Heras thread](https://threadreaderapp.com/thread/1385104062157254660.html)); Bayonetta 3 multiplies the slowdown 4x on a perfect dodge ([Bayonetta Wiki](https://bayonetta.fandom.com/wiki/Witch_Time), community page). The scaling idea (a better timing earns a longer or deeper effect) is the sourced part; the numbers are my estimate.

**D6. The hall (no change).** Gun aim 0.80 s falling to 0.60 s, blades 0.50 to 0.85 s, auto-parry on: it cannot be failed by design. Per-gunman cycle is 2.1 to 3.8 s and with three shooters at the end the hall fires about one shot a second in total, which is inside the 2 to 3 s per enemy average. Only the global hitstop on each kill (item L3) and the 0.5 s cost of a missed step (D7) are worth touching.

**D7. Missed step in the hall.** Now: `ac.ChargeCooldown` 0.5 s after a step that killed nothing. To: 0.30 s and a kept press (the pistol's `FireKept` 0.6 s is the model). Basis: it is dead time with no information; the same logic as Celeste's buffers, which exist so that an input made a moment early is not lost ([Thorson, "Celeste & Forgiveness"](https://maddymakesgames.com/articles/celeste_and_forgiveness/), no frame counts given). The 0.30 s is my estimate.

**D8. Cancel the wind-up of his own heavy blow into the guard (open).** Now: the guard can cancel only once a blow has landed (`InputSecondary`, `bMoveLanded`); a press before that is remembered and obeyed after. A heavy takes 0.52 s from press to contact. To: allow guard to cancel a heavy until 0.15 s before contact, and a light blow until 0.10 s before; the cancelled blow costs nothing, the guard is up at once. Basis: at Sucker Punch "Jin can cancel his own slower, powerful attacks instantly" to answer an enemy's call-out ([PlayStation Blog](https://blog.playstation.com/?p=332432)). Variable: `ac.CancelWindup` (seconds before contact, 0 off).

**D9. Not recommended: speeding his own light blows.** `ToLand` 0.30 and 0.34 s are paced onto clips whose contact is at 0.52 and 0.73 s (a play rate near 1.7x and 2.1x already, `PlayBlow`). Going to 0.24 s makes the rate near 2.2x and 2.7x, which would look hurried on animation the human already rates poor. Phases one and two never let him hurt her; the blows matter in phase three only. Leave until the animations are replaced.

## Q9. Enemy AI for duels: decision loops, reading the player, feints, spacing, punish rules

### Takeaway
Duel AI in the sources is a small state machine plus a context-driven choice of the next attack with a little randomness, spacing rules that keep the enemy on screen and in range, and a handful of tells that are readable even when the attack is a lie. Reading the player is rare and is usually a few counters, not learning.

### Cited Findings
- Attack choice usually comes from a context-driven decision tree, with some randomness so strong attacks are used sparingly; counter-attacks by the enemy are rare and mostly kept for higher difficulties; enemies keep a set distance that varies by type; enemies try to stay on screen and avoid attacking from off-screen — [Vossen, Game Developer, May 2015](https://gamedeveloper.com/design/enemy-design-and-enemy-ai-for-melee-combat-systems)
- Attack variables to author per attack: damage, anticipation duration, hit frames, cooldown, effects, whether it interrupts, whether it can be blocked or interrupted; roles of enemies (emphasizer, enforcer, smasher, challenger) — same source
- A designer's five parts of attack timing: frequency, cooldown between attack options, anticipation frames, inter-hit frames, resolution frames; deterministic, reactive (proximity, health thresholds, a set number of player hits or blocks, specific player actions) and randomised timing (a min and max range tuned by intuition, playtest and data) — [Signals and Light (Cooper), April 2024](https://signalsandlight.substack.com/p/how-does-enemy-attack-timing-work)
- Enemy attack cadence has four pillars: timing, proximity, concurrency, direction — [Signals and Light, "Enemy combat fundamentals"](https://signalsandlight.substack.com/p/enemy-combat-fundamentals)
- Doom (2016): enemy decisions run on hierarchical finite state machines; 16 distinct archetypes; demon shot accuracy is a weighted distribution that drops as the player moves faster; ranged demons keep their distance, others stay placed to close in; "exposed cover" puts positions near cover with maximum visibility to the player — [Thompson, Game Developer, Aug 2018](https://www.gamedeveloper.com/design/cyber-demons-the-ai-of-doom-2016-)
- The AI should notice when the player exploits a weakness (luring agents one at a time) and change tactics, for example call reinforcements — [Game Developer, "You had me at AAAAHHH"](https://gamedeveloper.com/design/you-had-me-at-aaaahhh-on-the-importance-of-reactions-in-game-ai)
- Sekiro: "All enemy moves are telegraphed" and each has a specific counter (horizontal slashes: jump then counter; long combos: deflect as many as possible; aerial attacks: shuriken; unblockable attacks need a specific action) — [Mozel, SUPERJUMP](https://www.superjumpmagazine.com/the-art-and-science-of-sekiros-combat/)
- Sucker Punch: enemy attacks are limited so the first hit in a string is reactable; later hits may be faster; enemy attacks overlap, so two or three may be mid-attack at once; NPCs with realistic reaction times "looked totally wrong", so enemies can react instantly — [PlayStation Blog, June 2020](https://blog.playstation.com/?p=332432)
- Four-state combat FSM for a basic action game (pre-combat, combat, search, death) — [Game Developer, AI reactions](https://gamedeveloper.com/design/you-had-me-at-aaaahhh-on-the-importance-of-reactions-in-game-ai)

### Inferences
- The project's enemy already is such a machine (`Idle, Approach, Windup, Recover, Flinch, Broken, Down`), with fixed strings in a fixed order. What it lacks is the "context" in the sources' decision tree: no input from how the player has been behaving. Larger piece L2 adds it.
- Spacing and footsies in the sources reduce to: keep range (engage 230 cm here), give ground between strings (already, 300 cm), close the gap inside the blow (already, up to 600 cm/s on the first blow), and a gap closer when the player backs away (not built).
- Punish rules in the sources: a blow that is parried or whiffed gives the player an opening (already: `IsOpen`, riposte 0.70 s and `Broken`), and an enemy that is hammered answers (already: `BeginCounter` after two blocks in 1.6 s).

### Gaps
- No primary source gives numbers for footsies spacing in a third-person game; the 300 and 230 cm are the project's own.
- I could not open the "Melee AI in The Last of Us Part II" talk (Allen Chou, Naughty Dog, GDC 2021); only the abstract is public ([GDC Vault](https://gdcvault.com/play/1027115/Melee-AI-in-The-Last)), and the "Master of the Katana" talk (Chris Zimmerman, Sucker Punch, GDC 2021) likewise ([GDC Vault](https://gdcvault.com/play/1027019/Master-of-the-Katana-Melee)). The Sucker Punch blog above stands in for it.

## Q10. Group AI: tokens, slots, flanking, staggered attacks, barks

### Takeaway
Group melee is made readable by a pool of attack tokens per attack type, slots or rings at fixed distances, a near group and a far group, and random small delays so that the crowd does not act in lockstep. The project already has the token caps; slots, flanking and barks are open.

### Cited Findings
- Doom (2016): attacks are gated by a token system; each attack type (melee, ranged, charged and so on) has a limited pool of tokens; a demon requests one before attacking and returns it afterward; demons can steal tokens from one another if the one in front of the player needs one more; token counts vary by difficulty (no numbers given); glory kills block AI from starting a new attack — [Thompson, Game Developer, 2018](https://www.gamedeveloper.com/design/cyber-demons-the-ai-of-doom-2016-). (This is a write-up of the shipped AI, not the id Software GDC talk, which I could not open.)
- Most games use a slot system to control which enemy attacks and when, to avoid overwhelming the player; a near group of a few enemies forms the immediate threat and only they make melee attacks, the far group may use ranged attacks sparingly with more obvious tells; enemies switch between groups as the player moves; DmC kept an area around the player clear; enemies do not attack simultaneously or shortly after one another; one exception allows several at once but never from the same attack category — [Vossen](https://gamedeveloper.com/design/enemy-design-and-enemy-ai-for-melee-combat-systems)
- A third-party Unreal token system: default pools per target Melee 1, Ranged 2, Heavy 1; an aggression scalar multiplying pools by 0.5 to 1.5; claim a token on state entry, not mid-telegraph; release on completion, interruption, death or restart; an audit about every 2 s reclaims stale tokens; agents without a token keep pressure by strafing, advancing or taking cover; slot bands at melee about 150 to 250 cm, mid 500 to 800 cm, far 1200 to 2000 cm — [StrayStark](https://www.strayspark.studio/blog/attack-token-system-ue5-group-combat-that-feels-fair) (the studio's own blog; its attribution to id Software and Naughty Dog could not be verified from the page)
- Ticketing: attacks can cost different numbers of tickets; ranged and melee can draw from separate pools; priority can use distance, camera angle, damage exchanged and time in hit reactions; tickets are used in encounters with "six or more active enemies" — [Signals and Light, "simultaneous attacks"](https://signalsandlight.substack.com/p/how-do-simultaneous-enemy-attacks)
- Camera sensitivity of attackers: off-screen attacks forbidden (Bayonetta), made less likely by charging more tickets for off-screen attackers, or allowed; melee games use a "combat circle" of points around the player; God of War (2018) splits the area around the player into quadrants so enemies keep a region; off-screen indicators are common in frenetic third-person games — [Signals and Light, "attacks and the camera"](https://signalsandlight.substack.com/p/how-do-enemy-attacks-work-with-the)
- Group reactions need random delays so agents do not react on the same frame (humans react in about 0.2 to 0.4 s); limit how many agents can play the same reaction at once; barks need cooldowns, generic lines repeat less noticeably; use sparingly with the writers — [Game Developer, AI reactions](https://gamedeveloper.com/design/you-had-me-at-aaaahhh-on-the-importance-of-reactions-in-game-ai)
- Barks are mostly a signal to the player of what the AI is already doing; F.E.A.R. is the reference case ("if the AI didn't say it, it didn't happen"), with a figure of 300 to 400 barks — search summaries of a Game AI Pro chapter and an analysis, not opened — [Film Stories summary](https://filmstories.co.uk/features/game-ai-the-tricks-designers-use-to-make-non-player-characters-seem-real/)
- Sucker Punch: enemy attacks overlap so two or three attackers can be mid-attack at once — [PlayStation Blog](https://blog.playstation.com/?p=332432)

### Inferences
- The hall's ramp (`1 + Count/38` shooters, `1 + Count/50` blades, up to 3) is inside the two or three overlapping attackers that a shipped game used for a hard one-versus-many fight, and the tell is long (0.6 to 0.8 s for guns) because the player cannot watch all of them. Nothing to change.
- The first-pass "kung-fu circle" figures (350 to 600 cm) are replaced by the sourced bands: melee 150 to 250, mid 500 to 800, far 1200 to 2000 cm (third-party blog, so a starting point). A ring for the hall is larger piece L7.
- Staggering the starts: the project keeps one `Busy()` count per state, so two blades cannot start in the same frame only by chance. Add a 0.2 to 0.4 s random start delay between the starts of two tokens, the same range the sources give for group reactions.

### Gaps
- No primary source for token counts per difficulty or for ring radii; the id Software talk and "Authored vs. Systemic" (Naughty Dog, GDC 2017; abstract only on [Gangles' notes](https://gangles.ca/2019/04/15/combat-design-uncharted-4/)) were not readable.
- "Beyond the Kung-Fu Circle" (Game AI Pro) did not appear in search; the oldest named origin found is the "Kung-Fu Circle" algorithm of an earlier fantasy action game (via a Unity cookbook page, [Packt](https://subscription.packtpub.com/book/game-development/9781783553570/4/ch04lvl1sec56/building-a-fighting-circle)).

## Q11. Hit detection: sweeps, hurtboxes, low frame rates

### Takeaway
The accepted fix for fast weapons at low frame rates is to sweep a sphere between each socket's previous and current position (substepped if needed), keep the hit logic independent of the visual pause, and separate the thing that shakes from the thing that is hit. The project's contact is timed, not swept, which is deliberately frame-rate safe.

### Cited Findings
- Per-frame traces between two bones depend on the frame rate and miss hits; the usual fix is a swept sphere from each socket's previous position to its current one, so a low frame rate only makes the sweep longer; spheres stay accurate while the weapon rotates; very fast attacks can tunnel even at 60 fps; substepping is the alternative — Unreal forum threads, e.g. [Sphere Trace Melee on Lower FPS](https://forums.unrealengine.com/t/sphere-trace-melee-on-lower-fps/137216), [melee hit trace detection at lower fps](https://forums.unrealengine.com/t/melee-hit-trace-detection-at-lower-fps/484749) (forum posts, not engineering references)
- A shipped-plugin team's Unreal Fest 2024 talk on a "lag-redundant and highly performant melee hit-detection system": cache collision shapes and animation transforms, catch up missed sweeps after lag or hitches, minimise the number of sweeps — [forum summary](https://forums.unrealengine.com/t/talks-and-demos-melee-hit-detection-with-no-compromises-unreal-fest-gold-coast-2024/2109804)
- Changing a montage's play rate can make notify-driven hit traces skip frames and cause self-hits (one report at 1.6x); trigger detection from notifies, not timers — [Unreal forum](https://answers.unrealengine.com/questions/728708/view.html), [forum](https://forums.unrealengine.com/t/montage-play-playrate-speed-up-issue/410398/2)
- In Smash, both fighters freeze for the hitlag, and the hitboxes stay active during hitlag, so they can hit other targets; the visual vibration is kept separate from the hurtboxes so hits do not miss or behave inconsistently — [SmashWiki, Hitlag](https://ssbwiki.com/Hitlag), [Sakurai's Famitsu column](https://sourcegaming.info/2015/11/11/thoughts-on-hitstop-sakurais-famitsu-column-vol-490-1/)
- Hurtboxes slightly inset to reduce "ghost" hits where the player seems hit without contact — [a boss design blog](https://molbv.github.io/blog/2025-07-08-boss-phases.html) (secondary)

### Inferences
- In this game `Strike()` decides at a time, with a distance test (`Reach + 34` cm) and one tick of lateness at most; `LandMove()` tests a cone (cosine 0.42, about 65 degrees) and a reach at the contact moment. That is exactly why it is safe at 11 or 30 fps, and why no lag compensation is needed: single player, authored timing.
- The weakness is visual: the blade does not have to pass through the body for the hit to count. A swept sphere on the knife socket during the clip's contact frames (larger piece L10) is only needed if a blade is seen to miss and hit anyway.
- When the hitstop becomes local (larger piece L3), the contact decisions must keep running on world time; the freeze must not change them (Smash's rule).

### Gaps
- No developer-published numbers on sweep radii or substep counts.

## Q12. Input: buffers, coyote windows, cancels, priority

### Takeaway
Games forgive input timing in both directions: a press made a little early is kept and obeyed, a press made a little late still counts, and cancels let the player answer a threat from a recovery. The sourced numbers are few; the project's own are already in the range the commentary calls kind.

### Cited Findings
- Celeste forgives a jump press shortly before landing (fires on the landing frame), a jump shortly after leaving a ledge, corner pushes, a 2-pixel wall-jump window (about a quarter of a tile in a 320x180 game), a 5-pixel one for the super wall jump, and momentum kept "a few frames" after a platform stops; the author says nearly every mechanic widens a window so that the outcome tilts toward the player; no frame counts for coyote time or the buffer — [Thorson, "Celeste & Forgiveness"](https://maddymakesgames.com/articles/celeste_and_forgiveness/)
- A secondary write-up gives coyote time commonly 0.06 to 0.12 s in other games and a Celeste buffer of about 6 frames; the 6 frames could not be confirmed from the developer — [Thorson thread summary](https://blizzardwatch.com/2020/03/13/celeste-developer-game-feel/) via search; treat as unverified
- Swink's "real-time" thresholds are reported as 100 ms in one review and 240 ms in another; both are interpretations of the book — [Liz England's review](https://lizengland.com/blog/review-game-feel-by-steve-swink/) and a [book-club thread](https://redlib.hackliberty.org/r/GameDevelopment/comments/1kg51wo/better_game_design_with_a_book_club_game_feel) (the book itself was not available)
- Fighting games: a Street Fighter 6 patch changed the wake-up input buffer from 4 to 7 frames, and 4 buffer frames are common in links (SuperCombo wiki summaries, not opened) — [search summary](https://srk.shib.live/w/Street_Fighter_6/Defense)
- Parry input forms: same button as the block timed tighter (most common), a separate release timing (Smash), attack plus stick direction where a mistimed input still blocks (Metal Gear Rising); in Dead Cells and DMC5 a missed parry becomes a block if the button is held — [Game Sense, "Defensive mechanics"](https://gamesense15.substack.com/p/defensive-mechanics)
- Sekiro: spamming the guard shrinks the window (to 7 frames after a recent release, per one wiki) — [Fextralife](https://sekiroshadowsdietwice.wiki.fextralife.com/Deflection)

### Inferences
- Project values: parry press kept 0.28 s, pistol press kept 0.6 s, chain `NextAfter` 0.14 to 0.30 s, late grace 0.07 s, guard minimum up-time 0.12 s, step again after 0.62 s, mercy after a hit 0.80 s, `ParryLockout` 0.28 s. These are generous by the Celeste standard; the only forgiving edge missing is the cancel of a heavy's wind-up (D8).
- Priority: when two presses compete the code lets the newer parry press replace the older (ParryPressStamp), and a held guard wins over nothing. A clean priority order for the player is: step (Space) over guard over blow over pistol; verify `InputDodge` accepts from `Guard` and `Deflect` (it does: `bCan` includes both).
- `ac.LateGrace` is a coyote window in effect; a longer one (0.10 s) is worth it only if the human feels deaths "that I pressed".

### Gaps
- No primary frame count for any buffer or coyote window; the frame figures in the first pass (4 to 8 frames) remain estimates.

## Q13. Lock-on and soft targeting

### Takeaway
The sources split lock-on into hard lock (turns character and camera to a target), soft lock (turns the attack toward the nearest enemy, movement stays free) and camera lock. Soft lock fits a game where the camera belongs to the player, with a visible cue so he knows what he will hit.

### Cited Findings
- Definitions and trade-offs: hard lock gives strafing, a visible indicator and target-relative directions but reduces combat to distance, so games add friction (limited aim rotation, slower turning); soft lock leaves movement free but gives no indicator and makes every direction "forward"; too perfect a lock-on makes animations matter only for range and startup; in crowds, locking onto one among many "can be fatal"; the author prefers optional lock-on and proposes an automatic camera with a priority ranking (player, direction ahead, enemies by proximity and harm, designer elements) — [Critpoints, "Lock-On Styles in Action Games"](https://critpoints.net/2015/05/24/what-is-your-ideal-form-of-lock-on-in-action-games/)
- Elden Ring's lock-on is described as three parts: a targeting sphere, a frontal cone matching the model's view, and a snapping area where the lock may move to a new target — [UX Collective](https://uxdesign.cc/improving-elden-rings-lock-on-experience-3207035bea28) (search summary)
- A melee soft lock in one online game turned the attack to the nearest person and was removed because it could pick allies — [Funcom forum](https://forums.funcom.com/t/enable-auto-facing-on-attack/4023) (anecdote)
- A pistol aim-assist built as "stickiness" (controller only) and "bullet magnetism" (both devices) with circles attached to the gun, not the enemy; curved bullets and enlarged hitboxes were rejected — [Witchfire developer post](https://www.theastronauts.com/2019/02/witchfire-aim-assist), no numbers

### Inferences
- The project is already soft lock: `FindTarget(430 cm, 75 degrees)` for his blows, the camera assist (45 degrees a second, never inside 1.5 m, stops 20 off centre) and the hall's scored target search. A hard lock is an option for the bedroom's duels only (larger piece L5).
- A visible cue helps soft lock: Vee's eye flare is already the cue on the enemy; one small mark at the target (a faint ring on the floor, only in fights) answers the author's complaint that soft lock has no indicator.

### Gaps
- No source gives a default cone angle for melee magnetism; 60 to 70 degrees half-angle is what the hall uses.

## Q14. Player defensive options and posture or stagger economies

### Takeaway
A defence set works when each option has a different price: block is safe and costs resource, parry is the high-reward timed block, dodge gives safety through invulnerability with a recovery, counter turns defence into offence. A stagger economy gives the parry something to buy.

### Cited Findings
- Table of trade-offs: parry has high reward and simple input but is passive and discourages movement; block is safe and always available with little reward; an invincible dodge enables aggression but has vulnerable recovery and can be too safe; a backdash without invulnerability rewards spacing; counters cost a resource and commit; parry whiff behaviour differs (some leave you open, some have no penalty). Windows named: Dead Cells up to about 0.5 s, DMC5 Royal Guard about 0.1 s, Street Fighter 6 Drive Parry 2 frames; the author argues parries are over-used — [Game Sense, "Defensive mechanics"](https://gamesense15.substack.com/p/defensive-mechanics)
- I-frames have two functions (pass through attacks, or move out of their path early); direction matters because attacks are active over more than one frame and cover an area; Nioh's dodges are fast with few i-frames; a dodge that only moves you is a design fault; i-frames add leniency and prevent forced damage — [Critpoints, "How iFrames Augment Dodge Rolls"](https://critpoints.net/2017/07/25/how-iframes-augment-dodge-rolls/)
- If a parry beats every attack it becomes dominant; rewards should be situational, not automatic; "every enemy should have moves that cannot be parried"; Nioh gives back access rather than big damage; Sekiro's missed parries tighten the window (disputed) — [Critpoints, "Parries are the Mindkiller"](https://critpoints.net/2024/03/30/parries-are-the-mindkiller/)
- Sekiro: deflecting builds posture damage, a follow-up stacks more; thrust attacks cannot be guarded but can be deflected or answered with a counter; grabs can be neither guarded nor deflected — [Samurai Gamers wiki](https://samurai-gamers.com/sekiro-shadows-die-twice/posture-system/)
- Sekiro: bosses regain posture quickly, so you cannot hit and back off to wait — [bit-tech review](https://bit-tech.net/reviews/sekiro-shadows-die-twice-review/1/) via search summary
- Ghost of Tsushima: a basic parry spins the attacker past and leaves him open and gives Resolve; a perfect parry (an upgrade) stuns and opens him to a devastating counter and gives a big dose of Resolve — [PlayStation Blog](https://blog.playstation.com/?p=332432)
- Metal Gear Rising: a perfect kill refills health and blade meter; the studio chose parry over dodge because the character should not move back — [PC Gamer](https://www.pcgamer.com/great-moments-in-pc-gaming-parrying-metal-gear-ray-in-metal-gear-rising-revengeance), [Siliconera](https://www.siliconera.com/why-metal-gear-rising-revengeance-has-parrying-and-other-questions-for-platinumgames/)
- Parry windows (community figures, conflicting): Sekiro 12 frames (some sources) versus a wiki's 30 frames; DMC 6, Third Strike 10, Street Fighter 6 perfect 2 — [Critpoints comments](https://critpoints.net/2024/03/30/parries-are-the-mindkiller/), [Fextralife](https://sekiroshadowsdietwice.wiki.fextralife.com/Deflection)

### Inferences
- The project has all four tools: block (held guard, wears at 0.26 per blow, 0.50 for heavy, breaks at 1.0, mends 0.40 per second down and 0.10 held), parry (0.22 s, exact 0.075 s), dodge (the "slip", 0.28 s safe of 0.40 s, again at 0.62 s, steady shot after) and counter (riposte inside 0.70 s, ToLand 0.24, double). That is a fuller set than most games in the sources.
- What is missing is the cost side the critics ask for: every blow can be parried, so parry dominates. A blow that must be stepped or blocked (larger piece L4) restores the choice, and the dodge's reward (a steady shot, a slow beat) already exists.
- Posture: Vee has a bar (9, 0, 5) but the player cannot see it; her eyes and breath could carry it (larger piece L6).

### Gaps
- No developer-published posture numbers for any game; Miyazaki's own words on posture were not found (the Famitsu interview was not retrievable).

## Q15. Deflecting projectiles in existing games, in detail

### Takeaway
The games found treat a deflect as a timed parry whose reward is that the projectile returns, usually to its shooter, with the timing set on the arrival of a visible bullet. The project's bullet is a hit test, not a bullet, so the closest comparison (a visible slow projectile) is not yet built.

### Cited Findings
- Ghostrunner: reflect is an unlockable ability, slash at the right moment to reflect bullets; some enemies' projectiles cannot be reflected; in Ghostrunner 2 a deflected projectile ricochets back to the enemy who fired it, and an upgrade makes parry and deflect easier — [GameRevolution](https://www.gamerevolution.com/guides/663814-how-to-deflect-bullets-in-ghostrunner), [AFK Gaming](https://afkgaming.com/gaming/general/ghostrunner-2-how-to-parry-oncoming-attacks-and-projectiles)
- Ghostrunner: bullets "cruise by you at a slow pace, giving you more time to react", and the time-slow ability lets you dodge bullets — [PCInvasion preview](https://www.pcinvasion.com/?p=210583), [Shacknews preview](https://shacknews.com/article/118607/ghostrunner-hands-on-preview-neuromancer-meets-hotline-miami) (search summaries)
- Ghostrunner's studio says the game must be fair, which is why checkpoints and level design matter, and that level designers watch playtesters — [Inverse interview](https://www.inverse.com/gaming/ghostrunner-interview-cyberpunk-hotline-miami) (search summary)
- Jedi Fallen Order: active parrying also applies to blaster fire, which can be deflected back at the shooter; the combat designers cited Dark Souls — [Game Informer via search summary](https://www.gameinformer.com/index.php/exclusive/2019/06/19/sitting-in-on-a-design-meeting-for-star-wars-jedi-fallen-order)
- Metal Gear Rising: the same input parries blows; timing is the strike moment — [PC Gamer](https://www.pcgamer.com/great-moments-in-pc-gaming-parrying-metal-gear-ray-in-metal-gear-rising-revengeance)
- Telegraph of projectile attacks: animation, sound, voice, VFX, sometimes force feedback; example of a charge-up with a reversed-vacuum-style sound followed by a bright flash before the shot; for realistic games a sound, a gun-cocking animation and a voice line as a minimum — [Stout, Game Developer, Sept 2015](https://gamedeveloper.com/design/enemy-attacks-and-telegraphing)
- Witchfire's developers rejected curved bullets because travel time would let players kill enemies behind cover — [The Astronauts](https://www.theastronauts.com/2019/02/witchfire-aim-assist)
- Doom: demons' shot accuracy falls as the player moves faster — [Thompson](https://www.gamedeveloper.com/design/cyber-demons-the-ai-of-doom-2016-)
- Bayonetta: slowdown ~0.25 s after a timed dodge — [de Heras](https://threadreaderapp.com/thread/1385104062157254660.html)
- Sekiro's Mikiri and thrust rules (above) are an example of a projectile-like fast attack that needs a different answer — [Samurai Gamers](https://samurai-gamers.com/sekiro-shadows-die-twice/posture-system/)

### Inferences
- Fairness on a 60 Hz budget comes from deciding by time of arrival, not by overlap per frame. The project does this (decision at `Windup`), so the editor's 11 fps and a 30 fps laptop give the same answer up to one tick; keep that rule if a visible bullet is added (compute the arrival time at fire time, check the press at that time, move the sprite along).
- Because the player's knife meets the bullet at his body, and the arrival is decided at one instant, the only real signal is the tell; so the tell must carry audio. Today it is the aim line and a "tell" sound at 0.42 s; a rising sound that starts with the glint is the project's own and matches Stout's example.
- A visible bullet slowed to a cruising pace for the 0.2 to 0.3 s before arrival would add the thing the game's central image needs and that no search result showed any game doing in a third-person duel: a bullet cut in the air. That is larger piece L1.

### Gaps
- No developer-published bullet speeds, tell lengths or deflect windows were found for any shipped game.
- The Game Informer design-meeting page and several Ghostrunner interviews were seen only as search summaries.

## Q16. Weapon feel for guns: recoil, spread, time to kill, aim assist

### Takeaway
Gun feel is a chain (input, flash and sound, recoil, hit, hit feedback, recovery) where any late link weakens it; aim assist works by slowing the reticle near a target and bending the shot toward it, with the shapes attached to the gun, not the enemy.

### Cited Findings
- Recoil kicks the camera up because of realism and because repositioning the crosshair is an element of skill; horizontal recoil resets faster than vertical; muzzle flash briefly disorients and smoke lingers less than in life; impact smoke lingers longer than muzzle smoke so the two are told apart — [The Astronauts, "Making a gun come to life"](https://www.theastronauts.com/2019/03/making-gun-come-to-life/) (no numbers)
- A gun should look powerful (bright flash, daunting recoil), sound punchy including pistols, and feel through how enemies react to hits; recoil and stopping power should work together — [Sabbagh, Game Developer, Sept 2015](https://gamedeveloper.com/design/tools-of-destruction-creating-the-perfect-shooter-firearm) (no numbers)
- Screen shake opposite the shot; a 33% chance that enemies explode harmlessly on death — [Game Developer on Vlambeer's talk](https://gamedeveloper.com/design/vlambeer-co-founder-shares-advice-on-building-better-action-games); the talk shows 30 tweaks; another summary says the camera is kicked back 6 pixels and 4 added to the shake, decaying fast (search snippet only)
- Aim assist as "stickiness" (controller, slows the crosshair on contact with an outer circle, full slowdown at the inner circle) and "bullet magnetism" (outer circle shifts the impact point toward its edge, inner circle registers a hit if any part of the enemy is inside, a smallest circle pushes toward the head); circles belong to the gun, change with distance, are strongest up to the weapon's effective range, then fall away quickly; stickiness is controller-only because mouse users rely on muscle memory; magnetism also applies to mouse because fast animated enemies are hard to hit and pixel-thin misses feel like bugs — [The Astronauts, Witchfire](https://www.theastronauts.com/2019/02/witchfire-aim-assist), no numbers
- Friction slows turning near a target; bullet magnetism bends a shot toward a nearby target within a set range and strength; radius varies by weapon — [Halopedia, Aim assist](https://www.halopedia.org/Aim_assist) and [Magnetism](https://halopedia.org/Magnetism) (fan wiki)
- Hit markers kept brief (about 50 to 100 ms) and kills with their own cue — [Bugnet guide](https://bugnet.io/blog/how-to-design-a-shooters-gunplay) (secondary, search summary)

### Inferences
- Project values: `FireInterval` 0.55 s, 6 rounds, reload 0.9 s (clip hands back at 2.55 s paced to it), steady shot after a parry (counts double, 0.50 s after a bullet, 0.75 s after a blade), kick 2.4 pitch degrees (0.8 steady), muzzle light 7000. A time to kill of about 1.1 s for Axon (3 hits) is fast relative to his cadence (D1).
- The weakest link in the chain is on the receiving end: a hit on Axon flinches him 0.45 s (`Flinch`) and he keeps fighting; a larger body reaction (a step back, a drop of the weapon arm) is the "stopping power" the gun article asks for.
- Aim assist is relevant only for a pad; the camera assist already exists. A 3 to 5 degree sticky circle on the pistol is the small version (larger piece L11).

### Gaps
- No time-to-kill or spread numbers from any developer; the design is the project's own.
- The "30 tricks" list from the screenshake talk was not retrievable; the live talk is on video only.

## Q17. Boss phase design

### Takeaway
Good phase design changes the pattern, not the health bar: the old moves stay, new ones arrive, the transition happens inside the fight, and the last phase tests everything. Sekiro-style bosses double as tutorials.

### Cited Findings
- Sekiro: bosses and set enemies are skill tests and tutorials gating later areas; bosses are combinations of earlier enemy types or lessons for later; a living training dummy allows practice against specific patterns; most mini-bosses kill in about two hits — [Mozel, SUPERJUMP](https://www.superjumpmagazine.com/the-art-and-science-of-sekiros-combat/)
- Tier structure: fodder, mid-rank, elite, boss; higher tiers less frequent; enforcers must show clearly when something will not work; boss AI is designed for one arena and spawn position — [Vossen](https://gamedeveloper.com/design/enemy-design-and-enemy-ai-for-melee-combat-systems)
- Reactive timing includes boss phase changes by health thresholds — [Signals and Light](https://signalsandlight.substack.com/p/how-does-enemy-attack-timing-work)
- Secondary advice: two phases with distinct behaviour is the minimum; introduce attacks in phase one, add new ones later while keeping the old, close with a test; transitions as a mini-cutscene in the gameplay space with no camera change; trigger points like 75% and 50% — [Wayline](https://www.wayline.io/blog/crafting-legendary-boss-battles) (not opened; search summary) and [molbv](https://molbv.github.io/blog/2025-07-08-boss-phases.html) (qualitative only)
- "Introduce delays gradually" and over-telegraph some attacks for false security — [Wayline fakeout article](https://www.wayline.io/blog/the-art-of-the-fakeout-combat-design)

### Inferences
- Vee's three phases already follow this pattern (taught blows, pairs and a gun at the door, then the drawn knife with a bar that breaks). Axon's roof has one phase of four strings. Splitting it by health (5, then 3, then 2 hits left) with new behaviour (moves to cover, fires in pairs, rushes) is larger piece L6.
- The project's rule that the camera is not taken away fits the "transition inside the fight" advice.

### Gaps
- No primary source on the number or length of phases; all quantitative guidance found was secondary.

## Q18. Difficulty tuning and assist options

### Takeaway
The best-documented assists are gradual and optional: a small fixed help from the start, growth with each failure, and a setting that is not announced as "easy". The project's falls-based assist matches this pattern.

### Cited Findings
- Hades God Mode: 20% damage resistance from the start, +2% per death, capped at 80%, added December 2019, can be toggled any time; the designers wanted players to learn patterns over repeated runs without weakening enemies; "the initial 20% boost is noticeable enough to matter right away, but doesn't break the game"; the creative director says it is tailored to a roguelike and "not a one size fits all solution" — [Inverse interview with Kasavin](https://inverse.com/gaming/hades-god-mode-interview)
- Celeste Assist Mode: game speed from 100% down to 50%, infinite stamina, invincibility, skip chapters, adjustable dashes; Thorson says it is for accessibility, kept in the menu so players who want none do not see it, "meant to be hard", and he proposed for another game: game speed 50 to 100%, extra resurrections, infinite posture — [VICE](https://www.vice.com/en/article/celeste-difficulty-assist-mode), [Gamepur](https://gamepur.com/news/sekiro-celeste-easy-mode-difficulty) (search summaries)
- Hotline Miami's instant restart keeps players in flow; checkpoints are one of the most important innovations for easing frustration; Resident Evil 4 adjusts difficulty from performance without a setting; Control has granular assists — [Game Informer](https://gameinformer.com/b/features/archive/2011/01/07/video-game-stress-relievers) and [Game Developer](https://gamedeveloper.com/design/check-out-i-celeste-s-i-remarkably-granular-assist-options) (search summaries)
- Ghost of Tsushima: combat is meant to be hard enough that players cannot win every fight, because otherwise the character's change of tactics makes no sense — [GDC Vault abstract](https://gdcvault.com/play/1027019/Master-of-the-Katana-Melee)
- Hit reactions in the genre last "about half a second to three or more seconds" — [Signals and Light](https://signalsandlight.substack.com/p/how-do-enemy-attacks-work-with-the)

### Inferences
- The project's assist: a chosen level (0, 3 or 6 steps) gives at most a 0.43 s window and a tell 0.18 s longer. Hades' help is automatic (20% plus 2% per death, and a toggle), the project's silent version (`ac.RetakeEase`) is off by the human's ruling. The difference matters: Hades announces the option and lets it be switched off; a silent change is what he rejected. A middle course the sources support: offer the settings level in the same choice that appears after the third fall ("Proceed / Retry / Print it"), so the help is chosen at the moment it is needed.
- The 1.5 s black applies only to the practice room; in the fight scenes the delay from a fall to play is the choice screen plus `RestartBeat` and the slate. Time it in play; the sources' ideal is an instant restart.
- A slow-motion option (50 to 100% game speed) is the one Celeste option that fits a fight and is a console variable away (`ac.TimeScale` exists, "Hitstop and cuts multiply it"); offering it in the settings is a small piece.

### Gaps
- No developer data on how many deaths a judge will tolerate in a short game; the three-death skip already exists.

## Q19. Playtesting methods for combat

### Takeaway
The cheapest reliable method in the sources is to watch people play without helping, and to log a small number of events (deaths with position, completion) from every run; surveys failed.

### Cited Findings
- A designer's metrics write-up: surveys got under 1% response and vague answers; two events (death, level completion) with level, position, version, session and time sufficed; deaths per level, share of players who died, death location (enemy or pit) and heat maps showed that many players died at the first enemy because of his placement, not his difficulty, and that the dynamic difficulty system started too late — [Pruett, Game Developer, "Hot Failure"](https://www.gamedeveloper.com/design/hot-failure-tuning-gameplay-with-simple-player-metrics)
- Valve's GDC 2009 playtesting slides include a death-concentration heat map; (the PDF could not be read here: it returned binary) — [GDC 2009, Valve's approach to playtesting](https://cdn.fastly.steamstatic.com/apps/valve/2009/GDC2009_ValvesApproachToPlaytesting.pdf)
- A death spike relative to neighbouring areas is the warning sign; some clustering is expected where the challenge is meant — [a post-release analysis via search](https://www.gamedeveloper.com/design/hot-failure-tuning-gameplay-with-simple-player-metrics) (summary)
- Combat events worth logging: attacks, deaths, reloads, dodges, consumables, with attack success, hit spot, damage and distance — a conference talk on analytics via search summary, [Pandora slides](https://www.slideshare.net/DataScienceConferenc1/pandora-22-boosting-game-design-with-analytics-nikola-vasiljevic)
- Ghostrunner's designers watched playtesters to see behaviour patterns — [Inverse](https://www.inverse.com/gaming/ghostrunner-interview-cyberpunk-hotline-miami) (summary)
- Combat is tuned from "intuition, playtesting, and data" — [Signals and Light](https://signalsandlight.substack.com/p/how-does-enemy-attack-timing-work)

### Inferences
- The project has the instruments: `ac.ShowTiming` (how early or late each parry was), `ac.AutoHuman` (a test hand that reacts after an average of N ms and misses now and then), `ac.AutoParry` (lead), and the Marks/PlayNotes. A sweep of `ac.AutoHuman` at 250, 300 and 350 ms over the bedroom and roof beats, counting falls per string, would find an unwinnable string without a person (larger piece L9; the project's rule against new tools applies, so this reuses existing variables only).
- With the human the only live playtester, the method is: he plays one beat, says nothing, and the build writes `ShowTiming` lead histograms; a tight cluster at -0.07 to 0 means the window is too tight, at 0.2 to 0.22 that he is mashing.

### Gaps
- No combat-specific playtest protocol from a developer; the Valve slides could not be read.

## Second ranked list: the ten most valuable larger changes

Ranked by value for the judged categories (Fun, Gameplay, Visuals, Ambition, Audio), then by cost. Each is a larger piece because it touches a class layout (a header change needs an editor restart per CLAUDE.md), needs new art or effects, or changes balance across scenes. Costs are in working days of one session that writes C++, doubled per the project rule. The full how-to follows in "Larger pieces".

| Rank | Piece | Cost | Lifts | Basis |
|---|---|---|---|---|
| 1 | L1. A visible bullet with a slow last metre and a true cut | 2.5 to 3 days | Visuals, Gameplay, Ambition, Theme | Ghostrunner slow bullets and ricochet; Witchfire on flight time; Bayonetta slowdown |
| 2 | L2. Enemy that reads the player (counters to guard-holding, early-pressing, retreating, idling) | 2 days | Gameplay, Fun, Ambition | Vossen, Cooper, AI-reactions article |
| 3 | L3. Local hitstop and weight table, hitboxes on world time | 1.5 days | Fun, Visuals | Sakurai, SmashWiki, forum notes on montages |
| 4 | L4. A blow that cannot be parried and must be stepped | 1 day | Gameplay, Fun | Critpoints, Sekiro wiki |
| 5 | L6. Roof duel in three phases | 1.5 days | Level design and progression, Gameplay | Sekiro, Vossen, Wayline |
| 6 | L7. Hall slot ring, near and far groups, barks | 2 days | Gameplay, Audio, Visuals | StraySpark, Vossen, AI-reactions article |
| 7 | L5. Optional hard lock-on for the duels | 1.5 to 2 days | Gameplay | Critpoints lock-on |
| 8 | L8. Spatial warnings for attackers from behind | 0.75 day | Gameplay, Audio | Signals and Light |
| 9 | L9. Bot sweeps with `ac.AutoHuman` and a lead log | 1 day | Fun (through tuning) | Pruett, Valve |
| 10 | L10. Swept-sphere blade hits | 3 days | Visuals | Unreal forum consensus |

Also worth listing but lower: L6b a visible posture cue on Vee (1 day), L11 pistol stickiness and body reactions (1.5 days).

## Larger pieces (replaces the first pass's "Not for this jam"; each with how-to, cost and risk)

Each item gives: what it is, how to build it in this code base, cost, risk, categories lifted, and the sources. Where the project's rules matter (CLAUDE.md: header changes need an editor restart; only the driver edits C++ and `make_sets.py`; no new tools unless NOW.md names them) it says so.

**L1. A visible bullet with a slow last metre and a true cut (2.5 to 3 days; risk medium; Visuals, Gameplay, Ambition, Theme).**
- What: today the roof gunman's shot is a hit test at the end of a 0.42 s tell, drawn as a two-frame line (`Strike()`, `Combat->Tracer`). Make it a projectile the player sees travel, slow for the last metre before his knife, and cut or sent back in the air.
- How: (1) A new `AACBullet` actor (new files `ACBullet.h/.cpp`, one line in `ACEnemy::Strike`) with position, velocity, owner, `ArriveAt` (world time). At fire time compute the arrival: `Flight = Clamp(Distance / Speed, 0.18, 0.30)` s (choose the speed so the flight is 0.18 to 0.30 s; my estimate, a cruise rather than a blur, after the Ghostrunner description) and shorten the tell by the flight so that tell plus flight equals today's 0.42 s. (2) Decide at arrival, not per frame: at `ArriveAt` call the same test as now (`ReceiveAttack`, `IsParryLive`), so frame-rate independence is kept; the sprite only moves along the line, using a line trace from the last to the new position each tick (sweeps, as Q11) so it cannot tunnel at low frame rates. (3) Cover test stays at fire time (the existing `ACBulletPath` trace); a covered bullet flies to the cover point and sparks there. (4) The cut: when the guard decision is "parried", slow the world to 0.3 for the last 0.12 s of flight (`SlowBeat`), freeze the actor at the knife for the hitstop, then reverse its velocity along the line back to the owner at three times speed and call `TakeRiposte` on its arrival, so the returned bullet is seen to land. For a normal parry send it to the ground at the knife with the `BulletCut` effect; the exact one returns it (D5). (5) Visuals: `NS_Shot` already takes `User.Length`; add a short ribbon and a small moving light (the project's rule is exposure 5, so the light must be about 7000 cd class as the muzzle light). (6) Audio: a whistle that rises over the flight and a "tick" at the cut; both through `UACSoundBank`.
- Risk: the player's camera and slow beat during flight; Axon firing while the player is mid-step (the step passes the bullet, `IsSlipLive`); the bedroom's gun (Axon legs-only) must reuse it or keep hitscan behind `ac.BulletFlight 0`. The hall's gunmen stay as they are (113 bullets in flight is a cost with no gain).
- Basis: Ghostrunner bullets move slowly and ricochet to the shooter ([PCInvasion](https://www.pcinvasion.com/?p=210583), [AFK Gaming](https://afkgaming.com/gaming/general/ghostrunner-2-how-to-parry-oncoming-attacks-and-projectiles)); Witchfire rejected curved bullets as a cover cheat, which is why the cover test stays at fire time ([The Astronauts](https://www.theastronauts.com/2019/02/witchfire-aim-assist)); a timed dodge slows time about 0.25 s ([de Heras](https://threadreaderapp.com/thread/1385104062157254660.html)); the telegraph of a charge-up sound and a bright flash ([Stout](https://gamedeveloper.com/design/enemy-attacks-and-telegraphing)).

**L2. An enemy that reads the player (2 days; risk medium for balance; Gameplay, Fun, Ambition).**
- What: a short memory of how the last six blows were answered, and one counter per bad habit.
- How: add `FACPlayerRead` to `AACEnemy` (header change; restart the editor): counters of exact parries, normal parries, held-guard blocks (already `BlocksInARow`), slips, hits taken, presses swallowed by `ParryLockout`, and the distance. In `BeginString()` choose the next string by rule, from the existing `Strings` plus three new kinds: (a) a held guard twice in a row, so the next blow is the red-tell unparryable one (L4); (b) two lockout presses (an early-presser), so a feinted blow (D4); (c) distance above 350 cm for 1 s (a retreater), so a gap-closer lunge (a translate of 400 cm over 0.2 s after a 0.30 s tell, `AddActorWorldOffset` as the blow's existing closing run does, `ACEnemy.cpp:612`); (d) idle for 1.2 s, so attack now (D2). Keep randomness: pick the counter 70% of the time, so the player cannot game it, and never twice in a row (Vossen's "strong attacks used sparingly").
- Cost and risk: balance can make a fight unwinnable; keep `Ease` and the assist bonuses applying to the new blows; log the rule chosen with `UE_LOG` (the project already logs).
- Basis: context-driven decision tree with randomness ([Vossen](https://gamedeveloper.com/design/enemy-design-and-enemy-ai-for-melee-combat-systems)); reactive timing with a set number of player blocks as trigger ([Cooper](https://signalsandlight.substack.com/p/how-does-enemy-attack-timing-work)); detect exploitation and change tactics ([Game Developer](https://gamedeveloper.com/design/you-had-me-at-aaaahhh-on-the-importance-of-reactions-in-game-ai)).

**L3. Local hitstop and a weight table (1.5 days; risk medium; Fun, Visuals).**
- What: the freeze today is `SetGlobalTimeDilation` to 0.0001 for 0.035 to 0.20 s. In the hall each kill freezes 113 figures, the ragdolls and the camera together.
- How: replace `HitstopLeft` with a small list of `{two actors, seconds}`. On start set each actor's `CustomTimeDilation` to 0.02 (not 0, because forum reports say notify states end at 0 and restart on resume) and set the mesh's `GlobalAnimRateScale` to 0, or `Montage_Pause`; on end restore the saved values (store them, do not write 1; re-entry guard as the UE example says, [uhiyama-lab](https://uhiyama-lab.com/en/notes/ue/game-feel-hit-feedback/)). Keep global freeze for the last blow of an exchange (0.20 s) and the flourish only. Vibrate the mesh (a small offset along the blow, scaled by camera distance), not the capsule, during the freeze (Sakurai). Keep `Strike()` and `LandMove()` on world time so a freeze never changes a result.
- Weights table (one place, `HitstopFor(EACHitWeight)`): light blow landing 3 frames, normal parry 4, heavy or riposte 5 to 6, bullet parry 2 to 3 (projectiles get less, Sakurai), last blow 12, brawl kill 4, with a hard cap of 12 (Sakurai caps the longest). Fighting-game comparison: 8, 12 and 15 or 16 frames for light, medium and heavy ([de Heras](https://threadreaderapp.com/thread/1385104062157254660.html)); Smash hitlag of 8 frames (Melee) to 15 (Ultimate) for a 15% hit ([SmashWiki](https://ssbwiki.com/Hitlag)). Third-person melee runs shorter; the project's 3 to 5 frames sit under both.
- Risk: `PlayClip`/`PlayBlow` pacing and `ACFighter` timers may not follow `CustomTimeDilation`; read them first. Do not use it on the hall's ragdolls (physics ignore it).

**L4. A blow that cannot be parried and must be stepped (1 day; risk low; Gameplay, Fun).**
- What: parry dominates because every blow can be parried. Add one blow per phase that a parry and a held guard cannot answer; the answer is the existing step (`Slip`, 0.28 s of safety).
- How: `FACAttack::bUnparryable` (header change). In `AACPlayer::ReceiveAttack`, after the dodge branch, return early to `TakeHit` if set (skip the parry and block branches). Tell: a different pose already exists for each kind (Sweep, Thrust, Heavy); use the Sweep, with a double pulse of the glint and a lower, longer tell sound, so it is different by sound as well as by sight; the project's palette keeps red for blood, so do not use red. First one appears in phase two after one teaching blow with `Ease` 3. Reward of the step already exists (steady shot, slow beat 0.55 at 0.3).
- Basis: "every enemy should have moves that cannot be parried" ([Critpoints](https://critpoints.net/2024/03/30/parries-are-the-mindkiller/)); Sekiro's thrusts and grabs ([Samurai Gamers](https://samurai-gamers.com/sekiro-shadows-die-twice/posture-system/)); "enforcers should clearly show when attacks won't work" ([Vossen](https://gamedeveloper.com/design/enemy-design-and-enemy-ai-for-melee-combat-systems)).

**L5. An optional hard lock-on for the duels (1.5 to 2 days; risk medium for the camera; Gameplay).**
- What: a toggle (middle mouse or pad stick click) that turns the character and eases the camera toward the duel's enemy; off by default.
- How: in `AACPlayer`, `bLocked` and a target; reuse the camera-assist code (`ACPlayer.cpp:569-591`, which already turns at up to 45 degrees a second keeping 20 degrees off centre) with a higher rate (120 degrees a second, never taking more than 0.3 s to settle); strafe-relative movement while locked (Critpoints' benefit); release on a fast mouse flick or when the target is down. Friction: slower turning while locked (Critpoints' remedy for the "combat becomes distance" problem). Show the cue as a faint ring under the target.
- Risk: the project's rule is that the camera belongs to the player; this is player-chosen, so it fits; but the camera's wall collision (probe 18 cm) must not fight the lock.
- Basis: [Critpoints lock-on](https://critpoints.net/2015/05/24/what-is-your-ideal-form-of-lock-on-in-action-games/), [UX of Elden Ring lock-on](https://uxdesign.cc/improving-elden-rings-lock-on-experience-3207035bea28).

**L6. The roof duel in three phases (1.5 days; risk low to medium; Level design and progression, Gameplay).**
- What: Axon has one phase of four strings and flees at 2 of 5 health. Give it a shape: phase one, single shots, as now; phase two (health 3 or less), paired shots 0.55 s apart and a move to the next cover between strings (`Approach` already walks around cover); phase three (health 2), he rushes: one shot then a knife thrust (reuse Vee's `Thrust`, `Ease` 2) when the player is within 300 cm.
- How: `BeginGunman` gets a `Phase` switch driven by `Health`; each phase swaps `Strings` and sets `KeepDistance` (330, 330, 120); the transition is in play, with a line spoken and a 0.4 s `SlowBeat` (no cut, as the project's rule). Rests follow D1.
- Basis: keep old moves, add new, finish with a test, transition inside the fight ([Wayline](https://www.wayline.io/blog/crafting-legendary-boss-battles), secondary); Sekiro bosses as combinations of earlier lessons ([SUPERJUMP](https://www.superjumpmagazine.com/the-art-and-science-of-sekiros-combat/)); delays introduced gradually ([Wayline](https://www.wayline.io/blog/the-art-of-the-fakeout-combat-design)).

**L7. The hall's slot ring, near and far groups, and barks (2 days; risk medium; Gameplay, Audio, Visuals).**
- What: tokens exist; positions and voices do not.
- How: in `AACCharge::TickCrowd`, give every figure a ring slot around the player by role: blades take the melee band (150 to 250 cm from him), guns the mid band (500 to 800 cm), the rest hold the far band (1200 to 2000 cm) and shuffle sideways; only figures in the melee band may enter `Rushing` (this is the "near group"); a figure is promoted to a freed slot nearest its bearing (bands from [StraySpark](https://www.strayspark.studio/blog/attack-token-system-ue5-group-combat-that-feels-fair); the principle from [Vossen](https://gamedeveloper.com/design/enemy-design-and-enemy-ai-for-melee-combat-systems)). Keep a 150 cm clear zone (DmC). With the camera-sensitivity advice, charge a gun two tokens when he is behind the camera (`Mind.Dist` and the dot against the control rotation). Add a random 0.2 to 0.4 s start delay between two token starts. Barks: 12 to 20 lines in the generated voices, each with a cooldown of 6 s and a global one of 1.5 s (`Spaced(Kind, Gap)` exists at `ACCharge.cpp:1844`), triggered on a token claim ("behind him!"), on a fall of a neighbour, and on the flourish; barks are audio tells, not HUD, which also helps the off-screen case.
- Basis: [Signals and Light on camera and tickets](https://signalsandlight.substack.com/p/how-do-enemy-attacks-work-with-the), [AI-reactions article](https://gamedeveloper.com/design/you-had-me-at-aaaahhh-on-the-importance-of-reactions-in-game-ai); F.E.A.R. barks are only seen through a summary.
- Cost note: the barks need 12 to 20 new audio files from the voice generator and an entry in `DEVLOG.md` "Generation ledger".

**L8. Spatial warnings for attackers from behind (0.75 day; risk low; Gameplay, Audio).**
- What: in the bedroom Vee and Axon can come from two sides; the guard already turns to the attacker. A 3D tell sound from the attacker's position (the `tell` sound is played by `this`, so it is already spatial) plus a brief dim of the screen edge on the attacker's side while an off-screen blow winds up.
- How: in `ACHUD`, if the attacker's screen position is outside the viewport, draw a 40 px edge gradient on that side, alpha rising with the wind-up; or, if no HUD is wanted, raise the `tell` sound by 4 dB and pan it. Camera assist (`CamAssist`) already turns to a committing attacker.
- Basis: indicators are common in frenetic third-person games and range from centred warnings to directional arrows ([Signals and Light](https://signalsandlight.substack.com/p/how-do-enemy-attacks-work-with-the)).

**L9. Bot sweeps and a lead log (1 day; risk low; Fun through tuning).**
- What: no new harness: run the existing `ac.AutoPlay 1` with `ac.AutoHuman` at 250, 300 and 350 ms over beats 11 (first duel), 13 and 17 (roof) and record falls per string and the distribution of press leads (the data `ac.ShowTiming` already computes); the numbers say which string is unfair.
- How: a `UE_LOG` line per parry result (string index, attack index, lead, outcome) and a script that sums them from the log. The project rule "no new machinery unless NOW.md names it" applies: ask the coordinator to name it, or keep it to a log line and a grep.
- Basis: two logged events were enough to find the first-enemy and camera problems in a published case ([Pruett](https://www.gamedeveloper.com/design/hot-failure-tuning-gameplay-with-simple-player-metrics)); the Valve slides could not be read.

**L10. Swept-sphere blade hits (3 days; risk high; Visuals).**
- What: replace the timed contact of `LandMove()` and `Strike()` with a sphere sweep along the knife socket during the clip's contact frames.
- How: an `AnimNotifyState` pair on the blow clips (or a window from `LandInClip - 0.05 s` to `+0.08 s`), each tick `SweepSingleByChannel` of a 12 cm sphere between the socket's last and current positions, substepping when the tick is longer than 20 ms; catch up after hitches by sweeping the whole skipped path; hits registered once per swing; hurtboxes as the capsule plus a chest sphere. Keep the timed result as the fallback (`ac.SweepHits 0`).
- Why it ranks last: the timing is authored and fair at any frame rate, and the blades only look wrong if a blow is seen to pass through someone; the cost is high and a regression would break the three duels' tuned timing.
- Basis: [Sphere Trace Melee on Lower FPS](https://forums.unrealengine.com/t/sphere-trace-melee-on-lower-fps/137216) and the Unreal Fest 2024 summary ([forum](https://forums.unrealengine.com/t/talks-and-demos-melee-hit-detection-with-no-compromises-unreal-fest-gold-coast-2024/2109804)); Smash keeps hitboxes active during hitlag ([SmashWiki](https://ssbwiki.com/Hitlag)).

**L6b. A visible posture cue on Vee (1 day; Gameplay, Visuals).** Posture is a bar nobody sees. Drive her eye glow (`EyeGlow` is already a material parameter, `ACFighter.cpp:957`) and breath by `GetPosture01()`: dim and steady at 0, flickering above 0.7, extinguished while `Broken`. Sekiro's posture is a visible bar and the broken state is the payoff ([SUPERJUMP](https://www.superjumpmagazine.com/the-art-and-science-of-sekiros-combat/)).

**L11. Pistol stickiness and a body reaction to a hit (1.5 days; Gameplay, Fun).** A 3 to 5 degree circle on the pistol that slows the crosshair near a target (pad only) and bends the shot a degree toward the chest inside a smaller circle (both devices), circles on the gun with strength falling past the effective range ([Witchfire](https://www.theastronauts.com/2019/02/witchfire-aim-assist)); on Axon a hit adds a 25 cm step back and a 0.15 s arm drop to the 0.45 s flinch ("how enemies react to hits" is the feel of a gun, [Sabbagh](https://gamedeveloper.com/design/tools-of-destruction-creating-the-perfect-shooter-firearm)). The numbers are my estimate; no developer published any.

## Source status after pass two (first half; superseded where the final block at the end differs)

Sourced now (opened and read): Sucker Punch's PlayStation Blog article (reaction time about 0.3 s, first hit reactable, 2 or 3 attackers overlapping, parry and perfect parry rewards); Vossen's Game Developer article (2 to 3 s average between an enemy's attacks, slot systems, near and far groups, tells); Thompson's write-up of Doom's AI (tokens per attack type, stealing, HFSM, accuracy falling with player speed); Sakurai's Famitsu column (hitstop scales with damage, caps, per-hitbox modifiers, projectiles less); SmashWiki's hitlag formulas; the de Heras thread (Street Fighter V 8, 12, 15 frames; Bayonetta about 0.25 s slowdown); Thorson's forgiveness article (kinds of leniency, no frame counts); Kasavin's Hades interview (20% plus 2% per death, cap 80%); the Game Sense and Critpoints defence articles; Cooper's cadence articles; the Game Developer AI-reactions and telegraphing articles; the Witchfire aim-assist post; the Replica Island metrics article; a 2020 paper's reaction times via search summary.

Replaced estimates: the 350 to 600 cm ring is replaced by third-party bands (melee 150 to 250, mid 500 to 800, far 1200 to 2000 cm); the "about 1.0 to 1.5 s is slow" guess is replaced by the sourced 2 to 3 s average per enemy; the human reaction time estimate (0.20 to 0.25 s) is replaced by 0.3 s in game contexts and 140 to 200 ms in the lab; the first-pass token and teaching proposals are marked built.

Still estimates (no source found, labelled where they appear): input buffer frame counts for fighting games and Celeste; any bullet speed, flight time, deflect window or tell length from a shipped game; ring slot radii from a primary source; per-weapon time to kill; recoil and spread values; posture numbers in Sekiro; every `D1` to `D9` target number (they follow the sourced principles but the numbers are mine); the Vlambeer "30 tricks" list (not retrievable).

Could not open or read: GDC Vault talks (only abstracts public): "Melee AI in The Last of Us Part II", "Master of the Katana" (Ghost of Tsushima), "Creating Conflict: Combat Design for AAA Action Games" (GDC Europe 2016), "Authored vs. Systemic" (GDC 2017), id Software's "Embracing Push Forward Combat in DOOM" (GDC 2018); Valve's GDC 2009 playtesting PDF (binary, no reader here); Capcom's Street Fighter V hitstop column (HTTP 503, and archive copies are blocked); Game AI Pro's "Beyond the Kung-Fu Circle"; Swink's book and the "Juice it or lose it" and "Art of Screenshake" talks (videos; secondary summaries only); the Famitsu Sekiro interview; Sakurai's video on eight hitstop techniques (summaries only); a Sekiro datamine page (connection refused).

Conflicts the writer should keep: Sekiro's deflect window is 12 frames in several community sources and 30 frames (7 after a recent release) on one wiki; Street Fighter V's heavy hitstop is 15 frames in the de Heras thread and 16 in the Capcom snippet; Swink's real-time threshold is 100 ms in one review and 240 ms in another; whether a Sekiro deflect staggers or not is disputed in the comments of one essay; whether Hades keeps God Mode resistance when the option is switched off differs between two guides.

# Pass 2, item 4: the bedroom and roof duel rules with file and line (second half of the pass; read-only on the project)

Source state read today. `ACDirector.cpp` and `ACEnemy.cpp` are modified in the working tree, so line numbers can shift by a few lines; they are given as read. Files are in `D:/code/UnrealGameJam/AsCharged/Source/AsCharged/`.

## Who is on the stage, and which rules are shared

- Bedroom is four beats: `DuelOne` (Vee alone, `BeginPhaseOne`, `ACDirector.cpp:405`), `DuelTwo` (Vee in phase two and Axon the gunman together, `ACDirector.cpp:1369,1371`, Axon `BeginGunman(3.0, 5.0)` then `LegsOnly`), `DuelThree` (Vee in phase three, Axon again if he has not gone, `1391,1403`). Roof is `RoofDuel`: Axon alone, `BeginGunman(2.0, 5.0)` (`ACDirector.cpp:1434`).
- Both enemies obey one turn: `RequestAttack` gives a single `TurnHolder` (`ACCombatSubsystem.cpp:336-352`); `Approach` asks for it (`ACEnemy.cpp:579`), `EndTurn` gives it back. In `DuelTwo` Vee and Axon therefore alternate, so the cadence the player meets is the interleave of two enemies' rests, not one enemy's. The sums in the first half of this file are per enemy; the bedroom's phase-two threat gap is shorter than they say (about half, if both are ready), the roof's is as stated.
- The shared timing constants are `ClashHold` 0.12 s, `RestDistance` 300 cm, `FlinchTime` 0.28 s (`ACEnemy.cpp:20-22`); `ac.FightPace` 1.3 divides non-shot wind-ups (floor 0.28 s, line 40) and every rest, shots included (line 43), and is read at play start (`ACEnemy.cpp:28-29`).

## Bedroom: Vee

| Rule | Value | File:line |
|---|---|---|
| Phase one strings (eased), wind-up/recover before pace | Cut .95/.50 Ease4; Sweep .90/.50 Ease4; Cut .78/.32 + Sweep .50/.50 Ease3; Thrust .90/.55 Ease2; Heavy 1.25/.65 Ease2; Sweep .74/.30 + Cut .46/.30 + Thrust .62/.55 Ease1; Cut .68/.28 + Cut .42/.32 + Heavy 1.05/.65 | `ACEnemy.cpp:143-149` |
| Phase one rests (before pace) | 2.2, 2.2, 2.2, 1.6, 1.5, 1.6, 1.6 | same |
| Phase one other | strings in order; the same string repeats after a blow that lands (`bRepeatStringOnHit`); shots do nothing (`bImmuneToShots`); `MaxPosture` 9, `BrokenTime` 6.0; first blow 1.8 s after start; `EngageRange` 230 | `151-164` |
| Phase two strings | Cut .70/.30 + Thrust .50/.50 (Ease1); Sweep .66/.28 + Sweep .44/.50; Heavy 1.05/.60; Thrust .66/.28 + Cut .42/.28 + Sweep .50/.55 | `171-174` |
| Phase two rests | 2.4, 2.6, 2.4, 2.6; `MaxPosture` 0 (cannot break); first blow 2.2 s after start | `171-188` |
| Phase three strings | Cut .66/.28 + Sweep .44/.50; Thrust .62/.50; Sweep .62/.26 + Cut .40/.26 + Heavy .95/.60; Cut .60/.26 + Thrust .44/.50 | `194-197` |
| Phase three rests | 1.8, 1.7, 1.9, 1.8; `MaxPosture` 5, `BrokenTime` 2.6; `MaxHealth` 14; kneels at 0 (`bSpentBreaks`); first blow 1.6 s after start | `194-213` |
| Tell | glint `TellLead` 0.26 s (+0.03 per assist step, +0.03 per ease step) before the blow; sound at the same moment; swing sound and effort grunt 0.09 s before | `592-603` |
| Closing the gap | she runs in inside the blow, up to 600 cm/s on the first blow of a string and 380 later, to knife reach 112 cm; strikes at `Since >= Windup`, waits `LateGrace` for a late press | `606-629` |
| After a blow | `Recover` (the blow's own), then the next blow of the string or `Idle` for the string's rest; in `Idle` within 300 cm she backs away at 0.8 input; then `Approach` to 230 cm | `639-673,516-529` |
| Hit range | `min(Range, Reach+34)`: knife reach 118 cm + 34 | `734,769` |
| His parry costs her | 1 posture, heavy 2, exact +0.5 (`Spend`); stopped on his guard 0.5; a blow that finds air 1.0; hit or miss ends the string and gives `EndExchange` 0.30 s on a hit | `824,833,845,850` |
| When she blocks him | `Idle` or `Approach`: anything is stopped (`bGuarded`); two blocks within 1.6 s trigger her counter (Cut, wind-up 0.46, recover 0.50, rest 0.9); a blow while she winds up and no glint yet "stops her"; with the glint, or heavy, she takes it and hers still comes | `905-944,325-335` |
| Flinch | 0.50 s (crush 0.66), then `Idle` 0.5 s; `Broken` then `Idle` 0.6 s | `675-692,982` |
| Returned bullet at her | `TakeRiposte(2.0)`: +2 posture, flinch 0.55 s | `996-1026` |
| Shots at her in phase three | a plain shot while `Idle`/`Approach` is knocked away and costs her 1 posture; shot twice within 2.2 s she comes in (counter if within `EngageRange + 70`, else a run for 1.6 s) | `1073-1107` |

Measured against sourced practice (these replace the first-half sums where they differ):
- Blow-to-blow inside a string: recover (0.26 to 0.55) plus next wind-up (0.31 to 0.60 after pace) is 0.6 to 1.1 s. The tell for a 0.31 s wind-up (0.40/1.3) is 0.26 s: it starts 0.05 s after the wind-up does, so the pose gives almost no warning. Sucker Punch limited the first hit of a string to a reactable one and let later hits be faster ([PlayStation Blog](https://blog.playstation.com/?p=332432)); phase three's later blows (0.31 to 0.34 s, floor 0.28 s at `ACEnemy.cpp:40`) are in that spirit, but every first blow (0.46 to 0.96 s) also has only 0.26 s of glint, which is under their 0.3 s figure (D3 stands).
- String-to-string: recover about 0.5 plus rest 1.15 to 2.0 plus approach about 0.4 plus first wind-up 0.46 to 0.96 gives 2.5 to 3.9 s in phase one (teaching, intended), 2.9 to 3.3 s in phase two alone, 2.3 to 2.5 s in phase three, against a published average of two to three seconds between one enemy's attacks ([Vossen](https://gamedeveloper.com/design/enemy-design-and-enemy-ai-for-melee-combat-systems)). Phase two is the slow one, and Axon's strings interleave only while he is on the stage.
- Her three phases are a teaching ramp as the sources recommend for bosses: new blows one at a time (phase one, `Ease`), a new element (the gun) in phase two, a bar that breaks in phase three ([SUPERJUMP on Sekiro](https://www.superjumpmagazine.com/the-art-and-science-of-sekiros-combat/); [Wayline](https://www.wayline.io/blog/crafting-legendary-boss-battles), secondary).
- Phases one and two cannot be won by striking (he will not strike her; `bImmuneToShots`), so phase one's `MaxPosture` 9 is the only exit that is not time: nine posture is about 7 to 9 parried blows (1 each, heavy 2, exact 1.5). With about 2.5 s per string and mostly one or two blows per string that is about 6 to 8 strings (about 25 s) of faultless play; one blow that lands repeats its string (`bRepeatStringOnHit`), which is the one place a fall costs time and not life. Arithmetic from the table, not a measurement: verify in play.

## Bedroom: Axon (phase two and three)

Same machine as the roof (below), with `BeginGunman(3.0, 5.0)` (flees at health 3 or less, of 5), then `LegsOnly` (`ACEnemy.cpp:1040-1072`): every plain shot above 80 cm from the floor is turned away with a spark, a ricochet and a guard clip; a shot to the legs drops him and he crawls to the door (speed 58 cm/s, `ACEnemy.cpp:458-488`). So in the bedroom the pistol cannot hurt him except at the legs, and his own shots must be parried with the knife; the gun duel there is a lesson and a puzzle, not a fight to win by trigger speed. No timing change recommended beyond D1's interleave note.

## Roof: Axon

| Rule | Value | File:line |
|---|---|---|
| Strings (shots; wind-up/recover; not paced) | Shot 1.15/.60 Ease2; Shot .95/.40 Ease1 + Shot .60/.60; Shot 1.00/.60; Shot .85/.36 + Shot .55/.36 + Shot .55/.60 | `ACEnemy.cpp:220-223` |
| Rests (before pace; after pace) | 2.6 (2.00), 2.8 (2.15), 2.4 (1.85), 3.0 (2.31) | same, and `43` |
| Health, flee | `MaxHealth` 5, flees (dormant, "gone") at health 2 or less; ordinary hit 1; a steady shot is worth 2 (`Damage >= 1.5`) and so is a returned bullet (`TakeRiposte(2.0)`) | `ACDirector.cpp:1434`, `ACEnemy.cpp:1109-1128,996-1005` |
| What staggers him | only a steady shot or a returned bullet; an ordinary hit "hurts and shows" and his aim holds; flinch 0.45 s | `1134-1148,675-682` |
| Spacing | keeps 330 cm (`KeepDistance`); walks back when nearer than 250; shoots anyway after 1.2 s of backing off; holds and shifts when another body is in the line; strafes between shots; cover stops bullets (trace at fire time) | `ACEnemy.h:109`, `ACEnemy.cpp:530-583,750-765` |
| Tell | glint `TellLead` + 0.16 s for a shot (0.42 s before), pitch 1.35; aim line (`ShotAim`) rising to 1 | `592-596,309-316` |
| Resolution | at `Since >= Windup`, if his press is live (or `LateGrace` 0.07 s) the shot is parried; else it finds him (`Strike`, hitscan, tracer for two frames) | `619-629,713-805` |
| His parry of a bullet | `IsParryLive()`: press within 0.22 s before to 0.07 s after; exact 0.075 s; sends it back only with the knife out (`bSwordOut`) or an exact press; slow beat 0.5 s at 0.3; hitstop 0.04 s; steady shot for 0.50 s | `ACPlayer.cpp:1291-1346` |
| Step past it | the "slip" (Space): 0.28 s of safety in a 0.40 s step, again after 0.62 s, steady shot and slow beat 0.55 at 0.3 | `ACPlayer.cpp:53-58,1252-1273` |
| His own gun | `FireInterval` 0.55 s, 6 rounds, reload 0.9 s; 3 plain hits take his health from 5 to 2 (1.1 s of fire) while he keeps shooting; a steady shot or return takes 2 | `ACPlayer.h:174-177` |

Measured against sourced practice:
- Strings one and two are the lesson (Ease 2 and 1: the tell 0.06 and 0.03 s longer, the window 0.07 and 0.035 s longer, `ACEnemy.cpp:592`, `ACPlayer.cpp:735`) and run on 2.0 and 2.15 s rests; that is right for a first bullet. Strings three and four reach 1.85 and 2.31 s after the player has learned the single shot; D1's cut applies there.
- Because plain shots do not stagger him and the pistol puts three hits in 1.1 s, a player who ignores the knife can finish the duel before the second string unless a shot lands on him. Whether the film wants the parry-and-return route (the game's central image) or the shooting route to win is a decision; as built, returned bullets (2 damage, staggers) and steady shots (2, staggers) are the decisive ones, which favours the parry.
- One enemy has no second pressure to fill the quiet, which is why D1 matters most on the roof; the published 2 to 3 s average is for an enemy in a group.

## What the review found, set against the code

- The retake raised an assist on every retake: confirmed in the code, now gated by `ac.RetakeEase` (default 0), `ACGameMode.cpp:287-297`. With it on, six retakes would give a window 0.43 s and a tell 0.18 s longer for the rest of the film; with it off, the only changes are the settings floor and the blows' own `Ease`. The human ruled on Nov 14 that there be no silent easing; nothing here proposes switching it on.
- Assists in the sources are announced and toggleable (Hades' God Mode, Celeste's Assist Mode, [Inverse](https://inverse.com/gaming/hades-god-mode-interview), [VICE](https://www.vice.com/en/article/celeste-difficulty-assist-mode)); the project already offers a choice at the third fall (`ACGameMode.cpp:225-266`), the natural place to say "this fight can be eased" (Q18).


# Pass 2, item 2 (batch A): sourced numbers that replace first-pass estimates

Input buffers, replacing "4 to 8 frames, estimate" in Q1 and Q12:
- Super Smash Bros. Ultimate buffers an input for 9 frames (down from 10 in the previous game); Melee's differs by character - [SmashWiki, Buffering](https://www.ssbwiki.com/Buffering), [SmashBoards thread](https://smashboards.com/threads/buffer-mechanics-in-melee.512821/) (search summaries).
- Tekken 8 holds buffered inputs up to 8 frames (about 133 ms at 60 fps) and will not queue a move if the character is not already in the needed stance - [Hotspawn guide](https://hotspawn.com/fgc/guide/tekken-8-taking-advantage-of-the-input-buffer) (search summary; the page's "0.13 milliseconds" is a slip, 8 frames is about 133 ms).
- A game-dev blog says fighting games typically use 3 to 5 frame buffers, with more lenient buffers in action games - [Wayline, "Lenient input buffers"](https://www.wayline.io/blog/lenient-input-buffers-ruining-fighting-games) (blog, not a developer source).
- Against these, the project's 0.28 s parry-press buffer is 17 frames, the pistol's 0.6 s is 36 frames and the chain `NextAfter` 0.14 to 0.30 s is 8 to 18 frames: longer than any fighting-game figure above, which is right for a game with a 0.26 s tell and a player on a laptop, but it means an early press is never lost and a mash is punished only by `ParryLockout`.

Parry windows, replacing the 12-frame estimate:
- Sekiro: the default deflect window is 30 frames (0.5 s) before the hit by one wiki and one mod page, 0.4 s by a correction in that mod's comments, shrinking to 7 frames if the guard button was recently released or spammed; the commonly repeated 12 frames (0.2 s) is a different figure and the sources do not reconcile - [Fextralife](https://sekiroshadowsdietwice.wiki.fextralife.com/Deflection), [Nexus mod 1374](https://www.nexusmods.com/sekiro/mods/1374). A Sekiro-style deflect mod for another game uses 3-frame and 8-frame deflects, the 3-frame "perfect" one with extra poise damage - [Nexus mod 3471](https://www.nexusmods.com/eldenring/mods/3471) (a mod, not the developer).
- Against that, the project's normal window (0.22 s, 13 frames) and exact window (0.075 s, 4.5 frames) sit between the Sekiro-style 3 and 8 frame deflects and under the 30-frame default; an exact tier of 4.5 frames is a little more forgiving than the 3-frame mod and much wider than a fighting game's 2 frames ([Game Sense](https://gamesense15.substack.com/p/defensive-mechanics)).

Attack concurrency, replacing the "3 tokens" and "350 to 600 cm" estimates for a one-versus-many fight:
- A published battle-circle tutorial uses a cap of 2 simultaneous attackers in its demo and notes that "more cinematic games use 1"; denied enemies strafe in a random direction for "a second or two" and ask again; `attackRate` is set well above the real attack speed and has a fluctuation term to make pressure less predictable - [Tuts+, "Battle Circle AI"](https://code.tutsplus.com/battle-circle-ai-let-your-player-feel-like-theyre-fighting-lots-of-enemies--gamedev-13535t) (tutorial, with no values for radii).
- With the earlier sources (Sucker Punch: 2 or 3 attackers overlapping; the third-party Unreal bands 150 to 250, 500 to 800, 1200 to 2000 cm) the hall's cap (1 shooter and 1 blade rising to 3 and 3) is inside the sourced range. A denied figure that strafes for 1 to 2 s is what the hall's `Waiting` state does (0.2 to 1.0 s).

Aim assist numbers: Halopedia says the radius varies by weapon, shrinks when zoomed, weakens with distance, stops beyond a per-weapon maximum; an optional larger outer radius where the pull is weaker - no numeric values on the page - [Halopedia, Magnetism](https://halopedia.org/Magnetism). Witchfire's post gives none either. Still no sourced number for a pistol assist; mark estimates as estimates.

Could not source (tried): Capcom's own Street Fighter V hitstop column (HTTP 503 twice); Dustloop's Hitstop page (HTTP 403); the Vlambeer talk list (summary pages only); the Juice It or Lose It transcript (the pages returned a sign-up and a "coming soon" page); a datamined Elden Ring parry table.


# Pass 2, item 2 (batch B): a primary numeric source for hit feel (a lead developer's open prototype)

The game-feel prototype of a former Dead Cells lead developer (deepnight, built for a 2019 teaching talk, MIT licence, updated 2024) is public as source code. These are numbers read from the code, so they are developer-made values, not a recommendation and not for a 3D melee game, but they replace several "estimate" labels with a real reference. Repo: [deepnight/gamefeel](https://github.com/deepnight/gamefeel); files read: [Game.hx](https://raw.githubusercontent.com/deepnight/gamefeel/master/src/game/Game.hx), [Entity.hx](https://raw.githubusercontent.com/deepnight/gamefeel/master/src/game/Entity.hx), [Hero.hx](https://raw.githubusercontent.com/deepnight/gamefeel/master/src/game/en/Hero.hx), [Mob.hx](https://raw.githubusercontent.com/deepnight/gamefeel/master/src/game/en/Mob.hx), [Bullet.hx](https://raw.githubusercontent.com/deepnight/gamefeel/master/src/game/en/Bullet.hx), [Options.hx](https://raw.githubusercontent.com/deepnight/gamefeel/master/src/game/Options.hx). The prototype exposes 33 toggles for its effects (blink impact, flash, camera shakes, camera bump, camera zoom bump, squash and stretch for mobs and hero, bullet randomisation, gun animations, shell casings, muzzle fx, bullet tail, impact fx, blood, recoil visual and movement, control locks, enemy physical reactions, corpses, small-step and cliff helpers, just-in-time jump, input queue, slow-motions).

- **Hit stop is 4 frames and not a full freeze**: `stopFrame` lasts 4/FPS seconds and the time multiplier drops to 0.1, not 0 (`Game.hx`). Compare the project's `SetGlobalTimeDilation(0.0001)` for 0.035 to 0.20 s: the prototype's 4 frames at 0.1 are the same length as the project's parry stop (0.07 s, 4.2 frames), but the picture keeps creeping at a tenth of speed.
- **Slow motion**: default `speedFactor` 0.3 (the project's slow beat uses 0.3 to 0.55); the game speed eases back up at blend 0.2 and down at 0.6; and the base time multiplier is `0.2 + 0.8 * speed` so even full slow-motion never stops the game; the dash uses `addSlowMo(S_Dash, 0.4, 0.8)` (arguments unlabeled in the file).
- **Flash on hit**: a white blink holding 0.06 s (3.6 frames) then decaying by 0.60, 0.55, 0.50 per frame in red, green, blue (`Entity.blink`). Squash on a mob hit 0.6 in x; squash recovers at 0.2 per frame (`Mob.hit`, `Entity.postUpdate`).
- **Knockback**: a first impact within a 0.4 s window bumps the mob horizontally by 0.040 to 0.060 (grid units) with a small upward bump of -0.05; repeat hits inside the window bump by only 0.005 to 0.010 and none upward (`Mob.hit`); bump velocity friction 0.93 (`Entity`). The point of the pair: the first hit moves the enemy, the follow-ups keep him in place so a combo can continue.
- **Camera on a shot**: shake strength 0.1 for 0.2 s, a bump of 3 units backwards, a flash of colour 0xffcc00 at 0.04 for 0.1 s, a shot lock of 0.1 s, a visual recoil of 0.1 s, a post-burst lock of 0.35 s (`Hero.hx`). The project's `ac.Kick` (camera kick on blows) and the Unreal example's 0.15 s shake are the same scale.
- **Coyote window**: 0.15 s (`allowJitJump`, `Hero.hx`); dash 0.12 s with a dash cooldown of 0.8 s; the input queue's duration is in a library class not read (gap). The project's 0.28 s parry press buffer and 0.6 s pistol buffer are therefore longer than the one coyote figure found (0.15 s, 9 frames).
- **Bullet randomisation**: angle and speed jitter (speed 0.95 to 1.05) and the muzzle offset vary per shot so a burst never looks the same twice - a 5% speed spread is the sourced size of "no two alike".

Not found in that code: knockback strength constants for a heavy hit and the shake's camera class. For a 3D game these are a starting scale only.


# Pass 2, item 2 (batch C): boss design and playtesting, from the developers' own write-ups

Boss and encounter design (replacing "all quantitative guidance found was secondary" in Q17):
- Birkhead (senior designer at an action studio, Game Developer, Oct 2011): telegraphs ("reads") need clear wind-ups and must not overlap in look or sound (his example: a claw smash with an 80-frame startup and a click, a claw swipe with a 60-frame wind-up and a chitter, too alike); "longer telegraphs help only up to a point", about 2 seconds, with a sweet spot of 1 to 1.5 seconds, beyond which players count instead of reacting; a hold (a window to attack safely) shorter than one full combo frustrates, and must include the time to reach the boss; bosses should be "larger than life", players mostly want to feel beaten, not to die, and a health bar that is watched constantly signals a failing boss - [Game Developer, "Opinion: Boss design - tips from a combat designer"](https://gamedeveloper.com/design/opinion-boss-design---tips-from-a-combat-designer).
- Stout (Game Developer, Sept 2010): a boss fight in eight beats (build-up that trains the needed skill, intro, business as usual where any new mechanic is taught with no threat of damage, escalation with new attacks, a midpoint false defeat or transformation, full move set at peak intensity, a "kill" sequence, victory); bosses need defences so they can keep using tested attacks instead of being stunned - [Game Developer, "Boss Battle Design and Structure"](https://www.gamedeveloper.com/design/boss-battle-design-and-structure). No durations given.
- A write-up of a Black Myth boss suggests about 2 s of delay after light attacks and 3 to 4 s after heavy sequences (a search summary of an analysis, not a developer statement; the page returned 403) - [UX Collective](https://uxdesign.cc/how-to-design-an-early-boss-fight-wandering-wight-boss-in-black-myth-wukong-6ec8408d06e0).
- Against the project: Vee's three-phase fight maps onto Stout's beats (taught blows, then the gun, then the drawn knife and the break; phase one's `Ease` is "business as usual"). The roof's tell (0.42 s) is well under the 1 to 1.5 s sweet spot for a boss's big attack, correctly, because a pistol shot is a quick attack and the player has the aim line; but the 2.0 to 2.3 s rests are in the range the Black Myth summary gives for light attacks. Birkhead's rule on holds says the player's counter after a parry should leave room for a full combo: his chain's first blow lands 0.24 s after a riposte press and the whole three-blow chain needs about 1.2 s (0.30 + 0.16 + 0.34 + 0.30 + ...), whereas Vee's `Recover` after a parried blow is 0.26 to 0.65 s: there is an opening for one blow, not a combo. That matches his rule that nothing hurts her in phases one and two (so no combo is needed) and is a design point for phase three.

Playtesting (replacing "the Valve slides could not be read" in Q19, from summaries of the same talk):
- Valve's GDC 2009 talk ("Valve's Approach to Playtesting: the Application of Empiricism", Mike Ambinder): sessions treated as experiments testing design hypotheses; methods ranked direct observation, verbal reports, Q&A (surveys, group, individual); observation is valued because behaviour reveals more than what people say, but observers can bias results and the sessions are artificial; observers stay silent; playtesting is not held back to the end or used only for QA or balance; data after launch (Steam) found players stuck in an episode and a patch eased it - [GameSpot, "The Science of Playtesting"](https://gamespot.com/articles/the-science-of-playtesting/1100-6323661/) and a [talk summary](https://videohighlight.com/v/9Yomqk0C6kE) via search; the slide deck is [here](https://cdn.fastly.steamstatic.com/apps/valve/2009/GDC2009_ValvesApproachToPlaytesting.pdf) (binary, not readable in this environment). No sample size could be sourced.


# Pass 2, final: amendments to earlier sections, set against the real code and the new sources

## Amendments to the duel timing recommendations (D1 to D9)

- **D1 and D2, the interleave.** In `DuelTwo` Vee and Axon share one turn (`ACCombatSubsystem.cpp:336`), so the gap between threats the player feels is about half the single-enemy sums; cutting both enemies' rests there would make the room too busy. Apply D2's phase-two cut (1.85 to 2.0 s to 1.3 s) only to Vee's strings after Axon has gone (`bBrotherGone`), and leave Axon's bedroom rests (2.0 to 2.3 s) alone while both are on the stage. The roof, where Axon is alone, takes D1 in full. The rest of D1 (a 2.2 to 2.5 s gap on later strings) stands against the published 2 to 3 s average ([Vossen](https://gamedeveloper.com/design/enemy-design-and-enemy-ai-for-melee-combat-systems)). Birkhead's note that telegraphs beyond about 2 s make players count instead of react, and that 1 to 1.5 s is the sweet spot for a boss's big attack, suggests the roof's rests of 2.0 to 2.3 s plus a 0.85 to 1.15 s first wind-up are long enough for the player to stop reading and start counting ([Game Developer, Birkhead](https://gamedeveloper.com/design/opinion-boss-design---tips-from-a-combat-designer)); that note is about large boss attacks, so read it as a direction, not a rule for a pistol.
- **D3 (first blow 0.30 s reactable).** Sourced twice: Sucker Punch's 0.3 s for a visual stimulus and a limit that the first hit of a string be reactable ([PlayStation Blog](https://blog.playstation.com/?p=332432)); a lab range of 180 to 200 ms for light and 140 to 150 ms for sound ([Scientific Reports](https://link.springer.com/10.1038/s41598-020-62450-9)). The first-pass estimate of 0.20 to 0.25 s for human reaction is replaced by these.
- **D4 (a delayed blow).** Also from Birkhead: reads must not overlap in look or sound, so a feint's glint-hold needs a visibly different pose from the real tell, not the same one held longer, or it reads as a bug; "blur reads only on purpose" ([Birkhead](https://gamedeveloper.com/design/opinion-boss-design---tips-from-a-combat-designer)).
- **D5 and the Dead Cells numbers.** The prototype's hit stop never reaches zero speed (0.1 of normal for 4 frames) and its slow motions never stop the game (base multiplier 0.2 + 0.8 x speed) ([deepnight/gamefeel, Game.hx](https://raw.githubusercontent.com/deepnight/gamefeel/master/src/game/Game.hx)). The project's 0.0001 is a total freeze; a floor of 0.05 to 0.1 keeps the picture alive and may make the 0.20 s final-blow freeze read as weight rather than as a hang. The 0.1 is sourced, the 0.05 is my estimate (`ac.HitstopFloor`).
- **D7 (missed step 0.5 s).** The only sourced forgiving window of this kind in an action game is 0.15 s (coyote, same prototype); a dead time of 0.5 s on a miss is more than three times it. 0.30 s stays my estimate; 0.15 to 0.20 s would be the sourced-scale choice.

## Amendments to Q1 to Q8 (estimates replaced or confirmed)

| Earlier statement | Now | Source |
|---|---|---|
| "No developer-published parry window" (Q1) | Still true. Community values: 30 frames default (7 after a release) or 12; mods use 3 and 8 frames; project 13 and 4.5 frames | [Fextralife](https://sekiroshadowsdietwice.wiki.fextralife.com/Deflection), [Nexus 1374](https://www.nexusmods.com/sekiro/mods/1374), [Nexus 3471](https://www.nexusmods.com/eldenring/mods/3471) |
| Hitstop bands "2 to 4 / 5 to 8 / 8 to 12 frames" (Q1, blogs) | Developer side: Smash hitlag 8 frames (Melee) to 15 (Ultimate) for a 15% hit, caps 20 and 30; Street Fighter V 8, 12 and 15 or 16; a fighting-game wiki lists hitstop of 7 and 11 frames for light and heavy with hitstun 14, 20 and 24 (search summary only); Dead Cells prototype 4 frames at 0.1 speed; Sakurai says projectiles get less and the longest is capped | [SmashWiki](https://ssbwiki.com/Hitlag), [de Heras](https://threadreaderapp.com/thread/1385104062157254660.html), [KOF XIII wiki](https://srk.shib.live/w/The_King_of_Fighters_XIII/Character_States/Hitstun_Blockstun_state), [Sakurai](https://sourcegaming.info/2015/11/11/thoughts-on-hitstop-sakurais-famitsu-column-vol-490-1/) |
| "Gap between attacks that reads slow: 1.0 to 1.5 s, estimate" (Q1, Q2) | 2 to 3 s average per enemy; a 1 to 1.5 s telegraph sweet spot, with over 2 s making players count (for bosses) | [Vossen](https://gamedeveloper.com/design/enemy-design-and-enemy-ai-for-melee-combat-systems), [Birkhead](https://gamedeveloper.com/design/opinion-boss-design---tips-from-a-combat-designer) |
| "Input buffer 4 to 8 frames" (Q1, Q12) | Smash Ultimate 9 frames; Tekken 8 up to 8; fighting games 3 to 5 (blog); the one coyote window sourced is 0.15 s | [SmashWiki](https://www.ssbwiki.com/Buffering), [Hotspawn](https://hotspawn.com/fgc/guide/tekken-8-taking-advantage-of-the-input-buffer), [Hero.hx](https://raw.githubusercontent.com/deepnight/gamefeel/master/src/game/en/Hero.hx) |
| "Human reaction 0.20 to 0.25 s" (Q1) | 0.3 s in game contexts; 140 to 200 ms in the lab; a sound with the light shortens the light reaction | PlayStation Blog; Scientific Reports (above) |
| "3 tokens, ring 350 to 600 cm" (Q5) | Cap 1 for "cinematic" games, 2 in a demo, 2 to 3 overlapping in a hard shipped game; bands 150 to 250 / 500 to 800 / 1200 to 2000 cm (third-party); denied attackers strafe 1 to 2 s | [Tuts+](https://code.tutsplus.com/battle-circle-ai-let-your-player-feel-like-theyre-fighting-lots-of-enemies--gamedev-13535t), PlayStation Blog, [StraySpark](https://www.strayspark.studio/blog/attack-token-system-ue5-group-combat-that-feels-fair) |
| "Camera shake 0.15 s, scale 0.5" (Q8, UE example) | Dead Cells prototype: shake 0.1 for 0.2 s, a bump of 3 units back, a flash of 0.04 for 0.1 s, a shot lock of 0.1 s | [Hero.hx](https://raw.githubusercontent.com/deepnight/gamefeel/master/src/game/en/Hero.hx) |
| "Slow motion on the exact parry 0.25 s, estimate" (D5) | Bayonetta about 0.25 s after a timed dodge; Dead Cells default slow-mo factor 0.3 | [de Heras](https://threadreaderapp.com/thread/1385104062157254660.html), [Game.hx](https://raw.githubusercontent.com/deepnight/gamefeel/master/src/game/Game.hx) |
| "Hit marker 50 to 100 ms" (Q16, blog) | Still a blog figure; the prototype's white blink on hit is 0.06 s (3.6 frames) | [Entity.hx](https://raw.githubusercontent.com/deepnight/gamefeel/master/src/game/Entity.hx) |
| "Boss phases: no primary source" (Q17) | Stout's eight beats; Birkhead on telegraphs and holds (a hold shorter than one combo frustrates) | [Stout](https://www.gamedeveloper.com/design/boss-battle-design-and-structure), [Birkhead](https://gamedeveloper.com/design/opinion-boss-design---tips-from-a-combat-designer) |
| "Playtest: Valve slides unreadable" (Q19) | Summaries of the same talk: silent observation, observation before verbal reports, not only at the end | [GameSpot](https://gamespot.com/articles/the-science-of-playtesting/1100-6323661/) |
| "Aim assist numbers" (Q16) | Still none. Insomniac's GDC 2013 talk exists (abstract only: camera acceleration, deadzoning, magnetism, centering, friction); the Destiny wiki lists three parts (bullet magnetism, reticle magnetism, reticle friction, the last two controller only) with no values | [GDC Vault](https://gdcvault.com/play/1017942/Techniques-for-Building-Aim-Assist), [Destiny wiki](https://d2.destinygamewiki.com/wiki/Aim_Assistance) (community) |
| "Kung-fu circle origin" (Q10) | Still only secondary: a Unity cookbook attributes it to an earlier fantasy action game; the Game AI Pro chapter did not turn up | [Packt](https://subscription.packtpub.com/book/game-development/9781783553570/4/ch04lvl1sec56/building-a-fighting-circle) |

## Amendments to the ranked larger pieces

- **L3 (local hitstop)** gains a sourced alternative: a very low time floor (0.1) instead of zero, both fighters, and 4 frames (Dead Cells prototype; Sakurai's cap at the longest). Cost drops to 0.5 day if only the floor is changed (`ACCombatSubsystem.cpp:487`, replace `0.0001` by `max(Base*Effect, ac.HitstopFloor)`), with the per-actor version kept as the 1.5-day option.
- **L6 (roof phases)** uses Stout's beats (build-up, business as usual with no damage threat for a new mechanic, escalation, midpoint false defeat, full move set) and Birkhead's rule that a hold must leave room for a combo; the roof's third phase should give the player a longer opening after a returned bullet (the flinch is 0.45 s today; 0.9 to 1.2 s is my estimate) so that a pistol burst of three at 0.55 s spacing fits.
- **L9 (bot sweeps)** is backed by silent observation and event logging (Valve, Pruett); keep to log lines (the project's "no new machinery" rule).
- **L10 (swept hits)** remains last; no new source changes its case.
- Order unchanged: L1, L2, L3, L4, L6, L7, L5, L8, L9, L10.

## Source status, final (pass two complete)

Sourced from opened pages, newly this half: the Dead Cells-lead prototype's source (hit stop 4 frames at 0.1 speed, slow-mo default 0.3, flash 0.06 s, camera shake 0.1 for 0.2 s, shot lock 0.1 s, coyote 0.15 s); Birkhead and Stout (boss telegraph and holds, eight beats); Tuts+ battle circle (cap 1 to 2, strafe 1 to 2 s); the project's own code with file and line (bedroom, roof, hall, retake and assist rules). Search summaries only (pages not opened or blocked): input buffers (Smash 9 frames, Tekken 8 up to 8), Sekiro frame claims (30 frames, 7 after release; mods with 3 and 8), Valve's playtesting talk, aim assist wiki definitions, the Monster Hunter hitstop controversy (hitstop reduced in the beta, restored by release per secondary reports; no frame table found).

Replaced estimates: human reaction time; the quiet between attacks; the token cap and ring sizes; input buffer frames; hitstop bands; boss telegraph sweet spot; coyote window.

Still estimates, labelled where they appear: every D1 to D9 target number (principles sourced, numbers mine); bullet speed and flight time (L1: 0.18 to 0.30 s); a pistol aim-assist circle; time to kill; recoil values; posture numbers for any shipped game; the 0.05 hitstop floor; the 0.9 to 1.2 s fall after a returned bullet; the 12 to 20 bark counts.

Not retrievable in this environment: Capcom's Street Fighter V hitstop column (HTTP 503, three tries, both languages); Dustloop's Hitstop page (403); the KOF XIII frame table (blocked; figures only from a search summary); the Valve slide PDF (binary, no reader); GDC Vault talk bodies (abstracts only); the Vlambeer and Juice It or Lose It talks (video only; summaries thin); Swink's book; the Famitsu Sekiro interview; Game AI Pro's "Beyond the Kung-Fu Circle"; a Black Myth boss analysis (403).

Conflicts kept: Sekiro's window 30 frames (0.5 s; 0.4 s in a correction) versus 12; Street Fighter V's heavy hitstop 15 versus 16 frames; Swink's real-time threshold 100 versus 240 ms; whether a Sekiro deflect staggers; whether Hades keeps God Mode resistance after the option is switched off; reaction time 0.3 s (game) versus 140 to 200 ms (lab).

Corrections made to my own first-pass claims by reading the code (so the writer does not repeat them): tokens, a posture economy, the exact parry, input buffers, teaching ease and a settings-based assist were already built; the "quiet rubber band" exists but is switched off by the human's ruling (`ac.RetakeEase` 0); the "1.5 s black retake" applies to the practice room only; the roof's bullet is a hit test, not a projectile; hitstop is a total global freeze.
