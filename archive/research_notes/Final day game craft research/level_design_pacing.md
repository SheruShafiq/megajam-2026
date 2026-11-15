# Level design, pacing, onboarding, progression and difficulty for a 5 to 10 minute narrative action game

Method note: about 20 searches and fetches. Primary sources reached: The Level Design Book (book.leveldesignbook.com, fetched directly), Game Developer articles, and World of Level Design. Two Game Maker's Toolkit transcripts (amara.org) returned HTTP 403, so GMTK claims below come from search-result summaries and are marked secondary. Every "Inferences" line is my own application or estimate, not a sourced fact. Metres are converted from Unreal units (1 uu = 1 cm). I did not read the project's code beyond a count grep, so nothing below claims what the game already does.

## 1. Onboarding without text (teach a verb in 30 seconds; parry and timing)

### Takeaway
Teach in the order safe demonstration, forced use (a gate the player cannot pass without the verb), then a test under pressure, and give help only on demand (idle or stuck timer). Nintendo-style "introduce, develop, twist, conclude" and the Level Design Book's "teach, test, twist" are the same escalation.

### Cited Findings
- Five invisible-tutorial methods: affordances; skill gates (forced use); demonstrative (safe first use: show the mechanic from a safe distance first); trial and error (keep failure cheap, remove misleading elements); context-sensitive help (Hollow Knight shows a hint only after about 5 seconds stuck at a gate). The article says to combine them. — [Game Developer, Methods of creating invisible tutorials](https://www.gamedeveloper.com/design/methods-of-creating-invisible-tutorials)
- Skill-gate examples: Super Mario Bros 1-1 puts a Goomba in the path until the player jumps; Celeste's prologue freezes time until the player dashes. Strip the encounter to essentials so nothing misleads. Same source.
- Demonstration examples: Half-Life 2's barnacle eats a crow before the player meets one. In 3D, use contrast in colour, light, shape or movement to direct attention to the demonstration. Same source.
- Teach / test / twist: Teach introduces; Test checks the player can repeat it with prompting; Twist changes the context with less prompting. Twists should be spaced out, not right after the test; Portal's "fling" progresses this way. — [The Level Design Book, Pacing](https://book.leveldesignbook.com/process/preproduction/pacing)
- Four-part Nintendo model (introduction, development, twist, resolution) is attributed to Hayashida drawing on kishotenketsu; first practised on Mario Galaxy, applied more consistently from 3D Land. Secondary coverage of interviews and a video essay, not design documents. — [MCV, Nintendo's level design secrets in four steps](https://www.mcvuk.com/development/video-nintendo-level-design-secrets-in-four-steps)
- Sekiro: a missed deflect turns seamlessly into a guard, so failure is softer than a full miss; enemy moves are telegraphed with a specific counter each; deflect builds posture damage on the enemy. Early overt tutorial windows stress the parry, though one reviewer felt it undersells timing (press slightly early; the window is more forgiving than shown). Low to medium quality sources. — [Super Jump Magazine](https://www.superjumpmagazine.com/the-art-and-science-of-sekiros-combat/); [Game Revolution](https://www.gamerevolution.com/features/516043-sekiro-dark-souls-difficult-satisfying-parry)
- One guide advises practising a deflect rhythm in a safe area with no attacks before facing a hard enemy. Low quality source, same Sekiro results as above.

### Inferences
- Parry (the knife duel): estimate recipe, about 90 seconds in total.
  1. Demonstrate (safe first use, 10 s): the sister throws one slow, unmistakable swing at the empty air or at a prop (a hanging pan, a lamp) in the player's view, with a distinct sound and a light flash on the blade. The player watches the tell before it is aimed at him.
  2. Forced use (gate): she walks toward him and the only route to the door is through her swing; a swing with a wide window (0.5 s telegraph, 0.35 s window; estimate) that he cannot dodge past. A miss costs a small, harmless stumble, not death, for the first two swings.
  3. Test: three swings at varied rhythm (fast, slow, double), the window narrowing to the real value. Death only after the test starts.
  4. Twist: the brother's gun (bullet cutting) reuses the same input and sound language with a new threat; then the hall, where the verb is powerful and cannot fail.
- A parry whose miss falls back to a block (Sekiro style) keeps first-time failure cheap, which matters for a 10 minute game with a three-death skip.
- A context hint (a one-line prompt after 8 to 10 seconds with no successful parry, or after the first death) beats a permanent on-screen prompt. Cost: 1 to 2 hours if the retake slate can carry a line. Lifts Gameplay and Fun.
- Show the verb's name in the game's own diegetic language only once (the retake slate is a ready-made place for a one-line cue: "Meet the blade on its edge"); this also serves the theme.
- "Keys known within 30 seconds": show each key as a prompt only at the moment of first use, never in a block at the start.

### Gaps
- No primary Naughty Dog, FromSoftware or Nintendo design documents found; GMTK transcripts were blocked (403), so the exact four-step wording is secondary.
- No sourced timing numbers for telegraph or parry windows in acclaimed games; the figures above are estimates to be tuned by the human with console variables.

## 2. Guiding the player (light, colour, motion, sound, lines, framing, landmarks, gating) in a dark house

### Takeaway
Use contrast, a visible goal (weenie), leading lines, framing openings and gates; mark interactables with light and colour already in the world, not UI markers.

### Cited Findings
- Landmarks ("weenies") are distant objects visible from many places that orient the player; the idea comes from theme-park design and is placed to draw the eye and shape play. Leading lines (roads, pipes, cables) pull the eye. Openings such as doors and archways often read as refuge and frame key areas. — [Level design pipeline deck (slideshare)](https://www.slideshare.net/slideshow/dshaverinvisibleintuitiondirectorscutpptx/258716962); [Game Developer, Last of Us II trailer level study](https://www.gamedeveloper.com/design/level-design-study-the-last-of-us-part-ii-gameplay-trailer-level) (fan and professional analysis, not studio documentation)
- Colour conventions: Last of Us and Uncharted use yellow for important elements, Mirror's Edge uses red; characters point at distant landmarks. — GMTK transcript summary, secondary: [search result](https://amara.org/subtitles/xwcncEJkgSYU/en/2/download/Why%20Nathan%20Drake%20Doesnt%20Need%20a%20Compass%20%20Game%20Makers%20Toolkit.en.vtt) (403 on fetch)
- Corridor flow control: downward slopes, one-way drops and bright light speed the player up; side alcoves and spotty lighting slow them down. Single-player arenas usually need gating to keep players from leaving early. — [The Level Design Book, Typology](https://book.leveldesignbook.com/process/layout/typology)
- Affordances: Rain World reads red as danger and green as safety; follow "form follows function". — [Game Developer, invisible tutorials](https://www.gamedeveloper.com/design/methods-of-creating-invisible-tutorials)

### Inferences
- Dark house, concrete rules (estimates):
  - One warm light per decision. The only warm pool in a dark room marks the next thing to do (the kitchen pendant over the table, a lamp on the landing). Light the goal about 3 to 4 stops above its surroundings; the film's exposure is for mid grey 5, so a glow at 1 to 4 is invisible (project fact from CLAUDE.md).
  - Weenie per space: a lit window or an open door at the end of each walk, visible from the first step. In the street: a lit window of the house at the far end, visible from the start, 40 to 60 m away, growing as he walks.
  - Interactables: a faint rim or moving light (steam from the pot, a swinging lamp, a flickering bulb, a spill of light under a door, wet reflections) rather than icons. Show the prompt only inside about 2 m.
  - Sound as a guide: a sound source at the goal (the radio, the sizzle, rain on a window), loudest in the right direction; a stinger when a gate opens.
  - Gating: a door that will not open until the beat is done (stair blocked by a conversation, a locked door, rain-heavy cloudy gap), with a character blocking or beckoning; cheaper than invisible walls and diegetic.
  - Framing: put the goal inside a doorframe at the end of the sightline; doors in the player's camera path should be lit from the far side.
- Cost: 30 to 90 minutes per room for lights and one weenie; lifts Level design, Visuals, Gameplay.

### Gaps
- No sourced numbers for the brightness ratio or distance of landmarks; those are estimates. No fetched primary material from Naughty Dog on guidance.

## 3. Space metrics for third person, duel and crowd arenas

### Takeaway
Real-world sizes feel cramped in third person because the camera sits behind and above; start from engine defaults and enlarge until the camera is never forced inside geometry. Duels need an open floor with one centre of interest; crowds need lanes, cover and gated edges.

### Cited Findings
- Unreal reference (centimetres): player capsule 60 x 176, eye height 152; door 110 x 220; minimum hall width 150; interior wall 20 x 300; stair step 15 high x 25 deep; stair slope 30 to 35 degrees; landings every 12 to 16 steps; "minimum hallway width should be at least double the player width". — [The Level Design Book, Metrics](https://book.leveldesignbook.com/process/blockout/metrics)
- US real life: door 36 x 80 in (0.91 x 2.03 m), hall 48 in (1.22 m): the page shows the engine values are bigger than reality. Same source.
- Another source: doorway 110 to 140 uu wide x 210 to 230 uu high, plus 10 to 20 uu for a frame; wall height 300 to 400 uu; real-world dimensions "can feel small in-game", adjust until it feels right (no number given). — [World of Level Design, scale and proportions](https://worldofleveldesign.com/categories/ue5/guide-to-scale-dimensions-proportions.php)
- A designer reports a 5-unit-wide hall felt too constricting for the third-person camera and settled on a 12-unit hall as a starting point (grid units unspecified). — [Level design metrics blog](https://coreydelorenzo.squarespace.com/designblog/2019/6/22/level-design-metrics) (search snippet; the unit is unknown)
- Many third-person action games raise field of view when sprinting. — [The Level Design Book, Metrics](https://book.leveldesignbook.com/process/blockout/metrics)
- Team Fortress 2 range bands: close 256 units or less, medium 1024, long 2048; walls mostly 128 or 256 units; drop without damage 256 units. Same source (units are about 1.9 cm in that engine; use only as ratios).
- Arena typology: "combat bowl" (small area with full cover in the middle yields circling flow); arena or POI (open area, several circulation lanes, cover in the middle, gating); corridor and switchback. — [The Level Design Book, Typology](https://book.leveldesignbook.com/process/layout/typology)

### Inferences
- Third-person scale recipe (estimates, to verify by camera test): scale real interiors by 1.3 to 1.5 in plan: corridor 2.0 to 2.5 m clear, door 1.1 to 1.4 m wide x 2.3 to 2.5 m high, ceiling 3.0 to 3.5 m, kitchen 5 x 6 m or more, stair 1.4 m wide with a landing at least 1.5 m deep. With a boom of about 2.5 to 3 m, a room under 4 m across makes the camera collide.
- Cheat for cramped rooms without rebuilding: a lower camera and shorter boom in interior volumes, a wider FOV (add 5 to 10 degrees), push walls out 0.5 to 1 m, remove the ceiling from shots, and let furniture be 80 percent scale so the floor reads larger. Cost: 1 to 3 hours per room (changing wall positions in the script); lifts Level design and Gameplay.
- Knife duel (one on one, parry only): arena about 6 to 8 m across (a duel at melee range 1.5 to 2.5 m needs room to retreat 3 to 4 m each way), an unobstructed circle, one hero prop at the edge, and light centred on the floor so both fighters are lit; no furniture inside the circle. Roof gun duel: a long strip 12 to 18 m with a few low cover pieces, and the player cuts bullets, so sightlines matter more than cover.
- Crowd hall: bowl with 2 to 4 central pillars or tables (circling), 3 entry lanes, an outer ring wide enough (3 m or more) to retreat; enemies enter in waves of 3 to 5 so the player is never surrounded by more than 3 at once; vertical stairs or a balcony for a sniper-like landmark. In a cannot-fail vent, spacing matters less than rhythm: give clear telegraphs and audio cues.
- Door and corridor rules: any route the camera must follow gets 2 m or more of width, with a 90-degree turn needing a 3 m landing.

### Gaps
- No sourced figure for a general "third-person scale-up factor". The 1.3 to 1.5 range is my estimate, and the World of Level Design page gives none.
- No sourced room-size or camera-clearance numbers for a duel.

## 4. Pacing: intensity curves, beats, rest, set pieces, first two minutes, endings, peak-end

### Takeaway
Alternate intensity with rest, open slow, put the best set piece late but do not make the finale the hardest thing, and end on the strongest emotional beat because players remember peak and end.

### Cited Findings
- Pacing is a planned order and rhythm of beats; techniques: pulse, accent, rest, motif, variation, syncopation; set pieces are expensive, scripted and close to the core goal; plan at least one. Start slow and quiet; alternate highs and lows; avoid a maximum-intensity finale (Dark Souls, Portal and Half-Life 2 endings keep stress low); intensity is closer to suspense and stakes than difficulty (a sad scene can be high intensity). — [The Level Design Book, Pacing](https://book.leveldesignbook.com/process/preproduction/pacing)
- Pacing = ratio of intensity to rest. "Eleven becomes the new five" if everything is at maximum; to make a spike register, rest first (5 to 11 registers, 10 to 11 barely). Ramps usually start low and rise. Rest can keep threat but remove motion (Fury Road examples). — [Game Developer, Trinity part 6: intensity ramps](https://www.gamedeveloper.com/design/trinity-part-6-intensity-ramps)
- Jesse Schell's interest curve and Mike Lopez's Intensity & Pacing Plan (set targets for each event) are the standard planning tools. — [Game Developer, Gameplay fundamentals revisited part 2](https://www.gamedeveloper.com/design/gameplay-fundamentals-revisited-part-2-building-a-pacing-structure) (search snippet)
- Peak-end: a CHI 2016 study reordering identical events found recollection of challenge was strongly peak-end shaped; effect on fun and enjoyment varied by game. — [Gutwin et al., CHI 2016](https://www.cs.mcgill.ca/~jeromew/data/COMP766/CHI2016/p5608-gutwin.pdf)
- A practitioner's advice: build the highest honest emotional peak and treat the rule as a heuristic. — [Yu-kai Chou](https://yukaichou.com/behavioral-analysis/peak-end-rule-kahneman-experience-design/)

### Inferences
- Beat chart for about 9 minutes (estimate; intensity 1 to 10): court 2 (watch, three short presses), street 2 to 3 (a first rest, one choice, a lit window weenie), kitchen 3 (talk, one touch), stair 4 (a threat sound), bedroom knife duel 7 (the first test), a 20 to 30 second rest after the duel, the brother 8, roof gun duel 9, hall vent 6 (release, power fantasy, the cannot-fail hall is a rest-with-spectacle), the fire 5 rising to emotional 10 (hold the key), end card quiet. The hall is deliberately lower in difficulty and high in intensity.
- Place the best moment (the hall or the bullet-return) after the second hardest test, never before. A strong ending is the hold-the-key beat: slow, quiet, player-driven, tied to the court's verdict.
- First two minutes: play within 5 seconds, a goal visible, one verb used. The court's few presses are the verb teaching; end on the first walkable space.
- Walk length: estimate 20 to 40 seconds of walk without an event before boredom in a story game; break longer walks with one new thing every 15 to 20 s (a sound, a light change, a line, a touchable). Cost: 1 hour per walk.
- Rest beats after fights: 15 to 30 s of quiet with a line, a breath animation, and the slate fading.

### Gaps
- No sourced timing for the length of a walk before boredom; estimate only.
- No peak-end study on narrative action games specifically.

## 5. Environmental storytelling (aftermath, micro-stories, the same room twice)

### Takeaway
Props and traces tell what happened; the same room shown in the court's cut and in the night is the project's best chance to make theme and level design one thing.

### Cited Findings
- Environmental storytelling is micro-narrative vignettes (optional, self-contained set dressing); props can also hint at puzzles. — [GMTK transcript summary](https://amara.org/subtitles/Lv64YfjMFhOC/en/1/download/How%20Level%20Design%20Can%20Tell%20a%20Story%20%20Game%20Makers%20Toolkit.en.txt) (403 on fetch; from search snippet, secondary)
- A GDC lecture description: techniques include props, scripted events, texturing, lighting and scene composition to give spaces implied history and invite the player to piece together events. — [GDC Vault listing](https://www.gdcvault.com/play/1012647/contactUs) (snippet)
- Props such as worn books, broken weapons and faded signs are chosen to convey narrative. — [Game Design Skills](https://gamedesignskills.com/game-design/environmental-storytelling/) (low-authority guide)

### Inferences
- The two-versions device (estimate recipes): the court's exhibit shows the kitchen with one wrong object (the knife on the table, a cleared table); the player's night shows the true state (a half-made meal, two cups, the knife in use). The player spots the difference (a "spot the lie" glance that costs nothing) and the court's verdict reads as wrong. Cost: 1 to 2 hours (a few props toggled by beat); lifts Theme and Level design.
- Aftermath rule: show one fight's consequence in the next room (a chair knocked over, a smear, a cracked mirror); blood brief and not left behind (project rule). Three props per room, each answering a question.
- Rain-after-night traces: wet footprints on the floor leading to the door, dripping coat, a mud print that appears at the court as well.
- Optional looks: a family photo, a letter on the landing; 5 to 10 s each, one per room, a one-line caption in the judge's register, rewarding the curious without blocking.

### Gaps
- No primary article on the "same space, two versions" technique specifically; the two-versions idea comes from the theme, not a source.

## 6. Progression in ten minutes (escalation, mixing, exam, power reversal, difficulty, checkpoints)

### Takeaway
Teach one verb per fight, mix at the final exam, and flip the rules for the climax (the vent). Keep failure cheap, and any difficulty adaptation honest and bounded.

### Cited Findings
- Teach/test/twist across several chambers: Portal; twists spaced from the test. — [The Level Design Book, Pacing](https://book.leveldesignbook.com/process/preproduction/pacing)
- Resident Evil 4 reportedly adjusts difficulty by a hidden performance rank (enemy aggression and drops shift), and eases after repeated failure; Capcom never confirmed; evidence is anecdotal plus footage; commentators say visibility would undercut achievement. — [Engadget](https://www.engadget.com/2015-06-03-resident-evil-4-difficulty.html); [GMTK video transcript (search result)](https://amara.org/subtitles/3wSkYr9aPpPY/en-gb/1/download/What%20Capcom%20Didnt%20Tell%20You%20About%20Resident%20Evil%204%20%20Game%20Mechanics%20Explained.en-gb.vtt) (secondary and fan sources; exact values unverified)
- Trial and error is acceptable if failure is cheap (nearby checkpoints, fast respawn) and the cause of failure is clear. — [Game Developer, invisible tutorials](https://www.gamedeveloper.com/design/methods-of-creating-invisible-tutorials)

### Inferences
- Escalation across the three encounters: knife duel = learn parry on one attacker (single verb, melee); roof = same input on projectiles (new timing, ranged), plus return; hall = all verbs, many enemies, but cannot fail (power reversal: the player who parried now sweeps). Exam moment: a short sequence in the roof fight that asks for a parry and a bullet cut back-to-back.
- Honest dynamic difficulty (estimate): widen the parry window by 10 to 20 ms per death (cap at 3 deaths, 60 ms), shorten the enemy's combo by one move after two deaths, never hidden from the slate, and the slate says "take 3: the blade is slower". The existing skip offer after three deaths is itself a good honest assist. Cost: 2 to 4 hours; lifts Fun and Gameplay.
- Retry friction: a retake restarts at the start of the fight's own beat, within 3 s (fade 0.5 s, slate 1 to 1.5 s, in his hands by 3 s). Keep the death slate fast; do not replay unskippable lines (skip a line on a press).
- Reward the exact parry (a time-slow of 0.1 to 0.15 s and a distinct sound) so skill reads in the sound.

### Gaps
- No primary developer source for retry timing; numbers above are estimates.
- RE4's system is unconfirmed by Capcom; do not cite as fact.

## 7. Player agency in a linear game and in walking sections

### Takeaway
Give the walk small verbs the player paces: look, touch, choose a route among two, pick a pace. "Press on time" alone is not gameplay.

### Cited Findings
- Alternate highs and lows; downtime and rewards reset the player. — [The Level Design Book, Pacing](https://book.leveldesignbook.com/process/preproduction/pacing)
- Side areas and alcoves slow players; alternate paths in a corridor typology. — [The Level Design Book, Typology](https://book.leveldesignbook.com/process/layout/typology)

### Inferences
- Walking-section menu (all estimates, 15 to 90 minutes each): a hold-to-listen at a door (a muffled conversation, 3 s), an object to lift and put down (a cup, a letter) that changes a line later, a run/walk speed that changes the audio and breathing, a lamp to switch on (light as reward and guide), a window to wipe, a pot to stir with a held key (the same hold-key verb as the finale, so the finale is a payoff), a choice between two doors that both lead to the stair (a short side room with a prop), a cold-hand shake that lowers the music. The hold-key finale is stronger if the player has held a key four times before.
- Replay reason (jam scale): a second ending line variant, a hidden prop count, or a "retake with the court's version" toggle. Cost: 1 to 3 hours. Lifts Ambition and Fun.

### Gaps
- No sourced study of how many interactables a short narrative game needs.

## 8. Blockout to finish: what to check in playtests

### Takeaway
Watch where players look, get lost and stop; fix confusion first; run short checks per beat.

### Cited Findings
- Confusion about what to do is a likely pacing problem; use beat sheets, flowcharts and intensity graphs to review. — [The Level Design Book, Pacing](https://book.leveldesignbook.com/process/preproduction/pacing)
- Polish where every player touches: the opening, the moment-to-moment feel. — [bugnet.io jam planning guide](https://bugnet.io/blog/how-to-plan-a-game-jam-project-you-can-finish) (low authority)

### Inferences
- Checklist (estimate, 15 minutes per scene): (1) Where is the camera looking at second 3, 10, 20 of each space? (2) Is the goal on screen or audible within 5 s? (3) Does any door or turn stop the camera? (4) Can he stand still for 10 s without something changing? (5) Is any verb used without a first safe demonstration? (6) Is the first death survivable and clear? (7) What does each prop say? (8) Which beat has the lowest intensity for the longest, and is it on purpose? Run it with a silent screen recording and a watcher's note of every hesitation over 3 s.
- Because "built, not played" is the project's rule, ask the human to play the first 2 minutes cold and say aloud what he thinks the goal is.

### Gaps
- No source found with a professional playtest checklist of fixed items; the list is mine.

## 9. How short games and jam entries structure a complete arc

### Takeaway
Completeness beats ambition; polish the opening, the verb and the ending; reduce judge friction.

### Cited Findings
- Epic MegaJam postmortem lesson: a complete game with imperfections beats an incomplete one. — [Game Developer, How to make a game in one week, Epic MegaJam learnings](https://www.gamedeveloper.com/design/how-to-make-a-game-in-one-week-epic-megajam-learnings)
- Jam advice: polish at the end and avoid late code changes; judges play dozens of games, so friction matters; no rigorous study of winners found; one claimed 800-entry analysis could not be verified. — [bugnet.io](https://bugnet.io/blog/how-to-plan-a-game-jam-project-you-can-finish); [Game Developer, Scoping down in a game jam](https://www.gamedeveloper.com/design/a-successful-scoping-down-controlling-expectations-in-a-game-jam)
- Plan at least one set piece, scoped to what can be finished; a set piece with three outcomes triples the cost. — [The Level Design Book, Pacing](https://book.leveldesignbook.com/process/preproduction/pacing)

### Inferences
- With one day left: spend on the first two minutes, the knife duel's teach/test, and the ending hold; do not widen. Ranking by score per hour (estimate): (1) a verb demonstration plus a gated first parry (2 to 3 h; Gameplay, Fun); (2) light and sound weenie per space (1 to 3 h; Level design, Visuals, Audio); (3) the two-versions kitchen props (1 to 2 h; Theme); (4) walk micro-verbs, two to three per walk (1 to 3 h; Fun, Gameplay); (5) bounded honest assist on retakes (2 to 4 h; Fun); (6) camera relief in interiors (1 to 3 h; Level design).
- Theme line: "Director's Cut" shows in the court's wrong version against the played night; the retake slate with take numbers is already the theme in the interface.

### Gaps
- No verified winner statistics for this jam. The MegaJam winners' judging notes say judging is subjective.

## Notes for the writer
- All numbers in Inferences are estimates for tuning. The fetched metrics (Unreal 60 x 176 capsule, 110 x 220 door, 150 hall minimum) are the only hard figures.
- Not verified: anything attributed to GMTK beyond search-snippet summaries; Sekiro design claims from lower-quality sites.

---

# PASS 2 (deeper pass, added after the coordinator's request; everything above is kept)

Method note for pass 2: about 45 more fetches and searches. Read in full (fetched, not snippets): The Level Design Book pages for metrics, blockout, wayfinding, typology, gates, flow, circulation, prospect-refuge, composition, cover, combat, encounter, modular kits, doors, playtesting, darkness lighting, storytelling. Also Game Developer pieces on arena entry, combat layout and difficulty, Skyrim modular kits, the 2017 and 2018 Level Design Workshop previews, checkpoint design, avatar guidance, and Tacoma. Still blocked or thin: the GMTK transcripts (403); the original interview with the Mario director (the page returned only a headline); the deck by David Shaver (slideshare showed only 100 of 218 slides); no GDC Vault video was reachable. Corrections to pass 1 are flagged "CORRECTION".

The real build, read read-only from `AsCharged/Scripts/make_sets.py`, `Handoff/house/make_house.py`, `Handoff/house/HOUSE_PLAN.md`, `Handoff/house/INSTALL.md` and `AsCharged/Source/AsCharged/ACTuning.cpp`, is used as the yardstick in section 10. Nothing in the game was run.

## 10. The level as built, set against sourced metrics

### Takeaway
The house is already built big enough for the third-person camera (bedroom 13 x 9 m, kitchen 8.6 x 6.2 m, ceilings 3.4 m, doors 1.4 x 2.4 m). The weak spots are the 1.6 m stair-and-hall run against a 1.9 m camera arm, a 3.2 x 2.6 m landing, and walking links that have little to do. The pass-1 duel-arena estimate of 6 to 8 m was too small: the real fight room is 13 x 9 m.

### Cited Findings
- Real dimensions found in the project files (these are facts about the build, not web sources):
  - Bedroom (the knife duel): 13.0 x 9.0 m (`BHX, BHY = 650, 450` half-sizes in `make_sets.py` line 961; house build `BX0..BX1 = 340..1640`, `BY0..BY1 = -170..730`, floor at 3.70 m, top at 7.10 m in `make_house.py` line 637). Ceiling 3.4 m in the house (the fallback `room("Bedroom")` is 3.0 m).
  - Kitchen: 8.6 x 6.2 m (`room("Kitchen", KIT, 860, 620, 290...)` line 850; the house version keeps the inside size, ceiling 3.4 m).
  - Doors: 140 wide x 240 high (`DOOR_W, DOOR_H = 140.0, 240.0`, `make_house.py` line 649); the fallback kitchen door is 96 x 216. Walls 20 cm thick.
  - Stair: 20 risers of 18.5 cm, going 27 cm (slope about 34 degrees), flight 1.6 m wide (x 160 to 320), landing 3.2 x 2.6 m at z 3.70 (`make_house.py` header and lines 835 to 836). Hall about 1.6 m wide by the stair (`HOUSE_PLAN.md`: "hall is 1.6 m wide by the stair", planned minimum 1.5 m).
  - Other sets: court 18 x 14 x 7.6 m, rehearsal 22 x 22 x 4.2 m, dream hall (the brawl) 56 x 36 x 9 m, exhibit room 14 x 10 x 3.6 m (`make_sets.py` lines 543 to 1346). I did not find the roof's or the street's size in the places I was allowed to search.
  - Camera: arm 190 cm behind, side 62, lift 20, lens 68 (`ac.CamArm` default 190 in `ACTuning.cpp`; its note says it was 335 before); a separate shorter arm with the gun up (`ac.AimArm`); the arm now stops at walls (since Nov 12), with a probe radius cvar; story shots lift walls. `INSTALL.md` tags `*_S, *_N, *_E, *_W, *_Lid` pieces `Cutaway`.
- Sourced yardsticks: Unreal door 110 x 220, minimum hall 150, "at least double the player width", wall 300, step 15 x 25, stair 30 to 35 degrees, landings every 12 to 16 steps, capsule 60 x 176 — [The Level Design Book, Metrics](https://book.leveldesignbook.com/process/blockout/metrics). Walls 150 to 200 percent of the figure's height, entries and halls at least twice the figure's width, and "too big or too small" is the most common blockout problem — [The Level Design Book, Blockout](https://book.leveldesignbook.com/process/blockout). Doorways 110 to 140 wide, 210 to 230 high, wall 300 to 400 — [World of Level Design](https://worldofleveldesign.com/categories/ue5/guide-to-scale-dimensions-proportions.php). Minimum traversable width two character widths; slopes 30 to 45 degrees look better than AI's 60 limit — [Game Developer, Skyrim's modular approach](https://www.gamedeveloper.com/design/skyrim-s-modular-approach-to-level-design).

### Inferences
- Door 140 x 240 is the top of the 110 to 140 x 210 to 230 range: fine for a camera that follows him through (verdict: keep).
- Ceiling 3.4 m is above the 300 to 400 wall range's low end and good for the lens; the court (7.6 m) and the dream hall (9 m) are very large, so the jump from hall to court is a real compression and release (section 14).
- Stair: rise 18.5 cm is above the 15 cm reference, but the slope (34 degrees) is inside 30 to 35. One flight of 20 steps exceeds the book's 12 to 16 steps per landing; it is a straight climb with the camera behind him, so it works as a slow, claustrophobic beat. If it feels long, speed him 10 to 15 percent on the stair rather than rebuild.
- Hall and stair 1.6 m wide: above the 1.5 m minimum and 1.2 m double-width rule, but narrower than the camera's 1.9 m arm plus 0.62 m side offset. The arm will shorten there. That is the cheap compression beat (section 14), not necessarily a bug. Cost to check: 15 minutes with `ac.CamArm`.
- Landing 3.2 x 2.6 m: small for the "Axon at the door" moment (the camera must see him, the door and the brother). Estimate: lower the camera and shorten the arm in a volume, or open the landing's north side visually; larger rebuild only if play shows a problem.
- Bedroom 13 x 9: more than enough for a duel; the issue is not size but emptiness and sightline clutter. Arena-design rules (section 12) say keep the centre clear and put furniture at the edges and at one cover point.

### Gaps
- The roof's and street's dimensions were not in the files I was allowed to read; section 17 gives sourced rules to check them against.
- I could not view the built frames; "built, not played" applies to all comments about feel.

## 11. Onboarding research and the four-step model, with better sources

### Takeaway
There is real evidence that teaching text helps in complex games and does little in simple ones, so a 10 minute game should teach by doing; the "four steps" appear in Hayashida's own interviews only as kishotenketsu, with the exact four labels coming from a video essay.

### Cited Findings
- A study of three games and over 45,000 players across eight tutorial designs found tutorials raised play time by as much as 29 percent in the most complex game and had a negligible effect on engagement in the two simpler games; the authors concluded that tutorial effort is hard to justify where mechanics can be learned by experimentation. — [Andersen et al., CHI 2012](https://grail.cs.washington.edu/projects/game-abtesting/chi2012/)
- Hollow Knight shows help only after about five seconds stuck at a skill gate; the "demonstrative method" shows the mechanic from a safe distance first. — [Game Developer, invisible tutorials](https://www.gamedeveloper.com/design/methods-of-creating-invisible-tutorials)
- Teaching a parry: anticipation windows of roughly 2 to 3 seconds before attacks, similar anticipation for parryable attacks so timing stays consistent, most attacks parryable or evadable with at most one unparryable attack placed after a series so the player can prepare, feints, distinct effects (red) to say which response to choose; early bosses act as tutorials for tells, later fights remix patterns. — [The Level Design Book, Encounter](https://book.leveldesignbook.com/process/combat/encounter) (the God of War example; this is the book's account, not Sony's)
- Only use mechanic synergies you have actually taught the player; judge a level's pacing in the context of the whole game's arc; build around one centrepiece mechanic. — [Game Developer, GDC 2017 Level Design Workshop preview](https://www.gamedeveloper.com/design/gdc-2017-level-design-workshop)
- Kishotenketsu: Hayashida has said the structure used to guide 3D Land's levels is the four-act narrative form kishotenketsu (introduce, develop, twist, conclude); the exact four labels as a level method are Game Maker's Toolkit's phrasing of the 3D World process. Secondary only; the original interview text was not retrievable. — [GamesRadar interview coverage (search snippet)](https://www.gamesradar.com/super-mario-3d-land-interview-we-talk-director-about-secrets-tanookis-and-marios-future/2); [MCV on the GMTK video](https://www.mcvuk.com/development/video-nintendo-level-design-secrets-in-four-steps)
- Playtest advice for tutorials is mostly vendor blog anecdote; the one retention claim (30 percent) has no method. — [Wayline blog](https://www.wayline.io/blog/players-quit-level-2-tutorials-ux)

### Inferences
- CORRECTION to pass 1 on "never a block of prompts": the parry is a timing skill, closer to the complex end, so one overt cue at first use is justified; keep every other verb discoverable.
- Use the God of War numbers as a starting point for the sister's swings: telegraph about 2 to 3 seconds for the first three swings (the knife duel is a gentle test), shortening only in the roof duel (bullets are inherently fast, so signal them with sound and a muzzle flash 0.5 to 0.8 s early; estimate). Make the one "unparryable" thing the brother's entrance, not a swing.
- Four-step plan for the three fights (his verb: parry). Introduce: knife duel swing 1 to 3 alone (one attacker, one verb). Develop: swings with varied rhythm and a double. Twist: roof (parry becomes cut a bullet and send it back: the same input, new object). Conclude: the hall (the verb as power, nobody can beat him). Cost: design only, 0 hours.

### Gaps
- No peer-reviewed study of parry teaching; no sourced timing for a 10 minute game's tutorial length.

## 12. Encounter and arena design (duel, gun duel, crowd), with sourced rules

### Takeaway
Give the player a foothold and time to survey; control enemy count to one or two types except in the deliberate "slaughter"; keep the duel floor clear; use sightline and flank rules to tune difficulty without changing stats.

### Cited Findings
- Footholds: give the player time to survey before the fight; method 1, player ambushes unaware enemies visible from the entrance, with reinforcements hidden around a corner; method 2, enemies ambush; method 3, a vista with a one-way entrance, best for bosses and climactic set pieces; without footholds players fight from the doorway. — [The Level Design Book, Encounter](https://book.leveldesignbook.com/process/combat/encounter)
- Enemy palette: 1 type is tutorial or rest, 2 types the regular encounter, 3 complex, 4 a brawl (keep it readable with two factions), 5 or more "slaughter" where players focus on a subset. Same source.
- Combat story: before (unaware, en route?), during (waves, scripted events), after (how does the player know it is over?). Same source.
- Arena entry ("door problem"): five techniques, foothold of cover near the entrance, reward for risk, hidden information (layered arena), leashing by height, one-way paths; widening the door does not fix it. — [Game Developer, The door problem of combat design](https://www.gamedeveloper.com/design/the-door-problem-of-combat-design)
- Difficulty by layout: a corridor keeps all enemies in view (easy); widely separated avenues of fire split attention (harder as distance grows); spawning enemies behind the player is the hardest and should be rare; a single spawn in the field of view is easiest; an open no-man's-land deeper than enemies' cover-seeking distance discourages advance; enfilade is hard, reversing it is easy. — [80.lv, How an environment layout affects difficulty](https://80.lv/articles/how-an-environment-layout-affects-difficulty)
- Combat layout practice: reveal gradually, start the player some distance from enemies, pair enemies per section and show only one at first, break long sightlines, avoid dead-end rooms; one sample level was 30 x 30 m with cover about every 2 m and 5 enemies (the author's practice, not a benchmark). — [Game Developer, Engaging level design for combat pt 2](https://www.gamedeveloper.com/design/engaging-level-design-for-combat-pt-2)
- Cover heights: high cover 1.75 m or more, low cover 1.0 to 1.25 m, 0.5 m or less is not cover; freestanding cover causes circling duels and suits a climactic last stand; less cover is usually better; sometimes no cover is best (tutorials, bosses, set pieces). — [The Level Design Book, Cover](https://book.leveldesignbook.com/process/combat/cover)
- Typology: the "combat bowl" (small area, full cover in the middle) produces circling flow; arenas need gating. — [The Level Design Book, Typology](https://book.leveldesignbook.com/process/layout/typology)
- A boss's space: warn, respond, punish, with light attacks warned about 0.4 to 0.6 s; arena big enough for both the boss's attacks and the player's movement; 2 to 3 phases; if players die more to edges than to the boss, rethink the arena. — [Salt & Steel design notes](https://salt-and-steel.pages.dev/docs/15/boss-design), [Bugnet](https://bugnet.io/blog/how-to-design-a-boss-arena) (low authority; design notes, not studies)
- Stealth versus cover-shooter layouts differ: in the former enemies start exposed and the side path is the critical path. — [The Level Design Book, Cover](https://book.leveldesignbook.com/process/combat/cover)

### Inferences
- Knife duel (13 x 9 m, one enemy type, melee, parry only): this is the book's "1 type: tutorial or rest" slot, so keep it at one attacker with a clear floor (no cover; freestanding cover would suit the last stand, not this). Use method 1 of footholds: the sister is visible and unaware (cooking, back turned) when he enters, so he surveys the room before it starts.
- Brother's entrance: "enemies arrive" is the book's reinforcement; make it a doorway entrance with a sound and light cue 1 to 2 seconds early, not a spawn behind him (the hardest case, 80.lv).
- Roof (gun duel): build one long sightline with low cover at about 1.0 to 1.25 m, so he can see the gun; avoid flanking routes that put the shooter behind him; a no-man's-land wider than a cover hop gives the brother a reason to move.
- Hall (the vent): five or more enemy types is the book's "slaughter," exciting at first with players focusing a subset: matches a cannot-fail power fantasy. Use four-type brawl readability by colour/costume factions.
- Enemy count and spacing: keep three attackers or fewer committing at once (estimate); wave 3, 4, then 5.
- Boss framing for the brother: two phases (the entrance, then after one cut-back the room changes: lights, a broken window), arena unchanged in size.

### Gaps
- No source gives the arena size for a melee duel; the book says combat-bowl and arena shapes without numbers. The 13 x 9 m build is judged against the camera, not a figure.
- Boss-design sources found are low authority.

## 13. Guidance, wayfinding, lighting and sound (corrected with the book)

### Takeaway
The Level Design Book gives a rare ranking of how strongly each wayfinding aid pushes the player, and it disagrees with two popular ideas (leading lines, prospect and refuge). In a dark house the cheap, strong aids are lit exits, light paths, a sound at the goal, and one active threat.

### Cited Findings
- Players do not look up unless something draws the eye, look where they move, and respond to contrast in colour, shape, light and movement. — [The Level Design Book, Wayfinding](https://book.leveldesignbook.com/process/blockout/wayfinding.md)
- The book's (self-described non-scientific) strength ranking: sound design about 15 percent, typology 20, composition and sightlines 35, lighting and colour 40 (light paths, lit exits), in-world signage 40, environmental storytelling 50, ground composition 55, repetition 60, scripted sequence 70, items and breadcrumbs 80, cutscene 90, active threats 93, hard barriers 98. Rules: escalate gradually, layer aids, match the aid to its purpose, playtest everything. Same source.
- Negative reinforcement: show where the player cannot go so he infers where he can. Wider passages feel primary; context can override size (a garage-like door may feel locked). — same source; [The Level Design Book, Circulation](https://book.leveldesignbook.com/process/layout/flow/circulation.md)
- CORRECTION to pass 1: the book rejects "leading lines" as a self-fulfilling pattern (any perspective makes hallways converge) and calls prospect-refuge weak (a 2016 meta-analysis of 34 studies found prospect appears real, refuge does not); it prefers sightline, vista, cover and enclosure. A landmark must be relevant and useful, not decorative. — [Composition](https://book.leveldesignbook.com/process/blockout/massing/composition.md), [Prospect-refuge](https://book.leveldesignbook.com/process/blockout/massing/prospect-refuge.md). Pass 1 cited the deck and the trailer study, which still say leading lines work; treat that as contested.
- Light as guide: playtests showed players "subconsciously" moved toward lit areas; designers reduced overall lighting, placed lights along the route with stronger, warm colour at key points, and applied grain mostly to dark cold areas; Mirror's Edge paints usable objects bright red, which makes linearity obvious. — [Game Developer, Avatar guidance](https://www.gamedeveloper.com/design/avatar-guidance) (the author's account of one studio's finding)
- Dark scenes: make it feel dark without being dark; blue-tinted moonlight; dim, shadowless, blue fill with soft falloff; directional ambient so some shadows reach 0 percent; rim light for silhouettes; characters as darker silhouettes against a brighter horizon; raise contrast and specular rather than lowering brightness; avoid plain blue and orange; do not bake darkness into albedo. — [The Level Design Book, Lighting for darkness](https://book.leveldesignbook.com/process/lighting/darkness.md)
- Guidance techniques from a studio talk: affordances (a "trust contract"), denying affordance, shape and colour language, landmarks hidden then revealed from several angles, openings attract; the techniques should be applied "as early as possible in the blockmesh". — [Shaver deck](https://www.slideshare.net/slideshow/dshaverinvisibleintuitiondirectorscutpptx/258716962), [GDC 2018 preview](https://www.gamedeveloper.com/design/sharpen-your-level-design-skills-at-the-gdc-2018-level-design-workshop-)
- Sound as a landmark: a sound emitted from a point of interest acts as an audio "weenie"; a small pilot with nine participants found navigation better with clear familiar sounds in 3D space. — [Audiokinetic blog](https://blog.audiokinetic.com/game-audio-gamification-part-2/), [Aalborg thesis](https://projekter.aau.dk/master-thesis-1-6-21-mester-thesis-2021-d58cc051.html) (pilot; weak evidence)
- Wet roads: specular reflection gives bright and dark patches; a puddle shows an inverted image of a light; lighting levels should fall off gradually; luminaire position matters as much as level. — [FHWA/lighting studies (search results)](https://lightingdesignandspecification.ca/led-technology/studies-part3), [FHWA handbook](https://highways.dot.gov/safety/other/visibility/fhwa-lighting-handbook-august-2012/8-related-roadway-systems) (road engineering, not game)
- An unnoticed sign gets mistaken for set dressing; Tacoma playtesters ignored AR desktops until the team added a time and place hint rather than a quest marker. — [Level Design Book, Wayfinding](https://book.leveldesignbook.com/process/blockout/wayfinding.md); [Game Developer, Tacoma](https://www.gamedeveloper.com/design/the-player-directed-level-design-of-i-tacoma-i-)

### Inferences
- For the dark house, stack aids by strength: a lit exit (40) plus a sound at the goal (15) plus an active threat in the scene (93) beats any one. The house's warm kitchen pool, the landing's light and the tick of the clock fit the book's "light path, lit exit".
- Interactables without markers: the book says signs are often taken as set dressing, so give any prompt an object-level cue (a lamp moves, steam rises) and a prompt only at the moment of use.
- Street: if the opening street runs 30 to 60 m, put one pool of light about every 8 to 12 m (estimate; the sources give no spacing), let the wet ground double each pool, and let the hotel and the picture-house signs be the two landmarks the book says should be relevant (they mark where he is going and the theme); keep a bright horizon so his silhouette reads.
- The film exposes for a mid-grey of 5 (CLAUDE.md), so the book's advice to raise contrast instead of lowering brightness matches the project fact.

### Gaps
- No numbers for pool spacing, brightness ratio or sound radius from a game source; estimates only.
- The book's percentages are the author's non-scientific estimates.

## 14. Interior architecture, compression and release, thresholds, circulation

### Takeaway
Compression and release is a documented architectural device, and the house already has it by accident (1.6 m hall, then the open kitchen or bedroom). Use it deliberately before the best beat.

### Cited Findings
- Compression and expansion: move from small, narrow, sometimes dark spaces into large, bright ones; the contrast makes the large room seem bigger; tight spaces create a bodily tension the opening relieves. — [Wikipedia, Compression and expansion](https://en.wikipedia.org/wiki/Compression_and_expansion), [Living Etc](https://livingetc.com/advice/compression-and-release-architecture) (design press, Wright claims secondary)
- A 2026 preprint reports that entering a larger space through a low-ceilinged entry raises perceived height ("cathedral effect"). Not peer reviewed as far as the search showed. — [PsyArXiv via search result](https://vbn.aau.dk/ws/files/817596205/Manuscript-Compression-Expansion.pdf) (the link is the closest thesis the search returned; the preprint itself was not fetched)
- Circulation: ask how the fiction's characters would use the space; primary versus secondary, public versus private, horizontal versus vertical; wider feels primary and public; story-focused levels need architecture research (a mansion's wings versus a house's central room). — [The Level Design Book, Circulation](https://book.leveldesignbook.com/process/layout/flow/circulation.md)
- Safety is a game state, not a shape: the same room is dangerous then safe after a fight. — [The Level Design Book, Prospect-refuge](https://book.leveldesignbook.com/process/blockout/massing/prospect-refuge.md)
- Corridors speed up the player with slopes and bright light and slow them with alcoves and spotty lighting; switchback stairs feel less direct than corner stairs and can slow the player. — [Typology](https://book.leveldesignbook.com/process/layout/typology), [Flow](https://book.leveldesignbook.com/process/layout/flow.md)
- Doors: err on the side of player convenience; leave doors open in exploration levels and close them slowly behind the player in tense ones; door events can drive sound and animation. — [The Level Design Book, Doors](https://book.leveldesignbook.com/process/scripting/doors.md)
- Hierarchy through contrast: height, density, orientation and shape make one room the important one. — [Composition](https://book.leveldesignbook.com/process/blockout/massing/composition.md)

### Inferences
- Threshold use: the front door, the kitchen door, the bedroom door are the three thresholds. Close each slowly behind him as the tension rises (the book's rule), open on arrival at the bedroom; add a door sound per threshold.
- Compression plan: street (open, wet, wide) to hall (1.6 m, 3.4 m ceiling, warm) to stair (long, narrow, slow) to landing (small, one light) to bedroom 13 x 9 m (the release). Hold the camera arm short through the hall and stair (for example 130 to 150 cm instead of 190, estimate) and let it extend in the bedroom: the release becomes visible without any new art. Cost 30 to 60 minutes with the existing `ac.CamArm` and a volume.
- The room-state point means the kitchen, calm in the first visit, can be the place the brother's shadow falls later; and the bedroom is a quiet room for the retake slate.

### Gaps
- No sourced numbers for the ratio of compression to release.
- The preprint was not read.

## 15. Pacing, intensity curve, set pieces, linear action craft, walk-and-talk, ending

### Takeaway
Linearity is acceptable when each stretch is justified and emotionally loaded; waiting for a slow companion is the known failure of walk-and-talk.

### Cited Findings
- A designer on walk-and-talk: players are often idle while a companion opens doors, which is dull; one game kept the waiting tense with atmosphere (waiting in shadow for a fan), dependency built early, isolation later, constant pressure above ground and haunted spaces that justify linear routes. — [Kotaku, Metro Last Light](https://kotaku.com/how-metro-last-light-flipped-the-script-on-players-1740853271) (one critic's reading)
- Linearity as strength: precise pacing and authored moments. — [Bugnet, linear level design](https://bugnet.io/blog/how-to-design-a-linear-level-well) (low authority)
- Set pieces: expensive, heavily scripted, one or more per project; a three-outcome set piece triples cost; in set pieces choices go to nuance and emotional framing, not exploration. — [Pacing](https://book.leveldesignbook.com/process/preproduction/pacing); [Emily Short](https://emshort.blog/2011/07/14/plotting-for-interactivity-the-set-piece-or-crisis/)
- Story delivery: order plot points in the sequence players will most likely reach them; make the story hard to finish without understanding it; encountering information is less valuable than using it; identify vital facts, keep the list short, order by dependency. — [Tacoma article](https://www.gamedeveloper.com/design/the-player-directed-level-design-of-i-tacoma-i-); [The Level Design Book, Storytelling](https://book.leveldesignbook.com/process/env-art/storytelling.md)
- Environmental storytelling shows past events only; present-tense events need choreography. Same source.
- Pacing: a rest makes the next accent land; "eleven becomes the new five"; strong endings often keep stress low. — [Trinity part 6](https://www.gamedeveloper.com/design/trinity-part-6-intensity-ramps), [Pacing](https://book.leveldesignbook.com/process/preproduction/pacing)
- A dam against "pile of beats": prototype many isolated beats, keep the best. — [Pacing](https://book.leveldesignbook.com/process/preproduction/pacing)
- Flow state is not level flow, and the theory is contested: a 2023 study found no uniform inverted U between challenge-skill balance and positive play experience; critics say it is incomplete and ignores meaning, story and luck. — [Cutting et al., via search result](https://pmc.ncbi.nlm.nih.gov/articles/PMC6134042) (the result list; the 2023 study itself was only seen as a snippet); [Level Design Book, Flow](https://book.leveldesignbook.com/process/layout/flow.md)

### Inferences
- Walk-and-talk rule for the kitchen and stair talks: the companion must walk at his speed or ahead of him; never gate his walking on her animation; if she must stop, give him something to do (touch, look, hold). Cost 1 hour of tuning.
- Pace chart revisited with the build: the stair is the slowest beat; the court is mostly watching; the hall is the release. Add a quiet look-around beat (10 to 20 seconds) right after the knife duel and before the brother.
- Ending: the hold-the-key beat has the structure the book likes (a quiet, inevitable ending), and peak-end research says players remember peak and end: invest in the last 60 seconds (light, sound, one line) over any new feature.
- Flow theory is too weak to tune from; use observed deaths per fight and time to first success instead.

### Gaps
- No data on how long a walk can last in a narrative action game.
- The 2023 study was not read in full.

## 16. Difficulty, dynamic difficulty, checkpoint and retry design

### Takeaway
Make a retake instant and clear, show progress, and if a fight bends to the player, say so on the slate. The evidence on hidden adjustment is thin and cuts both ways.

### Cited Findings
- Shovel Knight's checkpoints: invisible ones failed (no goal, too frequent), a pay-to-activate version was confusing and penalised new players, the final version is visible, auto-activates by walking past, can be broken for gold after three hits (risk and reward), and a death screen shows the level and checkpoint states to teach the rule. — [Yacht Club Games, Check point design](https://www.yachtclubgames.com/blog/check-point-design)
- Distant respawns delay learning; unchosen friction turns into churn; unskippable cutscenes on retry and loading screens count against the player's goodwill; a checkpoint state that kills immediately is a soft lock. — [Pixel Poppers](https://pixelpoppers.com/2018/08/punishment-learning-and-tension/), [Bugnet QoL](https://bugnet.io/blog/quality-of-life-features-players-notice), [Bitesizebyte](https://bitesizebyte.blogspot.com/2026/02/how-checkpoint-systems-work-in-games.html) (blogs); an academic thesis covers failure and respawn in platformers — [UC Santa Cruz, Fail and Retry](https://escholarship.org/content/qt58z477g6/qt58z477g6.pdf?t=rkavv3)
- Hidden difficulty adjustment: a master's thesis compared hidden and upfront adjustment and recommends managing expectations through transparent communication; a field study found heuristic tuning is often noticeable ("rubber-banding"); a 2025 chapter names transparency and the risk of undermining player competence as limits. — [Aalto thesis](https://aaltodoc.aalto.fi/items/940fd4e0-96c6-491a-8613-e0983008f1cf), [Smeddinck et al.](https://openlab.ncl.ac.uk/research/enemy-within-long-term-motivation-effects-of-deep-player-behavior-models-for-dynamic-difficulty-adjustment), [chapter](https://www.intechopen.com/online-first/1228576)
- RE4's hidden rank: reported, unconfirmed by the studio. — [Engadget](https://www.engadget.com/2015-06-03-resident-evil-4-difficulty.html)
- Retry for a sequence fight: trial and error is fine only if failure is cheap and the cause is visible. — [Game Developer, invisible tutorials](https://www.gamedeveloper.com/design/methods-of-creating-invisible-tutorials)
- Valve-style playtest cycles correct fatigue by adding a combat high point after low-intensity stretches. — [The Level Design Book, Playtesting](https://book.leveldesignbook.com/process/blockout/playtesting.md)

### Inferences
- Honest assist: the game already offers a skip after three deaths (an upfront assist). Add a visible, bounded softening per death on the slate ("the sister's swing is a little slower"), capped, so no hidden adjustment is needed. Because the sources favour transparency, name it.
- Retry targets (estimates): back in control within 3 seconds, lines skippable on retake, the cause of death visible (a freeze frame with the tell highlighted for 0.5 s).
- The slate itself is the Shovel Knight death-tally lesson: use it to teach the one thing that killed him.

### Gaps
- No source with numbers for respawn time versus retention.
- The RE4 claim remains unconfirmed by Capcom.

## 17. Short games, vertical slice, optional content, secrets, replay

### Takeaway
Depth beats breadth; optional content is cheap if one item per room and clearly signposted by the world; replay comes from a second ending line or a hidden count, not new levels.

### Cited Findings
- A MegaJam postmortem's lesson: finish the complete game with imperfections; polish the opening, feel and everything every player touches; judges play many entries so friction matters. — [Game Developer, Epic MegaJam learnings](https://www.gamedeveloper.com/design/how-to-make-a-game-in-one-week-epic-megajam-learnings), [Bugnet](https://bugnet.io/blog/how-to-plan-a-game-jam-project-you-can-finish)
- A blockout cannot answer questions about pacing and narrative in some games; one team built an art-passed vertical slice instead; roughly 99 percent of blockouts do not survive their first playtest. — [The Level Design Book, Blockout](https://book.leveldesignbook.com/process/blockout)
- Plan the "pile of beats" and keep the best; arrange later. — [Pacing](https://book.leveldesignbook.com/process/preproduction/pacing)
- Secrets: the maker of a small exploration game says it is fine to have content players never see; a critique argues showing a secret count creates compulsion; one guide says early secrets need more hints to teach the discovery language. — [GamesRadar](https://www.gamesradar.com/games/open-world/its-ok-to-have-secrets-that-players-will-never-see-says-creator-of-hit-open-world-indie-adventure-a-short-hike-praising-dark-souls-exploration-for-its-depth-and-richness), [Tunic essay](https://warpzone.substack.com/p/tunic-has-mysteries-and-chores), [rpgmaker.net forum](https://rpgmaker.net/forums/topics/22719) (low authority)
- Opening: start slow and quiet. — [Pacing](https://book.leveldesignbook.com/process/preproduction/pacing)

### Inferences
- Optional content for ten minutes: one examinable item per room (kitchen photo, landing letter, bedroom clock), 5 to 10 seconds each, no counter. Their lines should answer what the court got wrong; the second visit of the kitchen after the court is the replay reason.
- Replay: the court's three cuts could change by one line depending on which items he looked at (cost 2 to 4 hours; lifts Ambition, Theme).
- "Vertical slice" structure for the last day: the knife duel and its approach (kitchen to stair to bedroom) is the slice that carries the rest.

### Gaps
- No jam-winner data; no primary source on short-game replay value (only an opinion piece surfaced as a snippet).

## 18. Playtesting a short game (what to observe, with sourced procedure)

### Takeaway
One blind observation of the first two minutes is worth more than another day of tuning.

### Cited Findings
- Formats: self, critique, public, blind; watch from a short distance behind; intervene only if stuck or broken; ask brief questions; think-aloud; record screen and voice; basic stats (time, deaths, wins); heatmaps for scale. Prepare scope, focus, briefing, data and notes; sessions of about 15 minutes. — [The Level Design Book, Playtesting](https://book.leveldesignbook.com/process/blockout/playtesting.md)
- Skip forms and surveys; observe directly; "evil data" is misleading data. Same source (GDC 2017 talk summary).
- Ask players "what were you trying to do here, and why?" and test where the level tells each kind of player "No". — [GDC 2017 preview](https://www.gamedeveloper.com/design/gdc-2017-level-design-workshop)
- Comprehension questions: "Did you notice the orange light above the door?" Same book page.
- Do not overreact to one stuck tester; avoid over-lighting with "sparkling enticers". — [GDC 2017 preview](https://www.gamedeveloper.com/design/gdc-2017-level-design-workshop)
- Dirty Bomb targeted 8 to 12 seconds from spawn to objective; "if it feels long, it's too long". — [The Level Design Book, Blockout](https://book.leveldesignbook.com/process/blockout)

### Inferences
- Because the human is both designer and tester, borrow the stuck test: record his first minute of each fight and note every hesitation over 3 seconds; ask one comprehension question per space ("which light did you walk toward?").
- Checklist for the five spaces: from the book plus my pass-1 list, as in section 8.

### Gaps
- No sourced tester count for a solo jam; the book gives none.

## 19. Procedural, script-built levels: kits, grids, snapping, collision, camera cutaways

### Takeaway
The project's script-built house follows the right rules already (one piece per wall, thickness, trims); the gaps to check are collision on the stair and balustrade, uniform door frames, and the camera cutaway tags.

### Cited Findings
- Grid advice: Unreal's player is 60 uu wide, so a grid of 50 or 100 (or 64 or 128); modular grid equals the module size; use vertex snapping; do not use Blender for gameplay blockouts because it cannot tune collision or encounters. — [The Level Design Book, Blockout](https://book.leveldesignbook.com/process/blockout)
- Modular kits: build basic pieces first, "do not make variants yet"; stress test collision, loopback, stack and gap; keep pieces inside their footprint; floors have thickness. — [Modular kit design](https://book.leveldesignbook.com/process/blockout/metrics/modular.md)
- Skyrim kits: footprints like 512 cubed with a 256 hallway at a character height of about 128 units; snap at half the footprint; hallways tile on one axis, rooms on two; set floor thickness early so stacked pieces are not coplanar; one uniform door frame; pivots at the ground-plane centre; accidental pillars from hallway corners; hero pieces early waste time. — [Game Developer, Skyrim's modular approach](https://www.gamedeveloper.com/design/skyrim-s-modular-approach-to-level-design)
- In Unreal the spring arm's collision test uses the Camera channel, so walls must block that channel or the camera passes through; solutions include a shorter arm, wall transparency, or a room-trigger fade; the results did not cover ceiling cutaways. — [Unreal forums and engine guides (search results)](https://uhiyama-lab.com/en/notes/ue/camera-spring-arm-guide/)
- Not-too-many lanes, circulation and hub examples. — [Circulation](https://book.leveldesignbook.com/process/layout/flow/circulation.md)

### Inferences
- The script's units (cm, walls 20, ceilings 340, door 140 x 240) are consistent with a 20 cm snap; verify that every opening is a multiple of 10 so lids and trims do not leave gaps (the "gap test").
- Per `INSTALL.md`, collision is "complex as simple" or boxes; the stair needs the unseen ramp and a balustrade blocker: that is the stack/collision test the book asks for; run it by walking the stair at the editor's player height once.
- Camera: the existing probe-radius cvar and "Cutaway" tags already implement the shorter-arm plus wall-lift approach; the remaining gap is the ceiling lid (`*_Lid`) in the court-style story shots, which the notes say are lifted in story shots but not necessarily in play.

### Gaps
- I did not read the collision code; the comments above are about the plan files.
- No sourced snap size for Unreal beyond the book's 50/100 or 64/128 advice.

## 20. Ranked recommendations against the real build (costs include the project's "double your estimate" rule; none played)

### Takeaway
Ten small changes (each about 15 minutes to 2 hours) and ten larger ones (3 hours or more), ranked by judged-category lift per hour and each tied to a sourced rule above. C++ changes need the driver (only the driver edits C++ and `make_sets.py`, per CLAUDE.md).

### Cited Findings
- The rules behind each item are cited in sections 10 to 19 (the sourced figures are repeated beside each recommendation as a short reference).

### Inferences
Ten most valuable small changes:
1. Parry first-use safety: the first three swings slow (about 2 to 3 s tell, the book's God of War figures), a missed parry falls into a block with no damage, death only after swing 3. Lifts Gameplay, Fun. Cost 2 to 4 h (C++; driver). Source: section 11.
2. Retake in his hands within about 3 s; lines skippable on retake; freeze-frame of the tell that killed him on the slate. Lifts Fun, Gameplay. 1 to 2 h. Source: section 16.
3. Hall and stair camera compression: a shorter arm (about 130 to 150 cm) in the hall and stair, full 190 cm entering the bedroom; check the 1.6 m width. Lifts Level design, Visuals. 1 h with `ac.CamArm`. Source: section 14.
4. Footholds for each fight: show the enemy unaware before the fight starts (sister at the stove, brother in the doorway, gangsters at the far end of the hall). Lifts Level design, Gameplay. 1 to 2 h, data in `make_sets.py`. Source: section 12.
5. Lit exit plus a sound at the goal in each space (kitchen pool and sizzle, landing lamp and clock tick, bedroom door light, roof stairhead). Lifts Level design, Audio, Visuals. 1 to 3 h. Source: section 13 (lighting and colour about 40 percent, sound about 15 percent in the book's ranking).
6. Slow door closing behind him at each threshold with a sound, door open on arrival at the next room. Lifts Level design, Audio. 1 h. Source: section 14.
7. One examinable item per room with a one-line answer that contradicts the court (photo, letter, clock). Lifts Theme, Ambition. 2 to 4 h. Source: sections 14 and 17.
8. Walk-and-talk fix: the companion never holds him; nothing gated on her animation. Lifts Gameplay, Fun. 1 to 2 h. Source: section 15.
9. A 10 to 20 s quiet beat after the knife duel and before the brother (a breath, one line, the street neon through the window), so the next accent lands. Lifts pacing, Audio. 1 to 2 h. Source: sections 4 and 15.
10. Hold-key rehearsal: use the finale's hold at two or three earlier props (stove knob, lamp) so the ending is a payoff. Lifts Gameplay, Theme. 2 to 4 h (C++ hook). Source: pass 1 section 7 and the book's "use information, not only encounter it" (section 15).

Ten most valuable larger changes:
1. A blind playtest of the first two minutes and each fight (the human plays cold, recorded, think-aloud, observer behind), then fix the top three hesitation points. Lifts every category. 3 to 5 h including fixes. Source: section 18.
2. Continuous walk from the front door to the bedroom and out again (replace teleports), already planned in `HOUSE_PLAN.md`. Lifts Level design, Ambition. 6 to 10 h (C++). Source: sections 10 and 14.
3. A bounded, named assist per death (parry window wider, combo one move shorter), shown on the slate, plus the existing skip. Lifts Fun, Gameplay. 4 to 8 h. Source: section 16.
4. Roof duel re-cut to the sightline rules: one long sightline, low cover 1.0 to 1.25 m, no spawns behind him, a no-man's-land the brother must cross. Lifts Gameplay, Level design. 4 to 8 h (set data plus AI). Source: section 12.
5. The two-versions device: the kitchen and the court's exhibit differ by one or two props; the player spots the lie. Lifts Theme, Level design. 3 to 6 h. Source: section 14 (environmental storytelling).
6. The street opening: a lit window landmark, three to five pools of light on wet ground, two micro-verbs, a 30 to 60 s walk with one event every 15 s. Lifts Level design, Visuals, Audio. 6 to 10 h. Source: section 13.
7. The brother as a two-phase boss: his entrance as the one unparryable beat, the room changes after the first cut-back, arena unchanged. Lifts Gameplay, Ambition. 8 to 12 h. Source: section 12.
8. Hall escalation: waves of 3, 4, then 5 with faction colours and a power reversal beat, the "slaughter" slot of the palette. Lifts Fun, Visuals. 6 to 10 h. Source: section 12.
9. Interior camera pass: lid and wall cutaways in play for the landing, the kitchen corners and the court's side rooms; one test per room from the player's camera. Lifts Level design, Visuals. 4 to 6 h. Source: section 19.
10. An audio pass for wayfinding and rest: a mix where each space has one positioned sound, silence in the rest beats, and music dropping before the duel's first swing. Lifts Audio. 4 to 6 h. Source: sections 13 and 15.

### Gaps
- The costs are my estimates doubled; the ranking is judgement, not measured.
- Nothing is judged from the game running. The recommendations should be read as hypotheses to test in his play.

## Summary of what could and could not be sourced (pass 2)
- Sourced from primary pages fetched directly: The Level Design Book (metrics, blockout, wayfinding, typology, gates, flow, circulation, prospect-refuge, composition, cover, combat, encounter, modular, doors, playtesting, darkness, storytelling); Game Developer (invisible tutorials, door problem, combat pt 2, Skyrim modular, checkpoint design at the studio's own blog, avatar guidance, Tacoma, GDC 2017 and 2018 workshop previews, Kotaku on walk-and-talk).
- Searched but not read in full: GDC Vault talks (paywalled or contact pages), the Shaver deck beyond slide 100, the CHI tutorial paper's body (only the project page summary was seen), the 2023 flow study, the 2026 compression preprint, the Aalborg and MIT sound theses.
- Not found: a primary interview text for the Mario director's four-step method; a game-specific source for lamp spacing; numeric third-person scale-up factors; a boss-arena size standard; research on how long a walk can last; jam-winner statistics.
- Weak link to treat with care: the section 14 preprint on ceiling height is cited through a related Aalborg manuscript the search returned, not the preprint itself, which I did not locate.
