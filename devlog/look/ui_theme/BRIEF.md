# The Workprint: build brief for the driver

His yes, Nov 14, about 21:10: "Good ideas, go for it, just make sure there all nice and smoothly and creatively
animted too!, no stiff text or still images UI". The reference is `workprint.html` in this folder: every timing
below is in its CSS, play it before building.

**Rule zero (his words above): nothing on screen is ever still, and nothing pops or plain-fades.** Every element
has an entrance, an idle and an exit, in the motion of the hand that made it.

Switch: `ac.Workprint` (default 1; 0 gives the HUD as it was). All timing on real time (`RealNow`), so it runs
through hit-stop and pause.

## The three motions

| Hand | Entrance | Idle | Exit |
|---|---|---|---|
| **Court** (Carved, Typed, red) | Typed: one character at a time, 28 a second, each struck a frame too dark and 1 px off its line, then settled. Stamped: scale 2.6 to 1 in 0.11 s ease-in, the picture shakes 7 px and settles in 0.22 s | A block caret at the line's end, 2 a second, while the line is live. A stamp's ink spreads: 1.5% larger over its life | The line is pulled up through the platen: slides up one line in 0.12 s, clipped. A stamp is only ever crossed out by the pencil |
| **Pencil** (marker face, wax yellow `f2c230`, wax white `f6f2e6`) | Drawn on: a stroke runs along its path at about 2,500 px a second (0.07 s at least); words left to right, 0.045 s a letter | Boils: three variants cycled 8 a second (offset up to 0.8 px, turn 0.35 degrees, a ragged edge) | Rubbed out: smeared 46 px sideways, skewed, blurred, 0.35 s ease-in. Or struck through and rewritten |
| **Film** (the strip, burns, splices) | The strip threads in from the left edge, 0.3 s ease-out, perforations advancing | Gate weave: the whole HUD layer drifts half a pixel, smooth noise, about 3 a second. On the last frame of health, that frame flutters 12 a second | Unthreads to the left 2.5 s after the last change |

## The pieces, in build order (stop wherever the time runs out)

1. **Pencil hand (2 h).** `Hand` face in `AACHUD::TypeAt` (the font is staged: `Content/Fonts/PermanentMarker-Regular.ttf`).
   Scene and take top right ("sc 2  tk 3"), drawn on at each scene's start. The key row becomes one pencilled note
   per verb, shown only until he has done that verb once; then a tick is drawn (0.16 s) and the note rubbed out,
   for good. Replaces `Keys` and `Keycap` in play.
2. **The parry cut (1 h).** On an exact parry, in place of "EXACT" and the millisecond line: a wax-white slash
   along the blade's line through the bullet, drawn in 0.07 s, held 0.6 s boiling, cut (not faded); the picture
   jumps: up 46 px, down 18 px at 1.7 brightness, home, three steps in 0.3 s; a pale tape band across the frame for
   0.17 s. One sound: a splicer's chop. A late or early parry: a short pencilled stroke that misses, no words.
3. **Death as a spoiled take (3 h; time-box, fallback: NG and the take rewrite only, keep the red flash).** The frame
   holds; "NG" drawn on (0.3 s); a hole burns from where he was hit: white core, yellow, orange, brown rim with a
   noisy edge, growing ease-in to the full frame in 0.95 s; white for 0.25 s; black. On black: "sc 2 tk 3", the 3
   struck (0.14 s), the next number written (0.2 s). After the third death the slate's "print it" is the pencil's too.
4. **The handover (2 h).** At "end of the court's cut": the court's last line typed; "AS CHARGED" stamped on the
   picture; a beat; the pencil crosses it out (two strokes, 0.12 s each, 0.25 s apart) and writes "the night, uncut"
   (0.6 s); cut to the slate. Same lockup on the title: the carved name, then a caret and "director's cut" by hand.
5. **The strip (2 h; much of it exists).** Six perforations along the top edge are the rounds, lit; a shot blows
   one out (white flash to dark, 0.25 s); reload advances the strip six perforations to the left with a small
   overshoot (0.4 s). A hit burns a frame (white, orange glow, brown, hollow, 0.7 s) and a burn blooms from that
   corner of the picture (0.5 s ease-out). The reticle: a dot that springs open into a cue-mark ring on a target
   (0.18 s) and kicks out 1.4 times on a shot (0.12 s).

Then, only if there is time: the fighters' bars as a pencil stroke rubbed out from the right; the pause as a held
frame with the frame line showing; court subtitles typed.

## How, in this HUD
- Draw-on of words: the shaped text clipped by a growing rectangle (canvas clip, or draw glyph by glyph).
- Strokes: `Quad` strips along a quadratic curve, the width jittered a little per segment, round ends.
- Boil: start with three offsets and turns; the ragged edge is a second pass if the first reads too clean.
- The gate burn: a canvas tile with a material (radial distance plus noise against a growing threshold), not rectangles.
- Sounds, one per mark (generated, cents): key clack, stamp thud, wax squeak, splicer chop, perforation pop, burn sizzle.

## Done means
Each piece framed as a **sequence** from the player's camera (motion is judged on sequences, not a still), then in
the package. "Built, not played" until he has played it. No brand name anywhere on screen; "NG" and "tk" are trade
shorthand.
