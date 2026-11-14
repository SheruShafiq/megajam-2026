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

## Ledger (paid calls)
None yet.
