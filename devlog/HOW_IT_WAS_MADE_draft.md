# As Charged: how it was made (draft for the Glass Box entry)

*A short guide to the full dev log ([DEVLOG.md](../DEVLOG.md)), which stays as it is: the log is the record, this page
is the way in. Drafted Nov 14 night by claude-side for the human to cut, correct and sign off. Facts here are taken
from the log; check the marked ones before submitting.*

## In one paragraph
One person and a team of AI agents made As Charged in four days on Unreal Engine 5.9. The human directed: the
story calls, the characters (he modelled the cast himself), every judgement of feel, look and sound, by playing the
build. Claude agents wrote all the game's C++ and drove the editor through its MCP server, built the level by
script, rigged and fitted his characters, and ran the generators for sound, music, voices, props and motion. A
second coding agent (Codex) ran prop generations. Nothing in the level is placed by hand: one script builds it, so
any change can be rebuilt and checked.

## The idea, and how the theme shows
A court shows three cuts of one night and calls it murder. The accused asks for the whole recording: the
Director's Cut. The player then plays that night uncut, and learns what the cuts left out. Every design decision in
the log has a line on how it shows the theme: the menu is a court bench with stamped sheets, the exhibits are boxed
to 4:3 with a timecode, the night is full frame.

![The court's first exhibit](img/2026-11-12-film-first-act.png)

## Who did what
| | The human | The AI agents |
|---|---|---|
| Story and words | The premise, the names, the story calls (whose brother Axon is; the court never sees the night; the last charge does not fight back); read and cut every draft | Wrote the drafts to his notes; voiced every line with a speech generator; measured each take |
| Characters | Modelled the whole cast himself in Meshy; chose between takes | Fitted his models to the game's skeletons in Blender by script; measured every finger joint; fixed fit faults |
| Motion | Chose the clips; his wife performed knife takes and the judge on a phone (declared in the log). *Check: did he perform any himself?* | Motion from clips, text-to-motion (Kimodo, Meshy), and from generated video solved to a skeleton (GEM-X) |
| Look and sound | Every verdict: "godawful", "sad tone", "like a job interview", "muffled" | Materials, Niagara effects, the house and the roof built in Blender by script, every sound and piece of music generated and mastered |
| Code | None by hand | All of it, in C++, through the editor's MCP server |

*Check with the human: the motion row and his own words in the look row.*

## How a day went
1. **He plays a build** and says what is wrong in his own words (the log quotes him).
2. **One session drives the editor**; side sessions work only where no editor is needed (Blender, sound, words).
3. **Nothing is called good until he has played it**: the log says "built, not played" until then.
4. **Every night a packaged Shipping build plays itself to the end card from a clean folder.** That is what is
   submitted; on this preview engine the package has failed where the editor was fine.

## What went wrong, and what we changed (the honest part)
- **Day one: the whole film at placeholder quality.** He called the models abysmal and the fights agency-free. The
  rule since: one minute of the game to finished quality before anything is widened.
- **Day two: ten sessions, each widening its own lane, and nothing put together and played.** The rule since: one
  driver in the editor, at most one side session, a written queue (`NOW.md`) everyone reads first.
- **A generated video with three arms**, nearly solved to motion before anyone looked at it full size. The rule
  since: every generated video is checked frame by frame before it is used.
  ![The rejected video](img/2026-11-13-vidmo-rejected-three-arms.jpg)
- **The duel music came back "weirdly happy"** for one of the saddest scenes; regenerated to his note.
- **The hands did not hold things.** Every grip was rebuilt from measured finger joints.
  ![Hands before and after](img/2026-11-12-hands-not-holding.png)

## The pipeline, briefly
- **Level:** one Python script builds the map in the editor; feel numbers are console variables he sets by hand.
- **Characters:** his Meshy models, reduced, fitted to the game's skeletons in Blender (joints from Meshy's auto-rig
  as reference points only), weights cleaned by rule, coats as Chaos cloth.
- **Motion:** stock and library clips, Kimodo text-to-motion run locally, Meshy text-to-motion, and generated
  performer videos (Seedream first frame, Kling video) solved to motion by GEM-X.
  ![A generated performer, solved](img/2026-11-14-vidmo-batch2-axon-crowd.jpg)
- **Sound:** every effect, room tone, voice and piece of music generated (ElevenLabs through fal; Lyria for music),
  then mastered by script to one loudness; the court's voices get a stone hall baked in.
- **Look:** a stylised night, near-black figures with a lit outline, hard light; DLSS on RTX cards.
- **Spending:** every paid call logged with its place in the game, before and after (the Generation ledger).
  *Check the totals on the day: fal, Rodin, Meshy, Tripo.*

## Pictures to add before submitting
The final build's court, the bedroom fight, the roof, and the end card, captured from the package (idea 65's
capture can supply them).
