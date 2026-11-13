# New fire, sparks and blood: how to put them in the game (2026-11-13, effects session)

Built and judged in a probe editor (`D:\t\FxProbe`, MCP port 18089), never in the game's editor: one session drives
that. Everything is script, so installing is one run in the game's editor.

## 1. Rebuild the effects in the game (no code change)
```
python AsCharged/Scripts/make_fx.py            # all four; or --only fire|sparks|shot|blood
python tools/uemcp.py py AsCharged/Scripts/save_all.py
```
It re-imports `SourceArt/FX/T_Flame_8x8.png`, makes `M_FXFlameBook` and `M_FXDrop`, and rebuilds `NS_Fire`,
`NS_Sparks`, `NS_Shot` in place (never deleted, so `AACFire` and the combat subsystem keep their references) and
makes `NS_Blood` (new). Do not run it while a package cooks.

- **Fire** (`NS_Fire`): a simulated flame (`fx_sim.py flame`, 64 frames) on tall sprites, each its own height and
  start frame; glow at the foot, embers, thin smoke well above. Brighter than before (strength 34 against Nov 12's
  20): check it against the house front's lamps and turn `Flames` rgb down in `make_fx.py fire()` if it bleaches.
- **Sparks** (`NS_Sparks`, same User.Count / User.Speed): a fan along the system's forward (cone 55 degrees), not
  the whole sphere; long streaks that arc down and cool white, gold, red; a second smaller spray 35 ms later; bits
  that fall; a small flash and a horizontal glint. The light on the fighters stays the game's `ClashLight`.
- **Shot** borrows a setting from sparks; unchanged otherwise.

## 2. Two small code changes (for the lead; need an editor restart, a header changes)
1. **Sparks fly the way the blow is thrown off.** `UACCombatSubsystem::Clash` passes `FVector::UpVector` as the
   direction, so every parry now throws a fan straight up. Better: the parrying blade's outward direction
   (from the attacker toward the defender's knife, tilted up 30 degrees), e.g. add a `Toward` parameter to `Clash`.
2. **Blood on a landed blow or shot.** Add beside `SparksFx`:
   ```cpp
   // .h
   void Blood(const FVector& At, const FVector& Toward, int32 Count = 12, float Speed = 320.0f);
   UPROPERTY() TObjectPtr<UNiagaraSystem> BloodFx;
   // .cpp, OnWorldBeginPlay, next to SparksFx (never in a constructor)
   BloodFx = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FX/NS_Blood.NS_Blood"));
   // .cpp: the same body as Sparks(), with BloodFx
   ```
   Call it where damage lands: `AACEnemy::TakeBlow` (at the hit point, toward the blow's travel), `AACEnemy::TakeShot`
   (`Where`, `Direction`; Count 16, Speed 420), `AACPlayer::TakeHit`. Not on a parried or blocked blow.
   Rated for teens: brief, no pools or stains, nothing that stays on a body or the floor.

## How each was judged
`fx_stage.py` builds a night stage lit and exposed like the game (fixed exposure 5, the game's post settings);
`fx_look.py --burst` fires an effect during play in a floating window and photographs it slowed to a tenth.
Frames: `devlog/img/2026-11-13-fire-simulated.png`, `devlog/img/2026-11-13-sparks-and-blood.png`.
Still unjudged: any of it in the game's own sets, at game speed, by a person.
