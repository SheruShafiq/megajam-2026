# As Charged: how one person directed a room of AI agents for four days

*The Glass Box page: a ten-minute way into the full dev log ([DEVLOG.md](../DEVLOG.md), about 3,700 lines, kept
as it was written). Drafted Nov 15 by `claude-writeup` from the log, the board and the game's own frames, for the
human to cut, correct and sign. Lines marked **[check]** were not confirmed from a source; lines marked
**[fill at freeze]** wait for the final build. Pictures from "Nov 15" are from the packaged Shipping build of
01:23 that played itself to the end card, not the final build.*

## In one paragraph
As Charged was made for the 2026 Epic AI MegaJam on Unreal Engine 5.9 by one person and a team of AI agents. The
human never wrote a line of the game's code. He directed: the story calls, the cast (he modelled every character
himself), every judgement of feel, look and sound, made by playing the build and saying what was wrong in his own
words. Claude agents wrote all of the game's C++ and drove the editor through its MCP server, built the whole
level from one script, fitted and rigged his characters, and ran the generators for sound, music, voices, props,
textures and motion. Codex, a second coding agent, generated the environment props and covered an afternoon when
Claude's usage ran out. Nothing in the level is placed by hand: one script rebuilds it, so every change can be
rebuilt and checked.

## The game, and how it shows "Director's Cut"
A court plays three cuts of one night: a man with a pistol over his kneeling wife, the same man on a roof with
his wife's brother, the same man outside their burning house. Three counts of murder. Asked how he pleads, Clyde
asks for the whole night first, nothing cut. A clapperboard reading DIRECTOR'S CUT claps, and the player plays
that night uncut: the wife who attacks him and whom he will not strike, the brother who comes in shooting, the
roof, the fire. Then the fourth count, 141 lives, which no cut explains. His plea is "As charged."

The theme is in the mechanics, not only the story. The court's exhibits are boxed and frozen; the night is full
frame and the camera is the player's. Dying in the night is a retake: the slate comes back with the take number
counting up. The HUD reads SCENE and TAKE. The end title is followed by a camera report of the player's takes.

![The court: day one, and the Nov 15 package. The camera he praised on day one was kept; the figure in it is now his](img/writeup/court_before_after.jpg)

## Who did what

| | The human | The AI agents |
|---|---|---|
| **Story and words** | The premise, the names, the turns (whose brother Axon is; that the court never sees the night; how Vee ends); read and cut every draft; asked a session to read the words "for cheese and holes" | Wrote the drafts to his notes (`AsCharged/SCRIPT.md`); voiced every line with a speech generator; measured each take |
| **Characters** | Modelled the whole cast himself in Meshy (Clyde, Vee, Axon, the judge, the elders, the gallery; **[check]** the 141 gunmen too?) and chose between versions | Reduced them, fitted them to the game's skeletons in Blender by script, measured every finger joint, solved how each hand closes on a grip |
| **Motion** | Ruled on the method ("motion from video, not text": text-to-motion was "a mean of animation we already know has awful quality"); judged every clip in play | Generated videos of a made-up performer doing each move, solved them to skeletons, blended and placed them; library clips where they were good enough |
| **Look and sound** | Every verdict, in words the log keeps: "godawful", "abysmal", "weirdly happy", "muffled", "I LOVE IT" | Materials, lights, Niagara effects, the house and roof built in Blender by script, every sound and piece of music generated and mastered to one loudness |
| **Code** | None | All of it, C++, through the editor's MCP server |
| **Playing** | Every gate; his wife and brother played a build blind | Unattended self-play of every package to the end card; frames and numbers, never called "good" |

**[check]** Did he perform any motion himself? The log has his wife's phone takes (knife, the judge), solved to
motion and then left out of the game on his word: they came out worse than the generated performer.

## The room: how a day ran
Up to about twenty Claude sessions took part over the four days, each with one job and a name it signed on a
shared board (`tools/board.py`): `claude-main` drove the editor; others worked beside it without one (sound,
words, Blender, research, the entry form, this page). **[check]** the count: names seen in the log and board
include main, drive, notes, anim, cast, vidmo, house, street, sound, side, audit, cringe, ideas, poses, charge,
nvidia, fg, itch, research, writeup, and three review sessions.

1. **He plays a build** and writes what is wrong in his own words. On Nov 14 that was 48 notes in the morning and
   about 70 by the evening; each became a numbered line on `NOW.md`, the one page every agent reads first.
2. **One session drives the editor.** Others claim files on the board before touching them, and never touch the
   driver's editor.
3. **Nothing is called good until he has played it.** Until then the log says "built, not played".
4. **A packaged Shipping build plays itself to the end card from a clean folder.** That is what is submitted, and
   on this preview engine the package failed twice where the editor was fine.
5. **A review session reads everything,** his own words included, and rewrites the rules for the agents when they
   are wrong. There were three.

## What went wrong, and what it taught us (the honest part)

### Day one: a whole film at placeholder quality
In the first hours Claude designed and built the entire game end to end: court, three exhibits, two fights, a roof,
a fire, a last charge, an end card, all of it playing itself to the end in a packaged build. On the evening of
Nov 12 the human watched a full self-play and wrote fourteen points, kept in full in the log. Among them: "THe
model quality is abysmal", "The gameplay is god awful", "Player agency looks and feels non existent", and "All
objects, like the gun and the gavel are all next to the hand not in them." Also: "I like some of the camera angles
alot ... Great work."

Asked whether it was planning or capability, Claude's answer in the log: mostly process. Breadth before a bar;
tested by a bot and judged on stills, so tuned for what a script can measure; things made in code that should have
come from proper tools; generators rationed to almost nothing (4.5 of about 412 Rodin credits, while the sets were
scaled boxes). A close-up of the hands, a view no agent had taken, proved his point 3 at once.

![Day one, the hands close: nothing is held](img/2026-11-12-hands-not-holding.png)

**What changed:** depth before breadth (one minute to finished quality before anything widens); a person plays
before anything is called good; every hand and held thing gets a close-up; generators, capture and the engine's
own systems before anything hand-built. And the cast became his.

![The accused on day one, generated by an agent; Clyde, modelled by the human](img/writeup/cast_before_after.jpg)

### Day two: ten sessions, nothing played
By the afternoon of Nov 13 ten sessions were each widening their own lane: props swapped into four rooms, cloth,
sounds, motion. The review session he asked for ("question everything, including my own words") found that the
cast's outline look existed only in test films, that the game still showed words he had rejected the day before,
that nothing since his new cast went in had been packaged, and that 556 files were uncommitted from sessions cut
off by the usage limit. "No more self-plays today" had been read as "never package", which cost the day's build.

**What changed:** the agents' rulebook was rewritten from 339 lines to about 150; `NOW.md` became the single page of
what is built, by whom, in what order; one driver in the editor; "read his words for what he wants".

### Day three: the parallel idea, tested instead of argued
On Nov 14 he proposed one agent per piece of work, each in its own editor. A review tried it on the spot: a second
git checkout with its own editor port built and self-played while the driver worked, untouched. So lanes came back,
cut by files: an agent on the last charge alone, and later lanes for frame generation and sound. He also caught the
review judging old pictures ("that's not the build I played this morning"): his notes now go into the repo word for
word (`Handoff/HIS_NOTES_NOV14.md`).

### The video with three arms
Motion from generated video was new on Nov 13. One clip, a slash, was nearly solved to a skeleton before anyone
looked at it at full size: the performer had three arms. The rule since: every generated video is checked frame by
frame at full size before it is used.

![A generated video, rejected: three arms](img/2026-11-13-vidmo-rejected-three-arms.jpg)

### "Five sessions were told many times to fix how Clyde holds his guns"
His words, Nov 14, 22:30, and they were true. A session given only that question found the cause in the design,
not a number: the pistol was turned inside the fist every frame to point at the target, the hand had never been
posed round this gun, five code paths held it five ways, and each fix was judged by its author's eye at thumbnail
size, which passed one of the six wrong holds again.

![Six gun holds from the 22:05 package, at full size](look/nov14_day/gun_holds_run_2205.jpg)

The fix: one rigid hold per body, solved against the real meshes; the arm aims, not the gun; and proof by numbers
printed in every unattended run (barrel to forearm under 15 degrees, barrel to target under 2, grip to palm under
1.5 cm). Then twelve close-ups for his eye, yes or no per tile. **[fill at freeze]** his verdict on that sheet.

![The twelve close-ups for his yes or no](look/nov15/p4_gun_sheet.jpg)

### Smaller lessons, each now a rule
- **The duel music came back "weirdly happy and very japnese???"** for one of the saddest scenes. Regenerated to
  his note; every cue now gets a line on how it fits the scene.
- **A night of work sat behind switches, off.** "How am I supposed to choose if they are ... off by default." Now
  the agent's best version is on by default, and the switch is how he goes back.
- **His examples were followed to the letter.** "You always seem to just follow the exact idea or two I throw at
  you." Now an example is a direction: go there and come back with the complete version.
- **His wife and brother played blind** and broke the happy path in an hour: they could not hear the words, got
  lost by the stair, did not know which key fires. Dialogue was lifted 4.6 dB, prompts spelled out, a marker added
  at the stair foot.
- **Rule 4 (Teen) held against his own ask.** He asked for blood that stays in the last charge; the lane advised
  against it and stains fade after 10 seconds, his call to change.

## Before and after, from the game's own camera

![The first fight: grey boxes on day one; his cast and his camera on day four](img/writeup/fight_before_after.jpg)

![The fire](img/writeup/fire_before_after.jpg)

The last charge was the weakest scene on day one: one button pressed 37 times while figures waited. On his yes a
lane agent was given it alone ("endlessly make the most fun combat possible by himself without disturbing the
driver"). On his second play of it he wrote "I LOVE IT".

![The last charge, day one and day four](img/writeup/charge_before_after.jpg)

## The pipeline, briefly
- **Code and level.** C++ only. One Python script (`Scripts/make_sets.py`) builds the map in the editor; the film runs
  as 24 beats in one director class; every feel number (parry window, hitstop, fight pace, camera punch) is a
  console variable he set by hand while playing.
- **Characters.** His Meshy models, reduced to 60,000 triangles, fitted to the game's skeletons in Blender (Meshy's
  auto-rig used only for reference points), weights cleaned by rule, coats as Chaos cloth, a lit ink outline and
  eyes that glow at the film's exposure.
- **Motion.** A generated still of a made-up performer (Seedream), a short video of the move (Kling), solved to a
  skeleton by NVIDIA GEM-X on the local GPU, then blended and placed in the game; stock clips from the engine's
  template and a few library clips where they were good enough (all listed with licences in the log).
- **Props and rooms.** Tripo (run by Codex) and Hyper3D Rodin for furniture and the street; Blender scripts for the
  house shell and the small things no generator made; fal image models for tiling surfaces and pictures on walls.
- **Sound.** Every effect and room tone (ElevenLabs sound effects), every voiced line (ElevenLabs speech), four
  pieces of music (Lyria), then measured by a script that draws a sound for an agent that cannot hear (waveform,
  loudness, peaks) and mixed to fixed levels per kind (speech -16, gunfire -18, impacts -20, beds -24 dBFS).
- **Look.** A stylised night, near-black figures with a lit outline, hard light, Lumen with hardware ray tracing,
  a grade per reel (the court flat and cool, the night deep and warm). NVIDIA DLSS Super Resolution on RTX cards,
  ported from the 5.8 plugin by a script; the engine's upscaler elsewhere. **[fill at freeze]** frame generation
  and Reflex (lane `claude-fg`), and Mega Geometry (N2), only if they shipped.
- **Proof.** Every night a Shipping package, unzipped to a clean folder, played itself to the end card. The 01:23
  run on Nov 15: 32,305 frames, 8.8 ms mean, no crash.

## What it cost
Every paid call had a named place in the game before it was made, and is logged with its cost and what was left.
- **fal:** 333 jobs, about $18.75 estimated by the log (`devlog/fal-generations.jsonl`): 145 voiced lines, 109
  sounds, 32 performer videos, music, textures. **[check]** against the fal dashboard.
- **Hyper3D Rodin:** about 372 credits left after the street (Nov 14 night). **[check]** final.
- **Meshy:** about 224 of 1,100 left; **Tripo API:** about 200 of 1,000 left (Nov 14, 00:50). **[check]** final.
- **Claude Code:** Fable 5.2 led the first days; Opus 5.5 drove from Nov 14. The account's usage limit ran out
  twice on Nov 13; Codex carried on that afternoon.

## What we would tell the next solo driver
1. Build one minute to the bar before you build the film. We built the film first and threw most of it away.
2. An agent's eye at thumbnail size does not settle a hand, a face or a motion. Close-ups, full-size frames,
   numbers in the log, and a person playing.
3. Write the human's words into the repo the moment he says them. A note that lives only in one session's
   transcript is lost to the next.
4. Parallel agents work when each has its own checkout and its own files, and one person plays one merged build.
5. Package every day. The editor lies about what ships.

*Tools and partners are named here and in the entry form only; nothing in the game shows a brand.*
