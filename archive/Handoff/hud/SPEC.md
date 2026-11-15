# HUD: "the record of the take" (claude-side, Nov 14): spec for the driver

Pictures: `hud_mockup_fight.png`, `hud_mockup_door.png` (drawn by `make_mockup.py`; every number below is in it).
**Status: sent to the human 02:21 for his yes. Do not build before he says yes.**
Theme line (rule 7g): the HUD is the court's record of the take being shot: a slate with the night's timecode, the
counts of the indictment over the opponents, film-frame cells for health, exhibit tags for F, a rubber stamp for a
perfect parry. Everything goes in `AACHUD::DrawHUD`'s fight block (`ACHUD.cpp` ~546-700); no new widgets.

All sizes are at 1920x1080; multiply by `S` (= ClipY / 1080) as the code does now.

## Colours (linear-ish sRGB; convert as the existing `FLinearColor`s are)
| name | sRGB | use |
|---|---|---|
| Paper | #EDE6D6 (237,230,214) | every mark, text, full cells, rounds |
| Ink | #0C0B0C | plates (55%), tag text, F key |
| Red | #C8322A | opponent health, lost cell, THE RECORD label, stamp, R RELOAD |
| Amber | #F0B44C | guard wear, opponent posture, RELOADING, speaker name |

**The edge:** every HUD mark (not only subtitles) gets the subtitle's dark soft edge: a black copy blurred ~3 px at
up to full alpha under it. In Canvas: draw each text/rect once in black at 60% offset (+1,+1) and (-1,-1) and once
at (0,+2), then the mark (cheap fake of the blur). This is what makes it read on the lit windows and the white door.

## Fonts (all already in `Content/Fonts`, OFL, logged)
Cinzel Bold (`CarvedBold`) for names and labels; Courier Prime Regular/Bold/Italic (`Typed*`) for the slate, counts,
the record, numbers; Lato Bold/Regular (`Sub`/`SubName`) for subtitles and key verbs. Tracking in em of the size.

## Elements
1. **Viewfinder corners**: four L marks, 40 px from each edge, arms 38 px, 2 px thick, Paper 32%. Always on in play
   (not in cuts, not in menus).
2. **Slate**, top left at (64, 58): red dot 10 px at (64, 63); `TAKE 09` Courier Bold 20 px, tracking 0.12, Paper
   92%, at x 84 (the take number replaces today's bare number top right); below at y +26: `THE BEDROOM  23:47:12:08`
   Courier Regular 16 px, tracking 0.06, Paper 62%. Scene name per set (THE BEDROOM, THE LANDING, THE ROOF, THE
   KITCHEN); timecode = a fixed start per beat + real seconds, frames at 24, so it runs.
3. **Opponent card(s)**, top centre. One opponent: centred on W/2. Two: at W/2 -270 and W/2 +270 (side by side,
   not stacked). Per card from top = 50:
   - count label `COUNT ONE` (Vee) / `COUNT TWO` (Axon), Courier Bold 14 px, tracking 0.1, Paper 85%, centred.
   - name `VEE` / `AXON`, Cinzel Bold 24 px, tracking 0.42, Paper 95%, at top +20.
   - health bar at top +60: 400 x 6 px, plate Ink 55% with a 1 px Paper 35% outline, fill Red 95% from the left;
     a 1 px Ink 60% tick at every tenth.
   - posture (when > 0): 3 px Amber line at top +52, width 400 x posture, grows out from the centre (as now).
4. **Clyde**, bottom left, x 64, base = H - 96:
   - `CLYDE` Cinzel Bold 17 px, tracking 0.38, Paper 75%, at base - 64.
   - five cells 38 x 16, gap 8, at base - 34: full = Paper 95%, radius 2, with two Ink 50% sprocket holes 4 x 3
     (at x+4 and x+cw-8, y+3); lost = 2 px Red 75% outline plus a red diagonal stroke, no fill.
   - `GUARD` Courier Bold 13 px, tracking 0.2, Paper 60% at base - 6; guard-wear line 4 px from x 134 to the cells'
     right edge, plate Ink 55%, fill Amber. Hidden when wear is 0 (as now). `bMeterEnabled`'s red meter: same line
     style, 8 px under the guard line.
5. **Pistol**, bottom right, right edge W - 64, base = H - 96:
   - `PISTOL` Cinzel Bold 17 px, right aligned, at base - 64.
   - six cartridges 11 x 34, gap 7, top 6 px pointed (a bullet's nose), at base - 36: loaded = Paper 95% with an
     Ink 50% 1 px line 9 px from the top; spent = 1 px Paper 30% outline.
   - left of them, gap 22: `5/6` Courier Bold 28 px Paper 92%. Reloading: cartridges come back one by one at Paper
     55%, and in place of the count `RELOADING` Courier Bold 20 px Amber, with a 2 px Amber underline that fills with
     `GetReload01()`. Empty: `R  RELOAD` in Red.
6. **Exhibit tag for F** (every F prompt: open, wash, push her off, go on): drawn at the projected point of the thing
   (or the opponent's hip), offset (+60, -50). Paper 96% tag 48 px tall, a notched left end (point 18 px), a punched
   Ink hole 10 px, an Ink key 28 x 28 with `F` in Courier Bold 20 Paper, then the verb in Courier Bold 22 Ink.
   A 2 px Paper 70% string from the tag's hole to the point, which gets a 4 px dot. Soft shadow (+3,+4). Clamp to
   the safe area. Pops in over 0.12 s (scale 0.9 -> 1). Plays `ui_paper` quietly when it appears.
7. **Perfect parry stamp**: replaces `EXACT`. Red, Cinzel Bold 52 px tracking 0.28, inside a 440 x 110 double box
   (5 px and 2 px), rotated -7 deg, speckled worn ink, at (W/2 + 330, 0.60 H) so it never covers the subtitle. In:
   scale 1.4 -> 1.0 in 0.08 s; holds 0.4 s; fades by 0.7 s (as now). Sound: `ui_stamp`. The good/late/early timing
   readout stays behind `ac.ShowTiming`.
8. **Subtitles** (today's `Subtitle()`): Lato Bold 42 px Paper, centred, top at y 850 (one line) and rising for two;
   speaker name above in Lato Bold 19 px, tracking 0.28, **Amber**, upper case, at -34. The dark edge as now.
9. **The record** (the tip line, `Director->Tip`): at y 940: label `THE RECORD` Courier Bold 14 px tracking 0.25 Red
   90%, 18 px gap, then the tip in Courier Italic 22 px Paper 82%; the pair centred.
10. **Keys row**: at y 1018, centred, 34 px between pairs: key outline 1 px Paper 55%, radius 3, 24 px tall, at
    least 26 px wide, key text Courier Bold 14 Paper 75%; verb Lato Regular 18 Paper 60%. (LMB/RMB as words in the
    key; the mouse glyph may stay if he likes it.)
11. **Crosshair**: unchanged (it was asked for and works).

## States to check on a frame each
fight, one opponent, full; two opponents; Clyde at 1 cell; guard wearing; reloading at 50%; empty; F tag on the
door and on Vee; perfect parry; a two-line subtitle with the record line up; a cut (`bInCut`: corners, slate,
cards, Clyde and pistol hidden; subtitles stay).
