# NOW — what is being built, in what order, by whom

**Read this first, every session, before anything else. It is short on purpose.** It replaces reading the dev log
to find out where things stand. If your task is not on this page, say so to the human and on the board before you
start it. Only the lead session (or the review session) edits the order; everyone ticks their own lines.

Last edited: Nov 13, 15:15 local, by the review session. Why each line is here: [REVIEW.md](REVIEW.md).

## The clock (local time, UTC+1)
- Feature freeze **Nov 15, 18:00**. Submitted by the human **Nov 16, 00:00**. Hard deadline Nov 16, 02:59.
- Usage: the main account's five-hour limit resets at 17:30 on Nov 13; a weekly limit was reported at 14:19, its
  reset shown as 05:00. **At most three sessions at once from here on.**

## The one sentence the game has to prove
A court shows three cuts of one night and calls it murder; the player then plays the night uncut, where **a bullet
kills and he is the one man who can cut a bullet out of the air.**

## Decisions waiting for the human
Each has a recommendation and what it costs in [REVIEW.md](REVIEW.md), part C. Nothing below the feel pass starts
without them.
| # | Decision | Recommended |
|---|---|---|
| 1 | The fights | COMBAT.md's identity with its cheap half only: feel, aim line and the cut, tells by light, pressure, open-then-shoot. No takedown, disarm or feint clips. |
| 2 | The house | Its spine only: kitchen, hall and stair, landing, bedroom as one shell, six hours, the teleport as fallback. Not the five-room house. |
| 3 | The last charge | A real arena on the fight rules (6-8 h: no faceless enemy exists yet) if the bullet cut is good in his hands by Nov 14 midday; otherwise today's montage of 37 presses stays, with pistol and knife. The sword goes either way. |
| 4 | The street walk | Parked until the Nov 14 evening build is green. |
| 5 | Packaged runs | A package every night, played unseen (`-RenderOffScreen`) or while he is away. |
| 6 | The second-draft script | Goes into the game now; he reads it by playing the court. |

## The queue, in order (three lanes; one session each)
**Lane A: fights** (the strongest model). Owns `ACPlayer.*`, `ACEnemy.*`, `ACCombatSubsystem.*`, `ACTuning.*` and
the fight beats of `ACDirector.cpp` (DuelOne to RoofDuel, Rampage, their cases in `EnterBeat`).
- [ ] A0. Hands first (faults, not tuning): a tapped right mouse parries for its whole window (today the knife
      drops after 0.12 s, so a tap fails where a hold works); left mouse is never silently dead (remember one
      press; let him fire with the knife up); the bullet leaves the muzzle for the point the camera aims at; a
      crosshair he can see. The test hand taps for 0.30 s and never moves: it cannot find these, a person can.
- [ ] A1. Feel pass: fight speed, acceleration, turn rate, camera arm, side offset and lens as `ac.*` console
      variables (most are `const` today), so the human sets them by hand in one sitting. Hit-stop, a camera kick
      (none exists) and a shove on every landed thing, his own bullets included. Vertical sync is on by default
      (`ACSettings.cpp` about `:240`): let him try the fights with it off.
- [ ] A2. The aim line on every gunman, the aim locked when it appears, the line checked for every shot of a
      string (bullets pass through Vee today); the cut; a bullet cut in its last 0.15 s goes back down its line
      (the code exists, gated on the old sword); one bullet kills a faceless gunman.
- [ ] A3. Tells by light on the outline (needs B1).
- [ ] A4. Blades press: no backing off between strings, shorter rests; backing away no longer wins the first duel.
- [ ] A5. Open, then shoot. Vee's phase one faster. The roof: Axon takes three, not fourteen.
- [ ] A6. What ends each fight is shown (the hidden meter of the second duel gets a name or goes); the steady
      shot after a cut is shown. Swords off the screen: the practice partner, the sheathed one in the kitchen.
- [ ] A7. The last charge, by decision 3.

**Lane B: look and house.** Owns `AsCharged/Scripts/make_sets.py`, the look scripts, materials and lights.
- [ ] B1. The rim and the outline on every body in the game, at the film's brightness, one colour per set
      (`Handoff/art/scripts/ue_figure_materials.py` is the source; the overlay is set in `AACFighter::SetBody`:
      agree that one C++ change with lane A).
- [ ] B2. Exposure and grade per set.
- [ ] B3. The house's spine, by decision 2: shell, stair, ceilings 3.4 m, bedroom about 10 x 7.5 m, generated
      surfaces, one light pass. The uncommitted stair work (`Scripts/blender/make_stairs.py`) is the start.
- [ ] B4. The street, only if decision 4 opens it.

**Lane C: build and words.** Owns the non-fight beats of `ACDirector.cpp` (court, fragments, home, verdict, the
words), `DEVLOG.md`, packaging, commits. Source-only items suit Codex.
- [ ] C1. Commit the stopped sessions' work, one commit per session, saying whose it was; push.
- [ ] C2. Package by `tools/package.ps1` from an ordinary shell; one self-play by decision 5. Then every night.
- [ ] C3. `SCRIPT.md` draft two into the game: cards, lines, names, voiced files, each line held for its clip.
      "That is the cut the court was shown." and "This is the night, uncut." go today.
- [ ] C4. The fragments' one press becomes the trigger (left mouse); the timecode on each exhibit and its return
      in the night.
- [ ] C5. The court's weight: he stands when told, may look round, the gallery answers, the clerk speaks.
- [ ] C6. The ledger as one table of balances; tools and sourced lists brought up to date.
- [ ] C7. Nov 15: the short dev log in front of the long one; the video plan; the final zip.

`ACDirector.cpp` is shared by A and C: claim it on the board with the beat names you will touch, keep to them, and
say when you build.

## Gates: the human plays (nothing is called good before its gate)
| When | What he plays | What it decides |
|---|---|---|
| Nov 13, evening | The practice room and the bedroom with the feel variables; ten minutes at the console | The numbers. Agents do not tune feel alone. |
| Nov 14, about 12:00 | The bedroom slice: outline, aim line, the cut, three phases | Decision 3 |
| Nov 14, about 19:00 | The whole film from a package on his laptop, twice | The fix list for the last day. No new features after it. |
| Nov 15, about 14:00 | The final candidate | Freeze at 18:00; then package, video, dev log, upload |

## Not being built (do not start these)
New settings, launch or menu work. New tools, probes or test harnesses. Takedown, disarm or carry animation.
Cloth on coats. Nanite, order-independent transparency, the world cache. More Kimodo trials than a fight needs.
A sixth set. Anything in `PLAN.md` "Open" that is not on this page.

## The human's own list
- Answer the six decisions.
- Play at the four gates; listen to the new sounds and voices at the first.
- By the evening of Nov 14: team name, the itch.io page, the Epic account email, the end card's line.
- One line for the dev log on what went into the generator for the cast (words, pictures, which).

## Truth about the other design files
`PLAN.md` is the Nov 11 plan with later notes; its day table and score table are history. `SCRIPT.md` draft two is
the words (its "order of the film" is superseded: the court opens). `STORYBOARD.md`'s first block overrides its
table. `COMBAT.md` and `Handoff/house/HOUSE_PLAN.md` are proposals; decisions 1 and 2 above trim both.
