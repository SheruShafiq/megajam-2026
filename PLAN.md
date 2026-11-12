# Plan — "As Charged" (working title), theme: Director's Cut

Written 2026-11-11 after the theme reveal, before the contest period. A plan only: no game
content exists yet, and the on-screen words are written after 00:00 ET on Nov 12.
The human directs and decides; Claude questions, recommends and builds.

## The game in one paragraph
A court reads the charges against a hired killer. Each fall of the gavel is a hard cut to a
fragment the player performs with one button: his wife pleading, his brother at the roof's edge,
his home in flames. Nothing violent is shown; the cut lands first. Before the verdict, the
director's cut begins: the same night, uncut and playable. His wife and brother were handlers
placed in his life to control him, sent that night to kill him. He will not fight back until he
has to. The court then adds a last charge, and the player gets it as a fever-dream rampage
through the faceless network he holds responsible. Then the verdict.

**How it shows the theme:** the same events, cut two ways, tell opposite stories; the gavel is
the cut; the director's cut is the playable truth.

## Structure and length (about 9 minutes)
1. **Court and theatrical cut, ~90 s.** Charge, gavel, fragment, three times. One button each.
2. **Director's cut, ~5 min.** Thirty seconds of paradise (home, greeting, one warm room).
   Upstairs: the ambush. Phase 1 parry only, he refuses to strike. Phase 2 the brother joins with
   a gun. Phase 3 he fights back. Chase to the roof. The fire.
3. **The last charge, ~2 min.** A second location: a mangled dream of the house and the court,
   full of faceless figures. Sword out for good, one-hit kills, generous aim, the charge count
   racing up. Pure release after the heavy fighting.
4. **Verdict.** Back to the gavel.

## Fixed decisions
- **Implied, never shown.** Teen rating (rule 8). The gavel falls before any killing blow in the
  first cut. No pregnancy, no gore: sparks and silhouettes.
- **Camera.** Third person over the shoulder, and it stays the player's through every fight. Composed
  frames are for story beats only (the court, the fragments, the draw, the falls, the last charge).
  Changed on Nov 12 by the human's ruling: the first version cut to a side angle on every attack,
  about once every two seconds, and it was "very jarring"; "do not take the camera out of user's control".
- **Combat.** One parry button answers everything. Gun always. Parries fill a meter that brings
  the sword out briefly; in the last act it stays out. The morphing gun gets two forms at most.
- **Look.** Our own: flat painted shapes, heavy shadow, few colours, dark and grimy. Names of
  existing games or films never go into an asset prompt (rule 4).
- **Characters** on the Unreal mannequin skeleton (Rodin generate plus auto-rig), animated as
  stepped key poses with `tools/pose`. The faceless figures are one mesh, reused.
- **Sound.** Generated or made by us, never library audio (rule 15c: sourced assets are not
  scored). The gavel is the signature sound.
- **Project.** Fresh empty C++ project at 00:00 ET via `tools/jam_start.ps1`. Git with LFS,
  pushed to the private GitHub repo after each commit.

## Four days (ET; add six hours for local time)
| Day | Must exist by the end | Proof |
|---|---|---|
| **Thu Nov 12** | Project created. Heavy movement, gun, parry with its cut, one test enemy. Wife fight phase 1 in grey boxes. | The human plays ten minutes and says whether the parry is fun. If not, day 2 starts there. |
| **Fri Nov 13** | The whole game start to finish in grey boxes: court cards, three fragments, duel phases, roof, fire, rampage, verdict. First real sounds: gavel, parry, gunshot. Bodies generated and rigged. | **Packaged Shipping build passes the smoke test from a clean folder.** |
| **Sat Nov 14** | Look pass on house, court and dream. Poses for wife and brother. Effects, full sound, music, judge voice test. DLSS in the package with a fallback. Game icon. | Second packaged build. The human plays it through twice. |
| **Sun Nov 15** | Morning: onboarding, balance, bug fixes only. **12:00 feature freeze.** Then package, smoke test, 30-60 s video at 1080p, dev log, tools and sourced-assets lists. | **Submitted by 18:00 ET by the human, once.** The last three hours are spare. |

## Where each score comes from
| Score | What earns it | Day |
|---|---|---|
| Theme | The structure itself; gavel cuts; the charge count as HUD | 1-2 |
| Fun | The parry; the rampage as contrast | 1, 2 |
| Gameplay | Three-phase duel that teaches without a tutorial; gun plus earned sword | 1-3 |
| Ambition | A game played twice with opposite meanings; moves authored by an agent from targets | 2-3 |
| Visuals | One painted look across three sets; particle fire, sparks and shots; a drawn night sky; DLSS | 3 |
| Level design | Fragments reused as full scenes; rising arc from one button to rampage | 2 |
| Audio | Gavel, generated effects on every action, music, judge voice | 2-3 |

## If we run late, cut in this order
1. Second gun form. 2. The brother's phase shrinks to a short scripted fight. 3. The roof chase
becomes a cut. 4. Judge voice becomes text. 5. DLSS and the RTX award.
Never cut: the court frame, the parry, the packaged build on day 2.

## What the human does
- Plays at each proof and says what feels wrong. Listens to sounds a minute at a time.
- Sets up the itch.io page, team name and Epic-account email before Sunday.
- Submits. Agents never upload or submit (rule 17).

## Open
- Final name. "As Charged" is free of existing games as far as a search on Nov 11 shows.
- Whether she is ever named; the exact wording of the charges and the verdict.
