# What our combat is (proposal, 2026-11-13 afternoon, waiting for the human's yes)

Written after the human said the combat "has no identity" (his answers are in DEVLOG, Nov 13, "Combat: what is it").

## In one line
**A bullet kills. He is the one man who can cut a bullet out of the air.**

Everything follows from that. Guns are not a damage number; they are death, for everyone with a face and a gun.
The knife is his answer to a gun, not a sword duel. The difficulty is staying out of a line of fire while
something with a blade presses him, and the reward is turning their weapon back on them.

How it shows the theme (Director's Cut): a perfect cut of a bullet holds the frame, like a film stopped on one
frame; the court's version calls it murder, the playable version shows a man answering what comes at him.

## The rules (every fight)
1. **Shots.** One of his bullets kills any armed enemy who is not guarding (the faceless, the brother). He takes
   three hits before a take is lost; a lost take restarts the fight, not the film.
2. **Gunmen show their aim.** A thin red line from the muzzle to where they aim, visible from any camera,
   tightening for about 0.7 s, then a flash and the shot. Three answers, all the player's choice:
   - step out of the line (Space);
   - put cover or another body in the line (they will not fire through their own);
   - right mouse as the flash comes: the knife cuts the bullet away. In the last 0.15 s: the bullet goes back
     down its own line and hits the shooter.
3. **Blades press.** Knife fighters walk him down and circle to his side; they do not wait their turn. A blow
   has a wind-up that reads from behind his shoulder: the body draws back, a glint on the blade, a whoosh.
   Right mouse on time knocks the blade aside and leaves the attacker **open for about 1.2 s**.
   Held right mouse is a guard against blades only; it wears.
4. **Left mouse at an open enemy within two metres is a takedown, not a shot.** A close finisher with the knife
   or the pistol at point blank. This is where we spend animation: one move per enemy type, the enemy playing a
   matching reaction or fall. Everywhere else left mouse fires.
5. **Every connection is felt.** Hit-stop on everything that lands (cut bullet 80 ms, takedown 150 ms, his hit
   taken 60 ms), a camera kick (a shake, never a cut), the struck body shoved back along the blow, the sparks and
   blood we have, and a sound on every action.
6. **The camera stays his.** Nothing above takes it.

## The three fights
1. **The wife (phase 1).** He will not shoot her (the shot is refused, as now). She presses with the knife:
   strings of two or three, later with a feint (a wind-up she breaks off). His way through: cut her blow aside,
   then left mouse to disarm her (a non-lethal takedown: he turns her wrist, the knife skids away, she shoves off
   and picks it up again). Three disarms and she backs away, and the story moves on.
2. **The brother and the wife (phase 2).** The brother fires from the door with the red line; the wife keeps
   pressing. It is doable because:
   - the brother will not fire through his sister: keep her between you and the line drops (the player sees it);
   - a perfect cut sends his bullet back: he is hit and runs (as the story already has him flee);
   - he may be shot outright if the player finds a line on him.
   Phase 3 (he raises the pistol at her): she now cuts plain shots away as he does. Only a shot fired in the
   second after he has cut her blade aside lands. Cut, then shoot. Short; then the story takes over.
3. **The last charge (the crowd).** Faceless with knives come in waves from all sides; one bullet or one
   takedown each. One or two gunmen with red lines in each wave, so the player has to look up from the blades.
   Six rounds and a fast reload keep a rhythm. A chain of kills inside a few seconds slows time for a breath.
   Release, not a duel.

The roof (if it stays): the same gun rules, the brother among cover, nothing new to build.

## Animation, honestly
- We cannot hand-key extravagant melee well; the Nov 12 keyed blows were rated "god awful".
- **Meshy's animation library** has 154 fighting clips at 3 credits each (about 648 of 1,100 credits left): good
  motion, but a stock library, so a sourced asset (allowed and logged, not scored on visuals).
- **Meshy text-to-motion** makes a new clip from a sentence (3 credits swift, 10 prime): ours and scored, but the
  one blow we tried came back weak and needed retiming.
- Plan: the player's takedowns and the enemies' blows from the library (about 10 clips, about 30 credits);
  one or two signature takedowns from text-to-motion if the library has nothing that fits. Paired, two-body
  takedowns are out of reach in the time: the player plays his move and the enemy plays a matching
  reaction or fall, timed by code. From behind his shoulder that reads as one move.

## Cost
- Code: the aim line, pressing and circling blades, open state and takedown, the hit-feel package, the three
  fights re-set on these rules. About a day of my work (tonight and tomorrow morning), inside the Nov 15 12:00
  freeze, tested by `hand.py` and `motion_probe.py` and then by him.
- Credits: about 30 to 60 Meshy credits.
- Risk: a day of the remaining two. The tag `fallback-nov12-complete` stays the build of last resort.
