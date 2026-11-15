# Ideas — new approaches, ranked (review session, Nov 13, 15:10 local)

The human, after the review: "most of your review was based on what we are already doing ... a better way to do
animations, better particle effects, maybe some way to get better timed sfx ... some cool transition technique ...
a cool loading graphic. Where's all that stuff." He was right: the review audited and did not invent. This is that.

Each idea: what it is, what it does for the game, what it costs. **D** needs the driver (editor or C++). **S** can
run beside it (Python, Blender, generators: no editor). Nothing here is played or built; costs are estimates.
`NOW.md` says which are in the queue; the rest wait in the order given.

Status, Nov 13, 19:25: written at 15:10 and committed by the lead, but nothing pointed here until now. Two were
begun that afternoon by the driver on its own: footsteps from the fighters' feet (part of 17) and exhibits that
speak (the start of 22).

## One thread through all of them: light is the language
The cast are dark figures drawn by a bright line (once step B1 puts the rim and outline in the game). Use that
line for everything the animation cannot carry:
- **A tell is the line flaring.** Before a blow or a shot the attacker's outline goes white-hot; open, it pulses.
- **Death is the line going out.** A struck figure's outline flickers, throws a few white line-sparks and goes
  dark; a black shape falls. No gore, nothing left on the floor, and it reads from any distance. In the last
  charge the hall is a field of lit outlines going dark behind him while the count climbs. **D**, 1 h on top of B1.

## Animation: stop asking clips to do what physics, light and timing do better
1. **Physics does the dying (D, 1-2 h).** On death the body goes to ragdoll with a push along the blow or bullet.
   Every fall is different, has weight and answers the direction of the hit; with dozens of deaths in the last
   charge that is animation nobody has to author. Needs a physics asset per body (the coat cloth already collides
   with Clyde's and the judge's); stop simulating after three seconds.
2. **Retime blows like a hit, not like a film (D, 1 h).** Today one clip is stretched evenly from 0.55 to 1.66
   times its speed. Map time through a curve instead: a slow, held wind-up, the strike in two frames, a held
   follow-through, a slow return. The single biggest gain in "I can read it" for the clips we already own.
3. **A trail on every fast edge (D, 1 h).** A Niagara ribbon on the knife's tip, the gavel's head and a thrown
   casing: a white arc that hangs for 0.15 s. Makes any swing read as fast and exact; in the dark it is the tell.
4. **The bullet splits in two (D, 45 min).** On an exact cut, two short tracers leave the knife either side of
   him, with the sparks we have and a ring of bent air. The picture the whole game is about.
5. **He acts it, a phone films it (S, his 30 minutes plus 2-3 h of intake).** The rules of this project already say
   "capture before hand-building", and no clip library has Vee asking him to use it, or his hand coming up at
   her. The human performs six short moves on a phone; a video-to-motion service turns each into a clip
   (Rokoko Vision and DeepMotion are two: licence and free tier to be read first, the account is his); it comes in
   by the path Kimodo's clips already use (BVH, Blender, GLB, retarget). His own performance is in the game: the
   best line the dev log can carry.
6. **Kimodo fills in between the poses we already solved (S, one 90-minute try).** `PLAN.md`'s own audit says
   Kimodo takes key poses and hand targets as constraints; only text has been tried (one blow in sixteen had
   speed). The 29 solved poses in `Poses/fighter.json` become the direction and Kimodo the motion between them.
   Try it on the one move every player sees: his cut.
7. **Heads that know where people are (D, 1-1.5 h).** Two or three neck bones turned toward a target in the anim
   instance. The gallery's heads follow the gavel and then the accused; Vee watches him cross the kitchen; the
   crowd of the last charge looks up, one by one, as he comes in. Life and "surprise" with no clips.
8. **The step leaves him behind (D, 1-1.5 h).** Two or three frozen copies of his pose in the outline material
   fading over a quarter of a second. Shows the untouchable part of the step, and it is the "superhuman" he asked
   for.
9. **Takedowns that read as one move (D, part of his combat brief).** Stock clips, but: the victim is slid and
   turned to a fixed offset in the first 0.15 s, both clips start together, the trail and the heaviest hit-stop
   on contact, and the last frame hands the victim to the ragdoll. The join between two unrelated clips is hidden
   by the stop and the fall.

## Effects
10. **Air you can see (D, 1 h).** Slow dust in every shaft of light (bedroom window, court windows, the kitchen
    lamp). The cheapest thing that makes a lit room look photographed.
11. **Rain on the roof (D, 1.5-2.5 h).** Streaks, rings on the standing water, a hiss under the wind. Rain on
    rim-lit figures against city lights is the frame for the brother's death, and it hides how bare a roof is.
12. **Sparks that land (D, 45 min).** Depth collision so they skitter on the floor, and three or four carry a
    small light.
13. **The gavel moves the room (D, 1-2 h).** On every strike: the pendants swing, dust comes off the ceiling into
    the shaft, the papers on the bench jump, the gallery's heads turn. The signature sound becomes an event.
14. **The fire: heat and ash (D, 1 h).** A sheet of bent air above the flames, embers on curl noise, ash falling
    close to the lens.
15. **One effect crosses the cut (D, 30 min).** For a second after the gavel, the last scene's particles are
    still falling in the court: ash after the fire, sparks after the bedroom. The cut is hard; the memory is not.

## Sound in time
16. **Trim every one-shot to its transient, by measurement (S, 45 min).** `gen_sounds.py` already trims one sound
    by hand (`TRIM_START`). Do it for all of them: find the first sample above the floor, start 5 ms before it.
    Every click, shot, hit and gavel lands on its frame, at once, with no listening needed.
17. **Foley from the bones, not from timers (D, 1-2 h).** A step sounds when a foot bone stops falling near the
    floor; a whoosh when a hand or blade tip passes a speed, louder and higher with speed; a thud when a ragdoll's
    pelvis hits something, scaled by the blow. Right for every clip at every speed, including clips nobody has
    made yet. Replaces the guessed delays (the fall "0.55 s into the death clip").
18. **The line sings before the shot (S to make, D to wire, 30 min).** A short rising tone that lasts exactly as
    long as the aim line tightens and stops on the flash. The player learns to press by ear.
19. **His cuts play the tune (S plus D, 1.5-2 h).** One sampled piano note, pitched through a phrase in the duel
    piece's key; each cut he makes plays the next note, a missed one breaks the phrase. The sad fight becomes
    something he performs. One attempt, heard by him, then decide.
20. **The court sounds like a court (S, 45 min).** A long stone-hall tail baked into the court's voice, the gavel
    and the gallery when the files are converted (no run-time risk); the kitchen stays close and dry.
21. **The room is the count (S plus D, 45 min).** In the last charge the gallery's murmur thins as figures fall,
    until there are only his steps.

## Cuts that feel like one piece of film
22. **Their own words, cut (S, 30 min, with step C3).** The court's exhibits play a piece of a voiced line that
    sounds like guilt: "Please" cut from "Use it. Please. Use it."; "don't leave me" cut from "So don't leave me
    for them to send again." In the night the same recording runs on and means the opposite. The theme, in sound,
    from files that exist.
23. **Sound arrives before the picture (D, 45 min).** Every cut: the next place's air or the next line's first
    word starts half a second early. The oldest trick for making hard cuts feel continuous.
24. **The exhibit freezes, is stamped, and later runs on (D, 1-2 h, step C4).** The fragment stops a frame before
    the shot, drains of colour, takes a typed timecode and the red stamp (the art and the sound exist). In the
    night the same frame and timecode come up and the numbers keep running.
25. **A death rewinds the film (D, 1 h).** No fade to black: the picture tears sideways, the timecode runs
    backwards for half a second, a slate reads the take, and he is back. A retake is "that is not how it went".
26. **Doorways that swallow the light (D, 1 h).** Where the game must move him between sets (the stair hut to the
    roof), the picture darkens with his own steps toward the door and opens with his steps out. No timed fade,
    his feet never stop, and he can step back.
27. **A match cut for count one (D, 1-2 h).** The gavel coming down and the pistol's hammer in the same place in
    the frame, the same size, the same direction. One, placed by measurement, on the most important cut.

## The start
28. **The loading graphic is a film leader (D, 1.5-2 h).** A ring, a sweeping hand, numerals in our own lettering,
    scratches, a projector's hum: the sweep is the real load. On two, one frame of tone and black; then the
    murmur, then the gavel. Drawn in code, so it is ours. Used twice: at launch, and again at the
    Director's Cut card, where the same leader counts into the night the court never sees. The wait becomes the
    film being threaded.
29. **The end card is the record (D, 30 min).** "Blows cut. Bullets returned. Takes." in the court's type, from
    numbers the game already keeps.

## In the fights (small, with the feel pass)
30. A few degrees of pull on his bullets toward the enemy under the crosshair; the camera's shoulder chosen by
    where the threat is; a red mark at the screen's edge for an aim line that starts off screen.

## Considered and dropped
- **Animating on twos** (a stepped, drawn look): he already called choppy characters a fault.
- **Fluid simulation running live for fire or smoke:** a judge's PC is unknown; our baked flipbook is the safe form.
- **A downloaded house:** unscored, licensed, and no interior that fits the camera.
- **An office set for the last charge:** unarmed figures at desks and a man with a pistol reads as a workplace
  shooting. Keep that scene abstract: the dream hall, faceless figures, the blade and the line going out.
- **Sample-exact scheduling on a music clock:** real, but fiddly from C++ in the time; idea 19 gets most of it.

---

# Round two (Nov 13, 19:35 local)

The human, on round one: "I love all your ideas, yes go for them! And keep thinking, things like these are what's
gonna win us the jam!" So ideas 1 to 30 are approved; `NOW.md` gives the order. Round two is below. Every one of
these can be undone in under two hours, so the driver may take one when a slot opens and show it at a gate; the
two that change something he already chose are marked **his ears** and **his eyes**.

## One more rule for the whole picture: the court is paper, the night is film
Everything the court shows is paper: typed dockets, exhibit stamps, the clerk's page, the stenographer's keys.
Everything in the night is film: a leader counting in, a timecode in the corner, slates on retakes, cue marks
before a reel change, a rewind on death. Two cuts, two materials. Any new piece of screen furniture is one or the
other, never a third thing.

## The theme, made visible
31. **The cut is narrow; the night is the whole frame (D, 1 h). His eyes.** The exhibits play boxed in to 4:3
    like evidence footage; the court sits under wide film bars. At the Director's Cut card ("No one in that court will
    ever see it") the bars slide away and the picture opens to the full screen for the first time. The frame itself says what a cut
    withholds. It also gives the video its best three seconds.
32. **What the cut hid, side by side (D, 1-2 h).** Before the plea, three frames across the screen with their
    timecodes: the frame after each of the court's cuts, the one it never saw. Stills made in development and
    shown as pictures, so nothing can go wrong at run time.
33. **Cue marks (D, 20 min).** A small circle in the top right corner, seven seconds and one second before each
    change of scene in the night, as a projectionist would see. Costs nothing; film people will grin.
34. **The stamp is the last image (D, 30 min).** "AS CHARGED" does not fade up: it is stamped in red across the
    held last frame, with the stamp's sound and a jolt. The cover picture for the page too.
35. **Cuts are counted (D, 30 min, with idea 29).** Every cut of his is a number in the record: the court's three,
    his own, the last charge's. The end card reads them out.

## People who seem alive without lip-sync
36. **Voices light their speakers (S to measure, D to wire, 1-1.5 h; needs B1).** Each voiced line has a loudness
    curve, measured when the file is converted. While someone speaks, their outline brightens with their voice
    and their head moves with it. Who is talking reads at once, with still faces, in our own style.
37. **Listeners look at the speaker (D, 30 min on top of idea 7).** The kitchen becomes a conversation.
38. **The pistol points where he looks (D, 45 min).** The spine bends with the camera's pitch while a gun is up.
39. **He leans into his own movement (D, 30 min).** A few degrees of tilt from acceleration: weight in every start,
    stop and turn.

## Sound
40. **The wireless plays on (D, 1 h, with step H). His ears.** The home's warm tune comes out of the wireless in
    the kitchen (the prop exists), small and boxy. Upstairs it carries on, muffled through the floor, while she
    comes at him; it is still playing when he walks back down. The saddest way to score that fight is not to.
41. **The judge's voice runs the menus (S to voice, D to wire, 30 min, cents).** Pause: "The court is in recess."
    Quit: "This court is adjourned." Never inside the night: by the human's story call the court never sees it,
    so a death there stays film (the rewind and a slate, idea 25). (Corrected Nov 13, 19:50: this first had the
    judge say "Strike that from the record" on a death, which would have put the court inside the night.)
42. **Weight under the gavel (S, 20 min).** A short low thump laid under the gavel's own sound when it is
    converted. Felt more than heard.
43. **The gallery is an instrument (D, 30 min).** It stirs before a count, gasps when an exhibit freezes, and goes
    silent on the gavel. The sounds exist.

## The room answers
44. **Stray bullets put the lights out (D, 1-1.5 h, with step H).** Each lamp dies to one bullet: a pop, sparks,
    dark. A fight that begins in warm lamplight ends lit by the sign across the yard, with the outlines burning
    brighter in the dark. The player makes that change himself, without knowing he is lighting the scene.
45. **Light that moves (D, 1 h).** Branch shadows blown across the bedroom wall, and water running down the pane
    thrown onto it, through a light function on the moon's lamp. The neon flickers, and dies at "He raises it".
46. **He opens the door at his own speed (D, 45 min).** The bedroom door moves only while he holds the key, and
    creaks by how fast. Thirty centimetres of dread that he controls.
47. **The walk out (D, 30-60 min once the house is in).** After the roof he comes down through the dark house and
    out of the front door, the wireless still playing. No prompts. "He left the door open" becomes something he
    did.
48. **The telephone (S, one model; a hall table with one is being generated now).** Off the hook, the receiver
    swinging as he passes to the stairs. "They rang before you were home."

## The fights
49. **A way past, offered by the court (D, 30 min). Judge-proofing: do it early.** After the third take of any
    fight the screen offers: "Let the record show he survived." A judge who cannot parry still sees the film; the
    human himself could not get past the second duel on Nov 12.
50. **The bullet is a thing you can see (D, 1 h).** In the slowed beat it crosses the room as a bright bead with
    a short tail, and the cut happens where it is.
51. **Hurt is in the picture (D, 20 min).** The frame closes in and drains of colour as he is hurt; the row of
    marks can go.
52. **The lens flinches (D, 20 min).** A blink of colour fringing and a kick of the lens on an exact cut.

## The entry itself
53. **The video is cut by the gavel (plan now, cut on Nov 15).** Fifty seconds: the bullet splitting in the
    first five; a gavel; "Count one" over the exhibit freezing and the stamp; "Play the whole night first"; the
    bars opening; four fight moments, each ended by a gavel; the outlines going dark in the last charge; "How do
    you plead?"; black; the stamp. Build the moments so they can be filmed: each is one of the ideas above.
54. **The page reads like a court record (S, 1 h, with the human).** Cover: the kneeling exhibit under its stamp.
    Text: the indictment, then one plain paragraph on what you do. Five frames, some paper, some film.

## The phone shot list (idea 5)
Phone on its side, fixed at chest height three to four metres away, whole body in frame with the feet, plain
wall, even light, close-fitting clothes. One move per clip, three to six seconds, two or three takes, starting
and ending in a plain stand. A wooden spoon is the knife (held blade-down in the left hand), anything
pistol-sized is the pistol.
1. **His cut.** A fast slash outward across the chest with the left hand; hold the end for a second. Once high,
   once low.
2. **He raises it.** The right arm comes up from his side to aim, slowly, unwillingly; hold.
3. **Her blow.** A step in and a committed downward strike with the right hand, then back. Then the same begun
   and broken off.
4. **Her knees.** She sinks to her knees, hands open at her sides, head up.
5. **Shot.** Struck in the left shoulder: a twist, a step back, balance caught. Then struck low: a fold.
6. **Surprise.** Standing idle; the head and shoulders turn sharply to one side, half a step back, the hands
   starting to rise; hold. Three different ones, for the crowd.

How to film so one camera can read it: 60 frames a second if the phone offers it; a second of standing still
before and after each move; each move a little slower than life (the game retimes it, idea 2); moves that travel
forward (her blow, his arm coming up) filmed side-on so they cross the frame, the rest facing the phone. Keep
each move under four seconds.

The converter, as read on Nov 13 (web search; check the pages again before relying on them):
- **Rokoko Vision** (the pick): a free account processes 30 seconds of video a month and exports FBX (BVH is
  paid). So the first batch is the six shortest, most-seen moves: the high cut, the raise, her blow, her knees,
  the shoulder shot, one surprise. Its page says exports may be used in any project, commercial included, in a
  passage about its motion library; the terms for video output were not found, so he reads them.
- **DeepMotion**: about 60 seconds a month free, FBX, BVH and GLB, but the free plan is non-commercial; a
  commercial licence starts at about $9 to $15 a month. A purchase, so his decision.
- **With no account at all:** pose landmarks from the video by an Apache-licensed library on this PC, fed to our
  own `posekit` frame by frame. Rougher, unlimited, two to three hours of an agent to build. Only if the two
  above fail.

Files go into `Handoff/capture_in/` (FBX named by the move: `cut_high`, `raise`, `blow`, `kneel`, `shot_shoulder`,
`surprise_1`), videos into `Handoff/capture_in/video/`. Intake: FBX into Blender, out as GLB (Blender's FBX
skeletons arrive at scale 100 in the engine), then the retarget the Kimodo clips use. The service goes into the
dev log's tools list with its licence line.

---

# Round three (Nov 14, 00:45 local): twelve, for the hours that are left

Written with review two (`REVIEW.md`). The game has changed since round two: a house he walks through, a second
cast, motion from generated video through GEM-X, his own look (note 19: matte bodies, an ink outline, eyes that
glow), and his idea of the bedroom fight as an argument. These build on those. The shoot sheet's table of moves
(`Handoff/capture_in/SHOOT.md`) is now also the list of prompts for generated videos.

55. **He parries to be heard (D, 1.5 h and a few cents of voice).** His idea, "the fight is supposed to be a
    constant disbelief argument", made the fight's rule. Each blade he turns aside makes him ask again; she says
    nothing twice and answers the third time; the fight ends when the argument does. No bar over her in that
    phase: the words are the progress. The lines are drafted in `Handoff/words/FIGHT_LINES.md`.
56. **Ink in the court, light in the night (D, 1 h on top of note 19).** One more number on his outline: how much
    it glows. In the court's bright room it is ink; in the dark of the night it is a line of light. The same
    number flares for a tell and goes to nothing for a death (round one's first section). The court is paper, the
    night is film, on the bodies themselves.
57. **Five angles for the court (D, 1-1.5 h).** The run sheet shows the same medium shot of the judge three frames
    running. Cut on every line between: the judge, over his shoulder to the dock, the gallery (their heads can
    turn now), the clerk's hands on the keys, a low wide with the windows. The first two minutes are a film;
    shoot them like one.
58. **The walk up is filmed, not followed (D, 1.5 h, behind `ac.HouseCams`). His eyes.** Three fixed frames, the
    hall from the front door, the stair from below, the landing from above, cutting as he walks. It ends the
    camera sitting in his hair in a hall 2.6 m wide, and shows the house where it looks best. He still walks every
    step; only the frame is composed. The one place I would bend his camera rule, which is why it has a switch.
59. **Generated-video motion goes to the held shots first (S to make, D to bring in; about $5).** Clyde's aim over
    Vee with his eyes on her, Vee looking up, Axon at the roof's edge, Clyde before the fire, Clyde in the dock,
    and the judge presiding, reading and leaning (his note 6: every judge clip but the strike). A judge stares at
    each of these for seconds, and they are where his notes found the worst hands. The fights keep what is made.
60. **The crowd by the same road (S, about $2.50).** Three surprised turns and two ways of standing idle. The last
    charge's figures stop being statues.
61. **The last charge as the montage it already is (D, 2 h).** Keep its 37 presses and its cuts; give him the
    knife and his reverse-grip cut (the clip exists), the figures their surprise, each a line that goes out, the
    murmur thinning, the cut landing on the music's beat. "We more or less blender through them" is a montage.
62. **The stair cools (D, 30-45 min with the per-set exposure).** The picture's warmth falls with his height on
    the stair: amber at the foot, the sign's pink and the night's blue at the top. He walks the film's turn from
    warm to cold with his own feet.
63. **The parry is a frame, not a floodlight (D, 20 min).** The white burst that fills half the picture becomes
    two frames of hard contrast, or simply a smaller, shorter lamp.
64. **One sheet of hands, signed once (D, 1 h).** Every held shot's hands, lit and at least 300 pixels tall, on one
    picture; he signs it or marks it. The three-arms lesson applied to the thing he notices most.
65. **The video is cut tonight's build, not Sunday's (plan in idea 53).** Capture the fifty seconds from the gate
    three package on the evening of Nov 14. It is the first thing a judge or a voter sees; Sunday is for a second
    cut only if the picture has changed.
66. **The short dev log is the review session's job (Nov 15 morning).** Two pages and twelve pictures in front of
    the three thousand lines: what he did, what the agents did, what was thrown away and why, with the mistakes
    kept in. It costs the driver nothing.

---

# Round four (Nov 14, 18:20 local): eight small things, for a player rather than for the picture

The human, to the creativity session: "what small things should we add to the game, little things that may add
alot to the user experience". Checked against the code first, so nothing here is already in: no progress is saved,
the court cannot be skipped, the game does not pause when its window loses focus, the menu uses the system arrow,
the hall's longcase clock is silent, there is no ring, creak or tick in `SourceAudio`, `SceneTakes[]` is kept per
scene and shown nowhere after the slate. Nothing here is built or played. All are **D** (the driver's files) unless
marked; each can be undone in minutes. **None goes before R4, R5, R6, R8, R10 and the window skies in `NOW.md`,
and none into tonight's 19:30 package.** A budget of three driver hours in all; what does not fit is not done.

## So a judge reaches the end (do these first)
67. **It stops when he looks away (10-15 min).** A judge alt-tabs to write a score and Vee kills him. When the
    window loses focus mid-play the game pauses on the pause screen it has. Theme: none, and it needs none; this
    one is plain care.
68. **"Continue" (30-40 min). Needs his yes: `NOW.md` says no new menu work.** The furthest scene reached is one
    number in the settings file the menu already writes; the menu's first line becomes "Continue · the roof" when
    it is there, and Begin still starts from the court. Today a crash or a quit on the roof costs a judge the whole
    court and both fights again, on a preview engine whose package has failed twice; he will not sit through it.
    With the same number: once the court has been seen, F runs a court line on (never on a first viewing). Theme:
    scene selection is what a director's cut on a disc has; if there is time it is called that, "Scenes".

## Told in sound only (no animation, cents)
69. **The telephone nobody answers, and the stair that tells on her (30 min; two generated sounds, about $0.02).**
    Axon says the office rang twice; Vee says "They rang before you were home." While he is at the washstand the
    telephone rings a third time down in the hall, through the floor, and rings out: nobody picks it up, because
    they are both already on their way up. Then one tread of the stair creaks, the same tread that creaked under
    him on his way up, a second and a half before her blow. An attentive player turns round. The blow itself is
    not changed. Theme: the court's cut has no telephone in it; the reason for the night is in what was left out.
70. **The hall clock ticks (15-20 min; one loop, about $0.01).** `LongcaseClock` stands in the hall and makes no
    sound. A tick placed at it, with the distance fall-off the voices got today: loud as he passes, faint in the
    kitchen and on the landing. After the shot in the bedroom it is the only thing left to hear. In the fire it
    stops. His note 20 ("an inherent lack of atmosphere") answered with one file.

## Cinema terms, in places a player touches
71. **The pointer is a grease-pencil mark (15 min).** On the menu the system arrow is hidden and a pencilled cross
    is drawn where it was, in the prompt's own pencilled style: the mark a film editor makes on the frame where
    the cut will go. The judge's eyes already follow it. Drawn by the HUD, not a cursor file, so the package
    cannot lose it. Theme: the first thing he moves is the tool that cuts.
72. **Cue marks (20 min).** Idea 33, still not built, and the cheapest cinema term there is: a small circle in the
    top right corner as a scene's last line begins and again a second before the cut, in the night only.
73. **The camera report (45 min).** After the title and the credit, his own night as the sheet a camera assistant
    fills in: scene, takes, and the take that was printed circled in pencil ("P, print it" marked as such). The
    numbers are `SceneTakes[]`. When a scene ends the same circle is drawn round the take in the corner for a
    second: take one circled is the game's only medal. Replaces ideas 29 and 35 with one object. Theme: his
    retakes were not failures, they were the film being shot; the report is what a judge screenshots.

## Alive without lip-sync
74. **Breath on the roof (30-40 min).** The night after rain: on the roof each spoken line leaves the speaker's
    mouth as breath (`NS_Steam`, small and short, from the head bone), a puff on each word's start from the
    loudness curves already measured (`voice_envelopes.json`, idea 36's half that was never wired), and a slow
    one between lines. Who is speaking reads at once with still faces, and the roof is cold. After Axon is down
    there is one breath on that roof instead of two.

## Considered and dropped
- **A hush after the shot that kills Vee:** the scene already cuts to black with her fall heard in it, and he
  praised exactly that.
- **Lines for a player who lingers or goes the wrong way:** each needs a new voiced take approved by him.
- **Humming through the kitchen door:** generated humming will not hold the home tune's melody; one bad take
  costs the scene more than silence does.
- **A photograph on the stair wall made from the game's own frame:** good, but it is a prop pass in a house whose
  windows and kitchen light are still open in `NOW.md`. After those, not before.
- **A burn-through on death (idea 25's cousin):** not small; the slate already carries the retake.

---

# Round five (Nov 14, 21:10 local): ten more small things

The human, on round four: "I like all your ideas ... add them to the driver's work list and cook up some more."
By 20:50 the driver had built 67, 69, 70 and 73 and taken 74 out again (the breath took the roof's light and did
not show); 68, 71 and 72 are on `NOW.md` on his yes. A design session's UI theme ("The Workprint",
`devlog/look/ui_theme/workprint.html`) now covers how the screen looks, so nothing below is about look: these are
about what the player does, hears and is told. Checked against the source at 21:00. Nothing here is built or
played; all **D**; in order of what each gives for its minutes. Nothing new after gate four on Nov 15.

75. **The telephone again, at the fire (10 min; no new file).** Round four's ring has no end yet. He stands in
    front of the house with both of them inside, the prompt waiting, and in the hall the telephone starts again:
    the office, asking whether it is done. It rings for as long as he waits. The match is his answer; the ring
    stops when the hall takes fire. It is also why the nine days follow: they were still calling. Theme: the
    court's cut of the fire has no telephone in it.
76. **Her plate, outside the bedroom door (20 min; `KitchenPlate` and `NS_Steam` exist; one line in
    `make_sets.py`).** "Go up and wash. I'll bring your plate." She did. From the moment she is in the room, a
    plate stands on the landing floor by the door, still steaming, and he walks past it on his way to the roof.
    No word, no prompt, no camera. Theme: the exhibit of the bedroom shows a woman on her knees and a pistol; the
    uncut night has a supper in it.
77. **The director's note on a retake (30-40 min; one new field on the player for what struck him, so a
    restart).** After a fall, under CUT, one pencilled line from director to actor naming what ended the take and
    what answers it: "Her low thrust. The knife, when her eyes flare." "The bullet. The knife, as the line goes
    white." "From behind. The board gives before she does." Six notes, by the kind of blow; from take two on;
    text only. He kept dying to Vee without knowing why, and so will a judge; "print it" stays the way out.
    Theme: a take with a note is how a director gets the next one.
78. **In the court his keys change nothing (30 min for both halves).** (a) The exhibits wait for his LMB for
    ever today. A recording does not wait: if he has not fired after four seconds the shot comes anyway, at the
    exhibit's own timecode, and the prompt is struck through. If he does press, it is on his press, as now.
    (b) At the first "How do you plead?" the answer's prompt comes up as it does in the last scene; he presses,
    draws breath, and the gavel and "end of reel" cut him off (no press: the reel ends after four seconds). At
    the end the same prompt comes up and this time the words are his. In the night nothing moves until he moves
    it. Theme: the whole game in two keypresses; a cut is a film that goes on without you.
79. **Story sounds get a stage direction (20 min).** The night now leans on things heard: the telephone, the
    board, the clock stopping. A judge with the sound low loses all of it. Each of those six or so sounds puts
    one line where the subtitle goes, in a script's brackets and italics: "(downstairs, the telephone)",
    "(a board, behind him)", "(the clock has stopped)". Only sounds that carry story, never a footstep. On with
    the subtitles; no new setting.
80. **The keys, on the pause screen (15 min).** A prompt shows until he has done the thing once; a judge who
    comes back from his notes has forgotten what Space does. The pause screen ("the court is in recess") carries
    this scene's keys as a margin note. It is where anyone looks first.
81. **He holds the match (15 min).** The fire is one press today. Make it a hold of a second and a half, the
    prompt's circle closing while F is down; let go early and it waits, the telephone still ringing (75). If the
    player hesitates, Clyde hesitates. His note 43, "the fire as something he does", by the cheapest means.
82. **The door he left open (10 min, a check first).** The record says "He left the door open." In the fire's
    shot the front door should stand open, the hall's light lying across the path and the clock heard through it
    until the flame. If it is shut today, that is a flaw, not an idea.
83. **A hand-held night, a locked-off court (20 min, and `ac.Handheld` for his hand).** There is no camera sway
    anywhere. The court is shot from a tripod; in the night the player's camera breathes a very little (the
    engine's own Perlin shake, a fraction of a degree), more when he is hurt and while Vee argues. Felt, not
    seen, and it stops stills from looking like stills. His number to set; 0 is today.
84. **Tonight's blind play is the best list there is (his ten minutes).** Not an idea: when someone plays who
    has never seen it, nobody helps and somebody writes down every place they stop for more than five seconds or
    press a key that does nothing. Those places outrank everything in rounds four and five.

## Considered and dropped
- **Every prompt in the script's voice** ("F — He washes."): `NOW.md` R6 says no sentences, and it is right.
- **A deleted scene on the menu after the end** (the walk home, as a disc's extra): fits the theme exactly and is
  not small; the street was cut on Nov 13.
- **The wireless** (idea 40): still the best unbuilt sound idea, but an hour and "his ears"; not a small thing.
- **The menu changed once the film has been finished:** the UI theme's "handover" stamp is the same thought.

# Round six (Nov 15, 07:45 local): what the research found, part one

His ask, Nov 15, 02:10: "immense research on UE, game development and every other knowledge that this project
could benefit from". Eleven subjects, researched by sub-agents on a cheaper model; the notes are in
`research_notes/Final day game craft research/` (one file a subject, each ending in two ranked lists: ten small
changes and ten larger ones, with sources and what could not be sourced). **Part one covers the five subjects whose
second pass is finished:** the entry's rules, fights, packaging, light, level design. Sound, animation, camera, HUD,
effects and story follow as part two. Checked against the source by `claude-research` where it says "checked";
everything else is the researcher's reading. Nothing here is built, tested in the game or played. Costs are the
researchers' estimates, already doubled. A store, not a queue: the driver and he pick.

## The entry (read from the jam page and the whole rules PDF; quotations checked)
85. **The RTX Award cannot be claimed as built.** It needs one of RTX Mega Geometry, RTX Direct Illumination,
    ReSTIR GI, ReSTIR PT or LSS Hair; DLSS 4.5 is an extra, and Lumen's hardware rays and frame generation are not on
    the list. Do not tick it on the form. Adding one of the five on a preview engine today is not advised.
86. **The OpenAI Awards field can be answered truthfully** (optional; Codex worked on this project): say exactly
    what it did. Two credit pools ($2,500 and $5,000).
87. **One modifier prize per entry:** Solo Driver, Glass Box and Render Royalty share one slot. Glass Box needs the
    dev log live and submitted with the entry.
88. **Shipping stays right:** the page recommends Development and accepts Shipping for Windows; the PDF names
    neither. Deadline 8:59 PM ET confirmed. Epic may ask for the git history and agent configs (rule 7h).
89. **Upload as a draft, download it back, run that copy** (first three minutes, the end card, a clean quit): the
    usual fatal mistake in jams is a zip nobody ran after uploading (1-2 h with the package).
90. **The video opens on the bullet cut in play,** 55-60 s, 1080p at 60, H.264; two short cards that state both
    cuts; uploaded two hours early and opened in a private window. A `README.txt` in the zip (keys, tested
    hardware, the first-launch shader note) and a SmartScreen line on the page.

## Light and the vanishing (read from the 5.9 engine source on disk)
91. **The embers' own light (A14, L1): a units gap, checked against `make_fx.py`.** A Niagara light takes the
    particle's colour raw; a real light's candelas are multiplied by 10,000 before the same shader. The embers'
    60 is 0.006 cd. After line 408: add the light renderer (`LIGHTS`, line 358, is declared and never used) with
    DiffuseScale and SpecularScale 3000, RadiusScale 1.5: 18 cd at birth, fading with the colour. Proof first, two
    minutes: a light renderer at colour 100,000, radius 200, over a floor. Direct light only, no bounce (30-60 min).
92. **Things vanishing with ray tracing on (A5): three engine defaults to try in one package.**
    `r.RayTracing.Culling` is 3 in 5.9 (anything under about one degree of apparent size leaves the ray-traced
    scene): try 2 or 0. `r.PSOPrecache.ProxyCreationStrategy` 1 holds a component back until its shaders compile,
    so things are absent in the first seconds of a cold start: try 2. `r.RayTracing.UseReferenceBasedResidency` 0.
    Keep whichever removes it (1 h and a package).
93. **Below global-illumination quality 2 the characters leave the ray-traced scene** (`BaseScalability.ini`). A
    judge's PC that benchmarks low loses them from reflections: pin the groups, and print what the PC chose
    (`sg.*`, the culling mode, GPU, memory) in the launch note so a stranger's report can be read (30 min).
94. **Shafts:** the fog's scattering distribution 0.6 to about 0.25 (`make_sets.py:1440`; Epic: near 0 for shafts
    seen from the side). Five minutes and a look at the kitchen and bedroom.
95. **The upscaler, three small things:** the over-the-air model update off for the submitted build, so the tested
    model is the shipped one; `r.NGX.DLSS.AutoExposure 0` as a test (the film's exposure is fixed and dark); the
    bias-colour mask for what ghosts (the glowing eyes), unused today (2 to 30 min each).
96. **The fire's lamps:** a drift in colour temperature and a different phase per lamp (`ACFire.cpp:72-77`, a
    function body, 20 min). And `r.Lumen.ScreenProbeGather.MaxRayIntensity` is 10 in 5.9 (was 40): neon, embers
    and the eyes are clipped as sources of bounce; a test toward 40 costs two minutes and some fireflies.
97. **Larger:** a light function on the window's moon spots (L3; spots, not rect lights, if shafts are wanted;
    2-4 h). Stills and trailer shots from the path tracer, offline, for the page and the video (3-4 h).

## The package (read from the project's config and scripts, and the engine's own ini files)
98. **Alt+Enter and F11 go round the Nov 14 window fix:** test both in a package; if either fails, switch them off
    (`DefaultInput.ini:64-65`) and leave the settings page as the only way (15 min).
99. **Collect garbage where nobody sees it:** force a collection at the loading card and at beat boundaries, so the
    package's own (about every 61 s) does not land in a parry (30-60 min).
100. **`r.D3D12.ProbeCandidateAdaptersOnly=1`** (new in 5.9): no start-up stall on laptops with two GPUs (10 min).
101. **A first launch that is one:** `smoke.ps1` sets the user's config aside as `selfplay.ps1` does (and neither
     deletes his Continue progress: Codex's note); a second unzip under a long, non-ASCII folder name (30 min).
102. **Stamp the build** in the launch note and keep the PDB and a hash beside each zip (20 min).
103. **Remote play:** the engine's remote-desktop mouse handling is compiled out of Shipping. A judge on a remote
     session may get no mouse look; the pad still works. Known, for the page's notes; a fix is hours.
104. **Larger:** the loading card holds until the pipeline precompiles are done and every beat's materials and
     effects have drawn once, hidden (4-8 h; the first 40 seconds at 8 fps). A crash marker: a file written at
     start and removed on a clean quit; found at the next start, the game drops hardware rays and says so (3-5 h).

## The fights (set against the real values in the source)
105. **Cap the dead air. This is "the fight too slow".** Measured in the code: 3.5 to 3.8 s between Axon's strings
     on the roof, 2.9 to 3.2 s in the bedroom's second phase. Published average for the genre: 2 to 3 s. A cap on
     the rest after a parried blow and a pressure timer (he is threatened again within a second or so), each a
     console variable for his hand (40 min).
106. **One delayed blow per fight.** Strings run in a fixed order and no blow is ever held: once per fight the
     pose is held 0.12 to 0.18 s longer before it lands. Only ever longer, never under the 0.26 s tell (60 min).
107. **Slow motion for the exact cut only.** A normal parry of a bullet gets the same half-second slow beat as an
     exact one, which cheapens the game's best moment (30 min).
108. **The 141's miss costs half a second** (`ChargeCooldown`): his number; 0.25 is where the genre sits. The lane's.
109. **Larger, in the researcher's order:** a bullet he can see, slow in its last metre, truly cut (2.5-3 days);
     an enemy that reads how he has been answering (2 days); a freeze on a blow that holds the two fighters and not
     the whole hall (1.5 days); one blow that cannot be parried and must be stepped (1 day).

## The house and the walk (measured in `make_sets.py`)
110. **The bedroom is 13 by 9 m and the camera's arm is 1.9 m; the stair is 1.6 m wide.** A shorter arm on the
     stair and landing (about 1.3 to 1.5 m, `ac.CamArm`) and the full arm as the bedroom opens: the squeeze before
     the fight, for an hour.
111. **A lit way out and one placed sound at the goal of each space** (the kitchen's pool and the pan, the
     landing's lamp and the clock, the bedroom door's light, the roof's stair head). Light and sound are the two
     strongest guides in the Level Design Book's ranking (1-3 h).
112. **He sees each enemy before she sees him:** the sister at the stove, the brother in the doorway, the firm at
     the far end of the hall (1-2 h, set data).
113. **Ten to twenty seconds of quiet after the knife and before the brother:** a breath, one line, the neon
     through the window, so the next blow lands (1-2 h).
114. **The match's hold, rehearsed:** the same hold at two earlier things (the stove's knob, a lamp), so the fire
     is something he already knows how to do, and now does not want to (2-4 h).
115. **One thing to look at per room that contradicts the court; and the kitchen differs from its exhibit by one
     prop** (the record moved something). Theme, by the cheapest means (2-6 h).

## Considered and dropped
- **A quiet assist on each retake:** built, and off by his ruling (`ac.RetakeEase 0`). It stays off.
- **The five static asset pointers and the voice's attenuation object** (two researchers called them a crash at
  the first collection): checked, all rooted since claude-fg's report. Nothing to do.
- **MegaLights, the Substrate toon model, heterogeneous volumes for the fire:** each is marked experimental or
  beta in the 5.9 source. Not on a preview engine, on the last day.
- **Hit lighting for the glass:** already left off for its 40 seconds of shader work at first launch.

# Round six, part two (Nov 15, 15:45 local): sound, animation, camera, effects, the HUD

The second passes of five more subjects, each read against the game's own code and the 5.9 engine source on disk
(the notes say what is done, partly built or absent, with file and line). Gate four has passed: **what is a fix can
still go in before the freeze; the rest is for after the entry.** Nothing here is built, heard, seen or played.
Checked by `claude-research` where it says "checked".

## Sound
116. **A line sits 1.7 dB over an effect, not 4.6** (checked: `ACSoundBank.cpp:321` lifts effects 2.9 dB; the
     comment in `sound_levels.py` says 4.6). His blind play's note was effects over dialogue. A fix: ten minutes
     and his ear.
117. **The instant sounds may not be instant.** Nothing sets a loading behaviour, and a loaded wave is not
     guaranteed playable at once: blows, the parry, shots, the tell and feet get `RetainOnLoad` in
     `import_audio.py` (30 min; a fix if a first blow is ever silent).
118. **Nothing limits a fight's voices:** the four play calls pass no concurrency (the engine's default is 16 a
     group). Feet 4, blows 6, shots 4, cloth 3, the crowd 6 (60 min).
119. **Silence where it counts:** the music out a second or two before the verdict and before the bedroom's first
     line, room tone only, back on a stinger (20 min). And the next scene's air starts half a second to a second
     and a half before the picture cuts: the film editor's sound bridge, on the court-to-night cuts (30 min).
120. **Slow motion that sounds slow:** the engine never bends pitch with time dilation; one call at
     `ACCombatSubsystem.cpp:487` (`SetGlobalPitchModulation`, floor 0.6) does it (45 min; his ear).
121. **Larger:** a reverb per room by decay time (bedroom 0.35-0.45 s, kitchen 0.5-0.8, stair 0.8-1.2, court and
     hall 1.2-1.8), switched at beat changes, 4-6 h: the short bedroom reverb on the duel is the most audible
     single change. A bus tree with the lines keying a real sidechain and a master limiter, 3-5 h. The same event
     mixed three ways (the record narrow and dry, the night with the room's own sound), 3-4 h: theme.

## Animation (the whole of `ACAnim.cpp` read)
122. **Where the pops come from:** the idle, gait, stroll and held clips wrap with a plain modulo (lines 527, 633,
     637, 677, 516, 520, 545), and the breathing overlay adds a jump to every held stance at the idle's wrap. The
     loop-closing sampler already exists at 613-630: use it at those lines (1-2 h; a fix).
123. **A spring on the head's look** (lines 1024-1026; half-life 0.10-0.15 s): attention instead of tracking (1 h).
124. **Is a blow's wind-up hidden?** Every change cross-fades from a frozen snapshot of the old pose, so with
     `ac.BlendFloor` at 0.16 the first 0.16 s of each blow plays under part weight. One recording at 0.16 and one
     at 0.06 for blows only settles it (30 min, no code).
125. **The hall's hundred are one man:** a random start, a play rate of 0.92 to 1.08, two tints (30-60 min). The lane's.
126. **Life in a held pose:** a slow shift of weight every three to six seconds and a drift of the head under a
     degree and a half, in the overlay at 674-685: the court, the dock, the kneeling (1-2 h).
127. **Larger:** a decaying offset at each change in place of the frozen cross-fade (4-8 h; every body, so his
     play first); feet pinned at their contacts for walk, limp and idle (4-10 h); a directional flinch (4-8 h);
     hair and coat bones with a post-process animation graph (6-12 h a family).

## Camera and post
128. **Check one frame: the reel grade's white balance may be backwards** (checked in the code:
     `ACDirector.cpp:2194` court 7300 for "cooler", `:2209` fire 5800 for "warmer"; in the engine's default mode
     a higher value is a warmer picture; `ACSettings.cpp:821` the same way). A fix if the frame shows it.
129. **The shake is sines** (`ACPlayer.cpp:606-624`): noise in place of the sines, mostly rotation, roll capped at
     two degrees, none in the first 150 ms after a cut (1 h). And the engine's arm snaps the camera back out in one
     frame: in at once, out eased (A3, the camera at walls).
130. **Nothing sets the shutter:** motion blur is 0 globally and 0.5 from the menu, with no target frame rate or
     maximum. And no shot uses the lens's own traits (blade count, squeeze, fringe, flare): absent by search.
131. **Larger:** two cuts of one scene on screen at once, the court's and his, from scene captures (2-3 days; the
     strongest theme idea in the camera notes); a framing camera for duels that biases and never takes his yaw
     (1.5-2 days); a capture rig for the video without Sequencer (1 day).

## Effects and materials (`make_fx.py` read)
132. **At the film's exposure 32 is white and 5.76 is mid grey** (from the engine's exposure code): the flame at
     about 20 and the flash at 60 sit right. Bloom has no threshold, so halos grow with everything bright; a
     threshold of about 1 keeps them to the sparks and the flash (10 min and a look).
133. **The sparks freeze with the blow** (the freeze is global time dilation): spawned on their own with a custom
     dilation they keep flying through it (1 h, test first). The muzzle flash is long by the sourced two frames
     (lines 260-261; 10 min). The blade's ribbon: tessellation, UVs by length, a width curve (lines 425-446; 45 min).
134. **Flicker and a fine gate weave,** the two cheapest film artefacts, in one post material after the tone curve
     (1-2 h): the night is a print, the court a record. Weave must stay under the tone note's "no jitter": his eye.
135. **Larger:** the fire as one driven value (spread, window glow, lamps, smoke, embers; 4-8 h); rain running on
     the pane with the moving light (3-5 h); night windows with rooms behind them from the engine's own
     interior-cubemap function (3-5 h).

## The HUD and the settings (every text measured from the font files; calculated, not from a frame)
136. **Subtitles run about 70 characters a line and drop to 2.4-3.6:1 over a lit shot.** The published norm is
     about 42 characters, two lines, a constant dark backing (alpha 0.35-0.55). `ACHUD.cpp:363, 764-773` (1.5 h;
     a fix: a judge with the sound low reads these).
137. **Eleven texts are under 18 px at 1080p and seven roles on the settings sheet miss 4.5:1** (1.8-4.0:1). The
     lines are listed in the notes (2 h).
138. **The health strip idles at alpha 0.28 in a fight** (`ACHUD.cpp:797`); a controlled study found health read
     best plainly on the HUD. Full strength in fights, faded only in cut-scenes (1 h; his steer was minimal, so
     his call).
139. **The prompts are keyboard words on a pad.** No device detection anywhere; the engine's input-device
     subsystem gives the last device used without Common UI. Generic drawn glyphs, no platform art (5-8 h).
140. **Missing from the settings:** vibration and screen-shake sliders, a press-for-hold choice (the match), a
     revert countdown after a display change, a subtitle backing and speaker names (the code for names exists,
     off at `ACHUD.cpp:377`).
141. **Larger:** an end-of-run record in the court's type (takes, burnt frames, parries, time; 5-8 h); rolling
     credits with who did what and the tools (5-8 h; Glass Box).

## The words (`SCRIPT.md`, the storyboard and the lines in the build read; rewrites in the notes are the researcher's)
142. **Two facts disagree between the build and the older documents:** Axon is Vee's brother in the build (and by
     his decision) and Clyde's in older text; count four says "same night" where the older script has nine days.
     The page, the dev log and the entry form must say what the build says (20 min; a fix).
143. **Listen to all 51 voice clips once for direction text spoken aloud** (a generator reading its own stage
     direction): 60 min, a fix where found.
144. **The restraint is said three times** (his line, the HUD's "He will not.", the pencilled note): once is
     stronger. And five of his bedroom pleas carry nothing new: two lines and breath (45 min; his call, his words).
145. **"Some of it was only me." gets two or three seconds of room tone either side** (20 min). "There you are."
     as a deliberate return: warm in the kitchen, flat in the bedroom (45 min, two takes).
146. **The returned court lines that do change meaning in the night** (the researcher's reading, for the video's
     cut and the page): "I meant everything I said. Everything."; "I'll tell them anything you want."; "There you
     are."; "They rang before you were home."; "nineteen years of age" against "He's only a boy"; "Venetia"
     against "Vee".
147. **Larger:** the judge's voice carried over the first frames of the night and the night's air under the last
     of the court (2-3 h; the same thing as 119); the court's voice taken out of the night entirely until the plea
     (3-4 h; a mix decision); a timecode that keeps running past where the court cut (4-8 h; the researcher found
     no game that does it); names as an edit: the record's names beside the family's on the last card (2-3 h).

## Considered and dropped
- **"As charged" is not a legal plea** (the story researcher, who offers "Guilty, or not guilty?" before it): true,
  and it is the title and his line. It stays unless he says otherwise.
- **"The marker font and boiling strokes are still in"** (the HUD researcher): checked. The face is declared and
  the stroke code remains, but the notes are set in the carved and typed faces (`ACWorkprint.cpp:39`) and held
  still. Dead code, not a breach of the tone note.
- **Moving the player's camera to the Gameplay Cameras plugin; Motion Warping; the Mover plugin:** beta or
  experimental in 5.9, and Motion Warping needs the root motion this project discards on purpose.
