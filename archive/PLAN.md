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
   Upstairs: the ambush, in a bedroom of thirteen metres by nine. Phase 1 he only defends: she comes with a
   knife and he will not use the pistol on her. Phase 2 the brother fires from the door and is fired at.
   Phase 3 he raises it at her. The roof: a pistol duel among cover. The fire.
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
- **Combat.** Changed on Nov 12, evening, after the human played it ("Parry sucks, combat sucks", "a katana also
  makes no sense for this story") and chose its replacement ("parrying bullets away with your knife sounds
  AWESOME"). A pistol in his right hand, a knife held reversed in his left. Left mouse fires (six rounds, R
  reloads). Right mouse raises the knife: on time it knocks a bullet or a blade away, the frame holds for a beat,
  and the next shot is steady and counts double; simply held, it stops blades and wears. Space is a quick step.
  The camera stays his. The wife fights with a knife and he will not shoot her until the story turns ("He raises
  it."); the brother has a pistol; bullets stop at cover. No swords anywhere once the last charge is remade.
  The first version was one parry button that answered everything, and a sword earned by parrying.
- **Look.** Our own: flat painted shapes, heavy shadow, few colours, dark and grimy. Names of
  existing games or films never go into an asset prompt (rule 4).
- **Characters** on the Unreal mannequin skeleton (Rodin generate plus auto-rig). Motion comes from clips
  (the engine's mannequin set retargeted, Meshy's library and text-to-motion); the first day's stepped key poses
  were "god awful" and are being retired pose by pose. Things are held with per-body grips and finger curls.
  Faces do not speak: there is no lip sync on generated figures. Open on Nov 12: whether the whole cast becomes
  faceless dressed figures like the judge (the human's idea; one test body made), with speech as voice-over.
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
- **DONE Nov 13, 13:45 (claude-fx), waiting for the human's eye: install the new fire, parry sparks and blood.**
  Installed, rebuilt, looked at; the fire's tongues made smaller and more numerous after the first look. Follow `Handoff/fx/INSTALL_FX.md`: run `make_fx.py` in the game's
  editor and save, then the two code changes (sparks thrown the way the blade throws them, not straight up;
  `Blood()` where blows and shots land), restart, and look at each in its own set (house front fire, a bedroom
  parry, a landed blow) at game speed. Then ask the human to look.
  **Code half done (Nov 13, 12:50 local; compiled for Shipping, not yet built into the editor or seen):** `Blood()`
  and `ThrownOff()` in `UACCombatSubsystem`, `Clash(..., Toward)` with sparks thrown from attacker to defender
  tilted up 30 degrees, blood on landed blows and shots (enemy and player). What is left: `make_fx.py` + `save_all.py`
  in the game's editor, then `tools/editor.ps1 -Action restart` (a header changed), then look (`ac.Fx blood` is new).
- **UE 5.9 features we are not using yet** (audit, Nov 13 03:10 local, against Epic's 5.9 Preview notes and what is
  installed in `C:\Program Files\Epic Games\UE_5.9`). In order of what they would do for the score:
  1. **Kimodo (animation, our weakest area).** NVIDIA's text-to-motion model, shipped as engine plugins `Kimodo` +
     `AnimGenOffline` (Experimental), not enabled. Runs locally on the 4090: free and unlimited, against Meshy's
     paid text-to-motion. Takes a text prompt plus constraints (key poses, hand and foot targets, a path on the
     floor), writes ordinary animation clips, so the shipped game does not depend on it. Model weights download
     from Hugging Face on first use (NVIDIA Open Model License, trained on licensed mocap; downloads are
     pre-approved, log the licence). Output is on NVIDIA's SOMA skeleton: retarget to ours (item 3). Try it in a
     probe first: one clip (the judge's gavel strike, say), look, decide. Log it under Tools used.
  2. **Order-independent transparency (`r.AVBOIT.Support=1`, `r.OIT.Method`).** Overlapping translucent things
     (flame sprites, smoke, sparks, glass) blend correctly in any order: no popping where they cross. Straight
     at the new fire. Needs a shader rebuild, and the notes say translucent materials must output only their
     own colour, so the alpha-composite materials may need a change. Try it in the effects probe; measure the
     cost on the human's RTX 4060 laptop before turning it on in the game.
  3. **Retargeting operations `Proximity IK`, `Pelvis Volume`, `Limb Twist`** (plugin `RelativeIKOp`, not enabled):
     keep hands and contacts right across bodies of different proportions. That is the new cast's problem (new
     bodies, old clips) and Kimodo's (SOMA to ours). `Handoff/anim/scripts/retarget.py` uses only the default ops.
  4. **Lumen World Cache (`r.Lumen.WorldCache.Allowed`).** Lumen lighting that also works for skinned and
     deforming meshes and the generated props, with no mesh cards. Needs hardware ray tracing (ours is on). Risk:
     first-launch cost, like hit lighting on Nov 12 (8 fps for 40 s). Test in a package on the laptop or leave off.
  5. **Nanite on the generated props.** `import_assets.py` never enables it; dense Rodin and Tripo meshes are what
     it is for. A free win in frame time; check the zip size after. `AsCharged/Scripts/nanite_props.py` (Nov 13,
     untried: written while another session held the editor) reports per mesh in its default mode; `APPLY = True` turns
     it on for meshes of 20,000+ triangles with no translucent material. Re-run it after every props import (a
     re-import may reset the setting).
  Not worth it this jam: moving the game's animation to the Unreal Animation Framework (Experimental; a rewrite
  of working code three days out), Dynamic Wind (no foliage), Unreal Canvas and the Knowledge Base (tools, not
  the game). Nothing found that holds the engine back: hit lighting is off on purpose (measured), DLSS runs
  through our own port, the build toolchain is right.
- **To do when the human has rebuilt the judge** (his word, Nov 12 night: "keep that in a todo until I have rebuilt
  the judge as well"): the judge's gavel hand. The old body's hand has no fingers, so the gavel in his fist reads as
  lying beside it, most of all from the menu's overhead camera. With the new body: rig with finger bones, re-fit
  the gavel grip and its finger curl, lengthen the visible handle if needed, and photograph the hand close.
- Final name. "As Charged" is free of existing games as far as a search on Nov 11 shows.
- Whether she is ever named; the exact wording of the charges and the verdict.
- Proposed on Nov 12, evening, in `AsCharged/SCRIPT.md` and waiting for the human's read: the film opens on the
  walk home (his wish: "spawned at the end of the street and walking towards my home") and the gavel cuts from his
  own door to the court; the court's cut is a recording inside the story (the house was wired), and his request to
  have all of it played is the Director's Cut; names Mara, Jonah, Halloran.
