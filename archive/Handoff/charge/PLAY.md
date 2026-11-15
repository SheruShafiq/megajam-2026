# Play the 114 (lane/charge) — built, not played

One command, from a terminal on this PC (it opens its own window; the main checkout is not touched):

```
"C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "D:\code\UGJ-lane-114\AsCharged\AsCharged.uproject" -game -ACBeat=21
```

(`tools\play.cmd 21` plays from the title: the game resets `ac.Beat` at start. `-ACBeat=21` is the switch that works.)

## The keys (as in every fight; what is new is that he strikes)
- **Left mouse, someone close:** the step through them. A kill gives the step back at once: chain them.
- **Left mouse, nobody close:** the pistol, at whoever is nearest the middle of the picture. One bullet, one figure.
  A knife kill puts a round back (the marks under the count).
- **Hold left mouse, then let go:** the long step, through a whole rank.
- **Right mouse held:** the pistol raised; left mouse then always shoots.
- **Shift, a press:** a dash where you are moving (or where you look); held, you run. Dash at a line of them
  and he goes through: up to four are cut, their eyes go out, and they fall together a beat later.
- **Every 15 kills without being hit** the knife is ready (it glints; the red rule under the count turns white):
  the next step's kill becomes a flourish: time slows and he cuts everyone round him.
- **Their weapons are yours:** the firm carries katanas and sawn-offs. Kill one and it drops, glinting: walk over it.
  - **Katana:** left mouse is a longer step that cuts everyone along it. **F** (or right mouse + left) throws it:
    it carries everyone in its line to the first pillar and sticks there; go and pull it out.
  - **Sawn-off:** left mouse blasts a short cone (up to five go down); two shells, then the next click (or F)
    throws the gun at the nearest.
- **The heavies** (the big ones, further in) take two cuts or bullets; a blast, the flourish, the long step or a
  thrown katana takes them at once.
- **Space:** the knife's guard. A shot that meets it (when the line of light turns white) goes back down its line
  and kills the shooter; a blade that meets it is answered. Without a threat it is his sidestep.
- Anything that would hit him he knocks aside by himself (a beat of time, never the chain). Nothing kills him.
  The last six of them come for him, and any off the screen are marked at its edge.

## The numbers he can turn (open the console with the key under Esc, type, Enter)
| Variable | Default | What |
|---|---|---|
| `ac.ChargeVent` | 1 | 0 = the old montage instead (the fallback) |
| `ac.ChargeStep` | 720 | how far the step reaches, cm |
| `ac.ChargeStepTime` | 0.13 | seconds the step takes |
| `ac.ChargeStepPast` | 110 | how far past the body he lands, cm |
| `ac.ChargeCooldown` | 0.5 | seconds before a step that killed nothing comes back |
| `ac.ChargeHitstop` | 0.085 | the freeze on a knife kill, seconds |
| `ac.ChargeChainWindow` | 3.0 | seconds between kills before the chain lapses |
| `ac.ChargeRank` | 1400 | the long step's length, cm |
| `ac.ChargeHold` | 0.38 | seconds held for the long step |
| `ac.ChargeArm` | 260 | the camera's arm in the hall, cm |
| `ac.ChargeSide` | 55 | the camera's offset to his side, cm |
| `ac.ChargeTell` | 0.8 | seconds a gun shows its line of light before it fires |
| `ac.ChargeParry` | 0.3 | seconds Space stays live |
| `ac.ChargeAlive` | 113 | how many stand in the hall at once (113: all of them) |
| `ac.ChargeSpot` | 2600 | the follow spot on him, candelas (0 off) |
| `ac.ChargeRounds` | 6 | rounds in the pistol |
| `ac.ChargeFlourish` | 15 | kills unhit for the flourish (0 never) |
| `ac.ChargeFlourishReach` | 340 | how far round him the flourish cuts, cm |
| `ac.ChargeArms` | 1 | 0 = knives and pistols only (no katanas, no sawn-offs) |
| `ac.ChargeStartArm` | 0 | start holding 1 a katana, 2 a sawn-off (to try each at once) |
| `ac.ChargeSwordReach` | 900 | the katana's step, cm |
| `ac.ChargeCleave` | 170 | how wide the katana's step cuts, cm |
| `ac.ChargeBlastRange` | 950 | the sawn-off's reach, cm |
| `ac.ChargeBlastCone` | 30 | half its spread, degrees |
| `ac.ChargeThrowSpeed` | 4200 | a thrown katana, cm/s |
| `ac.ChargePunch` | 1 | the lens kicking wide on a kill (0 off) |
| `ac.ChargeRagdoll` | 1 | bodies fall by physics, thrown along the blow (0: fall clips) |
| `ac.ChargeAutoParry` | 1 | he knocks aside what would hit him (0: a hit costs the chain) |
| `ac.ChargeDash` | 650 | the dash, cm (0: none) |
| `ac.ChargeDashCut` | 1 | the dash cuts up to four in its line (0: it only moves him, stopping at a body) |
| `ac.ChargeHisLight` | 700 | the small light that rides with him, figures only, cd (0: none) |
| `ac.ChargeNudge` | 1 | how hard the dead are thrown aside by his dash, step and blasts (0: they lie still) |
| `ac.ChargeMono` | 1 | black and white, only the blood red (0: colour; read when the scene begins) |
| `ac.ChargePress` | 0.25 | how far the camera rides back and up in a crowd (1: the old) |
| `ac.ChargeBleed` | 1 | how much blood a kill throws (0.35: the old amount) |
| `ac.ChargeStainLife` | 10 | seconds the blood on the floor stays before it fades (rule 4: Teen) |
| `ac.ChargeCamSmart` | 1 | the camera reads the fight (0: the old fixed rig) |
| `ac.ChargeLens` | 70 | the lens, degrees (a crowd widens it a little) |
| `ac.ChargeLead` | 1 | how far the camera leads ahead of him (0: centred) |
| `ac.ChargeSlashLife` | 0.2 | seconds a cut's swing stays on screen |
| `ac.ChargeKillBeat` | 0.3 | seconds after a kill before the next cut (a press in it waits) |
| `ac.ChargeTellLines` | 0 | 1: the old line of light from each drawn gun; 0: a glint at the muzzle |
| `ac.ChargeEndShot` | 1 | the low shot on the 114th, held until the cut to the judge (0: his camera stays) |
| `ac.ChargeLampSparks` | 1 | a dying lamp pops and rains sparks (0: it only stutters out) |
| `ac.ChargeFlashStep` | 1 | SHIFT steps to whoever is ahead at any range, cutting the line (0: the old short dash) |
| `ac.ChargeSuperCooldown` | 15 | seconds before Q (his fury) is ready again |
| `ac.ChargeEntrance` | 1 | the doors kicked open and Clyde walking in out of the light (0: he stands in the hall from the first frame) |
| `ac.ChargeFury` | 1 | Q: time stops, they are marked, he goes through them, his blade goes home, they fall at once (0: the quick run through eight) |
| `ac.ChargeFuryCount` | 10 | how many the fury takes at most |
| `ac.ChargeEndEdit` | 1 | the end cut as a film: he turns, the judge from where he stands, under the bench, the gavel close (0: one shot of the judge) |
| `ac.ChargeMore` | 1.4 | bodies in the hall for each one on the count (the count still ends at 141 on the last of them) |
