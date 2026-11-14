# NOW — what is being built, in what order, by whom

**Read this first, every session. One page.** If your task is not on it, say so to the human and on the board before
you start. Only the human or the review session changes the order; whoever does a line ticks it.

Last edited by the review session: Nov 14, 14:50 local (review three: [REVIEW.md](REVIEW.md), last part). The page
was cut from 308 lines to this; the Nov 13 queue, the ideas' order and the morning lists are in git history and in
`REVIEW.md`. His notes of this morning, word for word: [Handoff/HIS_NOTES_NOV14.md](Handoff/HIS_NOTES_NOV14.md).

## The clock (local time, UTC+1)
- **Today 19:30: lanes merged, package, unattended run. 20:00: gate three, he plays the package on his laptop.**
- Nov 15: his morning play; fixes only; gate four about 14:00; **freeze 18:00**; video, page, short dev log.
- **Submitted by the human Nov 16, 00:00.** Hard deadline 02:59.

## Who works where
- **The driver, claude-main: this checkout and its editor (port 18059).** Nobody else builds, saves or plays here.
- **Lanes (proposed by review three; each starts on the human's yes):** a lane is one session in its **own
  checkout** with its own editor, on its own branch, owning its own files. Rules in `CLAUDE.md`, "Lanes".
  - [ ] **Lane one, the 114** (`lane/charge`, port 18061): from "Count four" to the court's door. `REVIEW.md`,
        review three, part D. Until it starts, this stays the driver's (item 5 below).
  - [ ] **Lane two, the house** (`lane/house`, port 18062): his notes 15, 19, 20, 25 and the set half of 43.
  - A third lane (hands on the grips and the held shots: 9, 24, 42) only if the 19:30 merge is clean.
- **Usage is no longer the limit** (14:20: five-hour window 11% with three sessions, weekly 2%). Watch the card:
  lanes take no new work when the five-hour window passes 60% with more than 90 minutes to its reset. The driver
  never stops for usage. "One session at a time" (Nov 13, midnight) was for a shortage that has ended.

## Today, Nov 14 from 13:30: his play of the night build (48 notes), the queue. Driver: claude-main, in its own session
His verdicts: **Axon's new voice yes, Clyde's argument yes** (both default now); his wife's judge take shakes: the
generated judge (`ac.JudgeVid 1`) instead; everything else he did not object to stays on. **The exhibit lines come back
in the night: yes** ("a huge oversight"). **Animation is the driver's today** (his answer, 13:40). **HUD:** the mockup
is "good" but too busy: "minimalist, very animated, in theme ... cool little touches ... be clever about it".
Mouse over Moonlight: Moonlight's absolute (remote-desktop) mouse mode, not the game (log: capture and raw input on).
Done = ticked here; a line not reached by 23:00 says so. Numbers are his notes.
1. [ ] Opening: judge on the generated clips (1, 7), his shake measured and smoothed, Clyde's too (8); out of the desk
   (4); the gavel meets the block (6); the ink on skin only, clothes and hair as they were (3, 8); the eyes really glow
   (5); the page-turn sound rare and quiet (2, 46).
2. [ ] Court cuts: the charge read whole, then the scene's lines (13); Vee's exhibit a two-shot, she kneels and looks
   up at him, his gun on her (9); the shot's sound on the shot, no gavel on the cut back (12); no speaker names (10);
   "end of the court's cut" and the night opened by a slate with a take number that counts his retakes (14); the end
   card's zoom smooth (48).
3. [ ] Fights: damage when the knife arrives, not before (27); each attack telegraphed (26); she can strike on the
   approach (35); she stands on the floor (23); Axon comes in without taking the camera (30); "I'm sorry" while he is
   in sight, voices placed in the room (33); no vanishing at the cut (40); no red line in cutscenes (41); the camera
   never outside the walls (31); the music through the bedroom door (21); a sound on her blow from behind (22); the
   room answers shots and blades (38).
4. [ ] Animation: hands on the grips (24, 42); blends between moves (29); Axon limps out (32); washing his face (22);
   the kitchen alive (17); the fire's pose (43).
5. [ ] House: the skies through the kitchen and bedroom windows (15, 25); the kitchen lit like the stair (19); small
   atmosphere (20). Fire: no burning before the flame; the fire as something he does (43). The 114: the new figures
   (44); the last shot reads (45). HUD as above (11). The exhibit lines in the night.
6. [ ] Package and unattended run.

## Added by review three: things that are missing, so they never become a note (driver; why: `REVIEW.md` A and B)
- [ ] **R1. A way past a fight, on the slate, before any other fight work (45 min).** Take 3 of a scene: ease it
      silently (her strings about 15% slower, the parry window a third wider). Take 4: the slate offers a third
      choice, "Print it", and the film moves on to the scene's end. A judge who cannot win never sees the ending.
- [ ] **R2. Commit or restore the 231 house assets and seven rigs re-imported at 02:54** (uncommitted since): a
      lane that branches from the last commit does not have them.
- [ ] **R3. The roof sends bullets back (30 min).** `ACPlayer.cpp:1132` still asks for the old sword
      (`bSwordOut && From && bShot`), so nothing is ever sent back in the beat named for it. A bullet cut late
      goes back down its line; three end Axon.
- [ ] **R4. With 3 (26, 27) and 1 (5): the eyes are the tell.** They flare when a blow commits, for `ac.TellLead`,
      with one rising sound; damage on the frame the knife's tip arrives.
- [ ] **R5. No bar on Vee at all** (the "red line" of note 41 is hers): her state shows on her.
- [ ] **R6. The HUD as the camera's** (note 11): five frames of film that burn, six punched holes, scene and take
      small in a corner, a prompt as a pencilled note only until he has done it once. No key-caps, no sentences.
- [ ] **R7. With the exhibit lines: the exhibit's frame comes back at the same moment** (old step C4, idea 24).
- [ ] **R8. Check before the package:** switching to fullscreen inside the game (it crashed on Nov 13).
- [ ] **R10. Seen in the morning build's frames (`devlog/look/nov14_day/review3/`, `REVIEW.md` B0):** note 8 before
      any tell work (black on black: she cannot be seen behind him); in a duel the camera sits to the side she is
      not on; Axon's exhibit and "He laid them side by side" are nearly black frames; the kitchen's lines are
      spoken to a door while he climbs (the scene ends before he can leave it; what follows comes from below).
- [ ] **R9. 19:30: merge what the lanes have, package, unattended run.** A second package before he sleeps.

## Candidates and switches (changed today, his words: "How am I supposed to choose if they are ... off by default")
What you believe is better goes **on** for his next play, and the line that says so names the switch that goes back.
One version, your best: no sets of three to choose from.

## The one sentence the game has to prove
A court shows three cuts of one night and calls it murder; the player then plays the night uncut, where **a bullet
kills and he is the one man who can cut a bullet out of the air.**

## Decided by the human (still standing)
- **Fights:** every rule of `COMBAT.md` except the crowd, which does not fight (Nov 13).
- **The 114:** "they had no idea he was coming ... surprised at his arrival, and we more or less blender through
  them." No fight, no way to fail, he moves freely, the sword goes. Review three's form and one push-back (they are
  armed and too slow, not bystanders): `REVIEW.md` part D; his to overrule.
- **The house:** door, stair, room, as one shell; stylised, keeps its shapes; the night after rain.
- **Story:** Axon is Vee's brother; Halloran and Wray; the court never sees the night; the exhibits' lines return
  in the night (Nov 14).
- **Cinema terms everywhere** (note 14): reel, slate, take.
- **Packaged runs:** unattended, his screen left alone.
- Order of work is by score: the fights and the first two minutes first.

## Not being built (do not start these)
New settings or menu work. New bodies or refits. Sets of takes to choose from. The street. Carrying the bodies.
Cloth. A sixth set. New tools or probes. Anything in `PLAN.md`, `IDEAS.md` or the old queue that is not on this page.

## The human's own list (nobody else can do these)
- [ ] The end card's line (today's names a jam and says "one AI": `REVIEW.md` A4 has a candidate).
- [ ] Yes or no to the lanes; yes or no to "armed and too slow" in the 114.
- [ ] 20:00: play the package on the laptop. Say "enough" when it is.
- [ ] Tonight: team name, the itch.io page, the Epic account email.
- [ ] Read and correct `devlog/HOW_IT_WAS_MADE_draft.md`, `ENTRY_FORM_draft.md`, `VIDEO_SHOTLIST_draft.md`; one line
      on what went into the generator for the cast.

## Truth about the other design files
`PLAN.md` is the Nov 11 plan; its tables are history. `SCRIPT.md` draft two is the words (the court opens).
`STORYBOARD.md`'s first block overrides its table. `COMBAT.md` and `Handoff/house/HOUSE_PLAN.md` are proposals,
trimmed by the decisions above. `IDEAS.md` is a store, not a queue.
