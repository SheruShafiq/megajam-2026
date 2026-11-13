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
25. **A death rewinds the recording (D, 1 h).** No fade to black: the picture tears sideways, the timecode runs
    backwards for half a second, a slate reads the take, and he is back. A retake is "that is not how it went".
26. **Doorways that swallow the light (D, 1 h).** Where the game must move him between sets (the stair hut to the
    roof), the picture darkens with his own steps toward the door and opens with his steps out. No timed fade,
    his feet never stop, and he can step back.
27. **A match cut for count one (D, 1-2 h).** The gavel coming down and the pistol's hammer in the same place in
    the frame, the same size, the same direction. One, placed by measurement, on the most important cut.

## The start
28. **The loading graphic is a film leader (D, 1.5-2 h).** A ring, a sweeping hand, numerals in our own lettering,
    scratches, a projector's hum: the sweep is the real load. On two, one frame of tone and black; then the
    murmur, then the gavel. Drawn in code, so it is ours. Used twice: at launch, and again at "let the record show
    that the recording is played in full", where the same leader counts into the night. The wait becomes the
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
