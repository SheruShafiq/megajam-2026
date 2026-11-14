# The 114 — lane/charge notes (claude-charge)

Checkout `D:/code/UGJ-lane-114`, branch `lane/charge`, editor port 18061 (proven 14:55: answers with this
checkout's uproject). The lead folds this into `DEVLOG.md` at merge.

## 1. The fallback (Nov 14, 15:00–15:35) — built, self-played windowless, not played by him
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

## 2. The vent, first playable (Nov 14, 15:40–16:40 local) — built, self-played, NOT played by him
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

## Ledger (paid calls)
| When | Tool | What | Cost |
|---|---|---|---|
| Nov 14 16:20 | fal, ElevenLabs SFX via `gen_sounds.py` | charge_drum x3, charge_boom, charge_lamp x2, charge_return (prompts in `gen_sounds.py`) | about $0.02 |

Commits: the first (3316ae3) carries the brief's "Claude Fable 5.2" co-author line; this session is Claude Opus 5.5,
and later commits say so.
