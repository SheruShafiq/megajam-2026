# The 30-60 s video: cut list (draft, claude-writeup, Nov 15; replaces the Nov 14 list)

**What it must meet:** 30 to 60 s; 1920x1080 or more; play in the first 5 s; "Director's Cut" plain; English only;
no brand, logo or vendor name anywhere in the picture (no recorder overlay, no settings screen, no desktop); Teen
(killing implied, blood brief). **Length: 56 s.** Every hard cut lands on a gavel, a shot or a clap.

**Chosen from** the packaged run of Nov 15 01:23 (`Packaged/AsCharged/selfplay/auto_000` to `auto_052`, one or more
frames a beat) and the lane's frames in `devlog/look/charge/`. Lines in quotes are as on screen in those frames
unless marked **[script]** (from `AsCharged/SCRIPT.md`, not seen in a frame). Recut only if the final build's
picture differs from these frames.

## The cut

| # | Time | Beat | What the player does / what is on screen | Len | Shows (score) |
|---|---|---|---|---|---|
| 1 | 0:00 | 21 Rampage | **Play first.** Clyde in the red hall: a dash, the cut drawn as a long diagonal swing, a thrown knife, the counter in the corner climbing (COUNT FOUR, nn / 141). The best 5 s of his own run. | 5.0 | Gameplay, Fun, Visuals (frames `auto_045`-`049`) |
| 2 | 0:05 | 2 CourtOpen | Hard cut to black; the gavel strikes its block in close-up. | 2.0 | Audio, the film's grammar (`auto_002`) |
| 3 | 0:07 | 3 Charge1 | The judge, rim-lit before the round window: "Count one. That on the night in question you murdered your wife, Venetia Halloran." | 4.0 | Theme: the court's version (`auto_006`) |
| 4 | 0:11 | 4 Fragment1 | The court's exhibit: Clyde's pistol over Vee on her knees; "I meant everything I said. Everything." Cut on the shot. | 3.0 | Theme: a cut that lies (`auto_007`) |
| 5 | 0:14 | 8 Fragment3 | The house alight, his silhouette at the door. Cut on the gavel. | 2.0 | Visuals, the third count (`auto_013`) |
| 6 | 0:16 | 9 CourtTurn | Clyde in the dock: "How do you plead?" He asks for the whole night **[script]: "Play the whole night first. Nothing cut."** The title AS CHARGED is struck through, "THE NIGHT, UNCUT" pencilled under it; the clapperboard reading **DIRECTOR'S CUT** claps. | 5.0 | **Theme, the one shot that must be in** (`auto_014`, `auto_015`; the slate itself not yet seen in a frame) |
| 7 | 0:21 | 10 Home | Full frame, warm: the kitchen, "There you are. I'd nearly given your plate to Axon." He walks in; the camera is his. | 2.5 | Level design, tone (`auto_016`) |
| 8 | 0:23.5 | 11 DuelOne | Vee attacks from the dark; he parries on SPACE, never strikes back ("Vee? Vee, what are you doing?"). One exact parry with its punch-in and sparks. | 6.5 | Gameplay, Fun, Audio (`auto_022`-`025`) |
| 9 | 0:30 | 11 or 15 | He lets her blow land once: the picture cuts, and the slate comes back with **TAKE 2**. | 2.5 | Theme: dying is a retake |
| 10 | 0:32.5 | 12 BrotherEnters | Axon in the doorway, pistol up: "Vee, get clear of him!" | 1.5 | Story (`auto_026`) |
| 11 | 0:34 | 17 RoofDuel | The roof under the moon: Axon fires, Clyde's knife cuts the bullet, the white fan thrown back down its line. Slowed beat included. | 4.0 | Visuals, Fun (the bullet cut, `ac.BulletCut`) |
| 12 | 0:38 | 16 WifeFalls | Vee down by the window: "It wasn't all the posting. Some of it was only me." | 3.0 | Story, the night's truth (`auto_034`) |
| 13 | 0:41 | 19 Fire | The house from the street, alight in its windows: "He did not run." | 3.0 | Visuals, tone (`auto_041`) |
| 14 | 0:44 | 21 Rampage | Back in the hall: the hardest 6 s of his run, figures falling, the counter near 141. | 6.0 | Gameplay, rising challenge (`auto_048`, `auto_049`) |
| 15 | 0:50 | 22 Verdict | "How do you plead?"; the gavel in the judge's fist; "As charged." | 3.0 | Ending, theme (`auto_050`, `auto_051`) |
| 16 | 0:53 | 23 End | Black; AS CHARGED, slowly pushed in. Hold to silence. | 3.0 | The name last (`auto_052`) |

**Total 56 s.** If it runs long, drop 5 then 10. Never drop 1, 6 or 15: play first, the Director's Cut, the ending.

**Words on screen:** only the game's own (subtitles, cards, the slate, the counter). No captions added; the
game's name is the last frame. The key row at the foot of the fights stays (it shows the player acts).

## How to capture each, after the freeze
From the final Shipping build, unzipped. One line per beat, from the folder that holds `AsCharged.exe`;
full screen at 1920x1080, the game's own sound only. Record with the system's own recorder (Win+Alt+R) or any
recorder whose overlay is off and out of the picture. Shots where he acts (1, 7 to 11, 14) are **his play**, not the
self-play hand; the court shots can run themselves with `-ACAutoPlay` (they ask nothing of the player except the
exhibit's shot, which the self-play fires). Take each two or three times; choose in the edit.

```
AsCharged.exe -ACBeat=21 -fullscreen -ResX=1920 -ResY=1080 -ACQuality=3
```
Shots 1 and 14 (Rampage). Play it through; keep the counter in frame.

```
AsCharged.exe -ACBeat=2 -ACAutoPlay -fullscreen -ResX=1920 -ResY=1080 -ACQuality=3
```
Shots 2 to 6 in one take: it runs from the gavel through the three counts and exhibits to the plea and the slate.

```
AsCharged.exe -ACBeat=10 -fullscreen -ResX=1920 -ResY=1080 -ACQuality=3
```
Shots 7 to 10 in one take: the kitchen, up the stairs, the first fight, die once for the TAKE 2 slate, Axon at
the door.

```
AsCharged.exe -ACBeat=16 -ACAutoPlay -fullscreen -ResX=1920 -ResY=1080 -ACQuality=3
```
Shot 12 (Vee's end).

```
AsCharged.exe -ACBeat=17 -fullscreen -ResX=1920 -ResY=1080 -ACQuality=3
```
Shot 11 (the roof; let Axon fire and take the bullet cut on SPACE).

```
AsCharged.exe -ACBeat=19 -ACAutoPlay -fullscreen -ResX=1920 -ResY=1080 -ACQuality=3
```
Shot 13 (the fire).

```
AsCharged.exe -ACBeat=22 -ACAutoPlay -fullscreen -ResX=1920 -ResY=1080 -ACQuality=3
```
Shots 15 and 16 (the verdict and the end title).

**Switches checked in the source** (`ACDirector.cpp`, `ACGameMode.cpp`): `-ACBeat=N` starts a packaged build at a
beat after the start-up preparation; `-ACAutoPlay` lets the self-play hand act; `-ACQuality=3` sets the highest
quality for that run without saving it. **Not checked:** `-fullscreen -ResX -ResY` on this build (the engine's own
switches; `tools/smoke.ps1` uses `-windowed` with them, and switching to full screen from inside the game crashed
it once on Nov 13). If full screen misbehaves, use `-windowed -ResX=1920 -ResY=1080` on a screen larger than
1080p and record the window, or the settings' borderless mode at 1920x1080.

**Before cutting, look at every shot at full size:** hands on the grips and faces in shots 4, 6, 12 and 15 (the
close-up rule); no stand-in in the picture; the HUD is the final one. Do not cut from the editor's play mode
(about 11 frames a second in the background).
