"""Generate the game's sound, one attempt per named place, and make it engine-ready.

  python AsCharged/Scripts/gen_sounds.py [--only parry,court] [--kind sfx|loop|music|voice] [--dry-run]

Every sound is one fal job sent through tools/fal.py, so the spend guard and the job log apply:
  sfx    ElevenLabs sound effects, $0.002 a second           -> mono WAV, silence trimmed
  loop   the same endpoint, 15 s of room tone                -> stereo WAV, its end cross-faded into its start
  music  Google Lyria 3.5, $0.10 a track                     -> stereo WAV, cross-faded to loop
  voice  ElevenLabs speech v4, $0.08 per 1000 characters     -> mono WAV, trimmed
A sound that already exists is never generated again: to replace one, delete its folder on purpose.
The file as generated is kept beside its prompt; the WAV for import goes to AsCharged/SourceAudio/.
A file that comes back silent is flagged and not converted. Written during the jam (2026-11-12).
"""
import argparse
import glob
import json
import os
import re
import subprocess
import sys
import wave

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
SFX = "elevenlabs/sound-effects/v3"
MUSIC = "google/lyria-3.5"
VOICE = "elevenlabs/tts/eleven-v4"
JUDGE = "Bill"   # the voice of the court: one older, level voice for every line it speaks

# name: (kind, place in the game, seconds (sfx, loop) or 0, prompt or spoken text)
SOUNDS = {
    # Nov 13, 15:50, the human playing the practice room: "the biggest gap in combat is lack of good sfx". One
    # thud served every hit, a sword whoosh served a knife, the parry was a small click. Now each landing has its
    # own sound and two or three takes (UACSoundBank::Play picks name, name_2, name_3 at random). The weak takes
    # are kept in generated/fal/sfx_*_v_nov13_weak.
    # Second set the same day (the human: "very quiet and doesn't sound great"): the first was a thin click and ring;
    # kept in generated/fal/sfx_parry*_v_nov13b_thin (and a repeat of it, _v_nov13c_repeat).
    # Nov 13, the human: "we need varying gunshots sfx" (the sound bank picks a take at random).
    # Nov 13 night, his note 11: the court's exhibits want a heavier, dramatic shot than the fight's pistol (Axon's
    # exhibit fires it; Vee's exhibit ends on it as the cut lands, implied).
    "exhibit_shot": ("sfx", "the court's exhibits: the one shot, heavy and dramatic", 2.0, "One single heavy cinematic revolver gunshot in a large empty room at night: a deep powerful boom with a hard crack on top, a low rumbling tail that rolls away, dramatic film trailer impact, no voices, no music"),
    "pistol_2": ("sfx", "the accused's pistol shot (take two)", 1.5, "A single loud pistol gunshot fired indoors in a large bare room, sharp crack with a short room tail, no voices"),
    "pistol_3": ("sfx", "the accused's pistol shot (take three)", 1.5, "A single loud pistol gunshot fired indoors in a large bare room, sharp crack with a short room tail, no voices"),
    "parry_heavy_2": ("sfx", "the heavy blow knocked away (take two)", 1.6, "A heavy steel blade slams into a knife held to block it: a huge punchy metallic clang with a low thump under it, a grinding scrape and a ringing tail that fades, close, cinematic, no voices"),
    "parry_heavy_3": ("sfx", "the heavy blow knocked away (take three)", 1.6, "A heavy steel blade slams into a knife held to block it: a huge punchy metallic clang with a low thump under it, a grinding scrape and a ringing tail that fades, close, cinematic, no voices"),
    "parry_2": ("sfx", "her blow knocked away by his knife (take two)", 1.2, "Cinematic blade clash impact: a huge loud sharp steel clang with a heavy low punch under it, a bright metallic shing and a short ringing tail, powerful, close, no voices"),
    "parry_3": ("sfx", "her blow knocked away by his knife (take three)", 1.2, "Cinematic blade clash impact: a huge loud sharp steel clang with a heavy low punch under it, a bright metallic shing and a short ringing tail, powerful, close, no voices"),
    "swing_2": ("sfx", "a blade cutting the air as a blow starts (take two)", 0.7, "A short knife slashed fast through the air once: a quick sharp thin whoosh, close and dry, no impact, no voices"),
    # The first wording (a punch on a man's chest) was refused by the content checker twice; reworded as foley.
    "hit_2": ("sfx", "a blow landing on the accused (take two)", 0.7, "Foley impact: a heavy fist thumping a thick padded wool coat, one deep punchy low thud with a slap of cloth, close and dry, cinematic, no voices"),
    "cut": ("sfx", "his knife or her blade landing on an enemy body", 0.8, "A knife slash landing on a man in a heavy wool coat: a fast sharp cloth rip with a punchy meaty thump under it, close and dry, cinematic, no voices, no gore"),
    "cut_2": ("sfx", "his knife or her blade landing on an enemy body (take two)", 0.8, "A knife slash landing on a man in a heavy wool coat: a fast sharp cloth rip with a punchy meaty thump under it, close and dry, cinematic, no voices, no gore"),
    "cut_3": ("sfx", "his knife or her blade landing on an enemy body (take three)", 0.8, "A knife slash landing on a man in a heavy wool coat: a fast sharp cloth rip with a punchy meaty thump under it, close and dry, cinematic, no voices, no gore"),
    "bullet_hit": ("sfx", "his bullet landing on a body", 0.7, "A bullet striking a man's body through a heavy coat: one hard punchy thwack with a dull deep thud, close and dry, cinematic, no gunshot, no voices, no gore"),
    "bullet_hit_2": ("sfx", "his bullet landing on a body (take two)", 0.7, "A bullet striking a man's body through a heavy coat: one hard punchy thwack with a dull deep thud, close and dry, cinematic, no gunshot, no voices, no gore"),
    # Knives since the evening of Nov 12 (the first two were a sword on a wooden scabbard: generated/fal/sfx_parry_v1_scabbard).
    "parry": ("sfx", "her blow knocked away by his knife (one of three takes, picked at random)", 1.2,
              "Cinematic blade clash impact: a huge loud sharp steel clang with a heavy low punch under it, a bright metallic shing and a short ringing tail, powerful, close, no voices"),
    "parry_heavy": ("sfx", "the last or the heavy blow of an exchange, knocked away", 1.6,
              "A heavy steel blade slams into a knife held to block it: a huge punchy metallic clang with a low thump under it, a grinding scrape and a ringing tail that fades, close, cinematic, no voices"),
    # First attempt (0.6 s) came back silent (peak -58 dBFS); kept in generated/fal/sfx_swing_silent. Asked again, longer.
    "swing": ("sfx", "a blade cutting the air as a blow starts (one of two takes)", 0.7,
              "A short knife slashed fast through the air once: a quick sharp thin whoosh, close and dry, no impact, no voices"),
    "tell": ("sfx", "the glint: the instant before her blow lands", 0.5,
             "A very short high metallic shing, a blade edge ringing as it turns, quick and bright, close and dry, no voices"),
    "hit": ("sfx", "a blow landing on the accused (one of two takes)", 0.7,
              "Foley impact: a heavy fist thumping a thick padded wool coat, one deep punchy low thud with a slap of cloth, close and dry, cinematic, no voices"),
    "pistol": ("sfx", "the accused's pistol shot", 1.5,
               "A single loud pistol gunshot fired indoors in a large bare room, sharp crack with a short room tail, no voices"),
    "step": ("sfx", "the accused's footstep on a wooden floor", 0.5,
             "A single heavy leather boot footstep on an old wooden floor, close and dry, no voices"),
    "gavel": ("sfx", "the judge's gavel: every hard cut in court", 1.6,
              "A single wooden judge's gavel strike on a sound block in a large quiet courtroom, heavy and final, with a short hall echo, no voices"),
    # Nov 14 (his notes 22 and 38): the room answers a shot; the washstand.
    "lamp_burst": ("sfx", "a lamp shot out: the bulb and its glass shade burst, the light dies", 1.2,
                   "A glass lamp shade and light bulb shattered by a bullet indoors: a sharp pop, glass bursting and tinkling onto a wooden floor, a short electrical fizz, no voices"),
    "tap_run": ("sfx", "the washstand's tap turned on, water running into the basin", 4.0,
                "An old brass tap squeaks open and water runs into a porcelain washbasin for a few seconds, then is turned off, quiet bedroom, no voices"),
    "phone_ring": ("sfx", "the hall telephone, heard from upstairs while he washes", 7.0,
                   "An old mechanical bell telephone ringing three times in a hallway downstairs, heard through a closed door and a wooden floor, muffled, then silence, no voices"),
    "stair_creak": ("sfx", "one tread of the stair taking a weight", 1.5,
                    "A single creak of an old wooden stair tread under a slow careful footstep, close, quiet house, no voices"),
    "roof_fall": ("sfx", "Axon going over the roof's edge, heard in the dark", 3.0,
                  "A man falling from a rooftop at night: a short sharp gasp, the rush of air as he drops away, then a single dull impact far below on a wet street, distant, no screaming"),
    "stamp_thud": ("sfx", "the court's rubber stamp on paper", 1.2,
                   "A single heavy rubber stamp pressed hard onto paper on a wooden desk, one dull thud, close, no voices"),
    "wax_squeak": ("sfx", "a grease pencil marking film", 1.0,
                   "A single quick stroke of a wax grease pencil across a plastic film surface, a short soft squeak, close, no voices"),
    "splice_chop": ("sfx", "a film splicer's blade coming down", 1.0,
                    "A film splicer's guillotine blade chopping down through film stock, one sharp metallic chop and click, close, no voices"),
    "burn_sizzle": ("sfx", "film burning in the projector gate", 2.0,
                    "Film stock catching fire in a projector gate, a quick crackling sizzle that flares and dies, close, no voices"),
    "clock_tick": ("sfx", "the kitchen's wall clock", 6.0,
                   "An old wall clock ticking steadily in a quiet kitchen, close, no voices, no music"),
    "car_wet": ("sfx", "a car passing in the street below after rain", 5.0,
                "A single car passing slowly on a wet street at night, tyres hissing on the wet road, heard from inside a house through a closed window, distant, no voices"),
    "gutter_drip": ("sfx", "rainwater dripping from a gutter outside the bedroom window", 6.0,
                    "Slow drips of rainwater falling from a gutter onto a stone sill outside a window at night, quiet, no voices"),
    "simmer": ("sfx", "a pot simmering on the kitchen stove", 6.0,
               "A pot of stew gently simmering on an old gas stove, soft bubbling and a low gas flame hiss, quiet kitchen, no voices"),
    "jug_pour": ("sfx", "water poured from a jug into the washstand's bowl", 3.0,
                 "Water poured from a china jug into a porcelain wash bowl, a steady pour then a few drips, quiet bedroom, no voices"),
    "splash": ("sfx", "water splashed on a face at a washbasin", 1.5,
               "Cupped hands splashing water onto a face over a porcelain washbasin, two splashes, drips, quiet room, no voices"),
    # First attempt (0.6 s) came back silent too; kept in generated/fal/sfx_slate_silent. Asked again, longer.
    "slate": ("sfx", "the clapperboard when a take ends and the next begins", 1.0,
              "A film clapperboard clap: two wooden sticks snap together once, loud and sharp, close and dry, no voices"),
    # First attempt (1.8 s) was a faint scrape with one click at the very end; kept in generated/fal/sfx_draw_weak.
    "draw": ("sfx", "the sword leaving the scabbard: the turn of the duel", 2.5,
             "A sword being unsheathed fast: one loud bright metallic shing, a rising scrape of steel that rings out and fades, close and dry, no voices"),
    "ricochet": ("sfx", "a bullet turned aside by his guard", 1.0,
                 "A bullet ricocheting off steel: a sharp metallic ping with a short falling whine, close and dry, no voices"),
    # The pistol fight (Nov 12, evening; the human: "Sound effects are much needed").
    "whizz": ("sfx", "a bullet that misses him: he stepped out of its line", 1.0,
              "A single bullet passing very close to the ear: a sharp snap and a quick falling whine, close and dry, no gunshot, no voices"),
    "reload": ("sfx", "the accused reloading his pistol", 1.8,
               "A pistol reloaded quickly: the empty magazine drops out, a full magazine is pushed in with a solid click, the slide is racked once, close and dry, no gunshot, no voices"),
    "dry": ("sfx", "the trigger pulled on an empty pistol", 1.0,
            "A pistol hammer falling on an empty chamber: one small dry metallic click, close and dry, no gunshot, no voices"),
    "thud_wood": ("sfx", "a bullet stopped by cover: a chimney, a wardrobe, a door frame", 1.0,
                  "A single bullet hitting a thick wooden plank at close range: one short hard crack and a spray of splinters, close and dry, no gunshot, no voices"),
    "cloth": ("sfx", "the accused stepping fast out of a line of fire", 1.0,
              "A man in a heavy suit jacket sidestepping fast once: a quick rustle of cloth and one leather shoe scuffing a floor, close and dry, no voices"),
    "casing": ("sfx", "a spent shell landing after each of his shots", 1.2,
               "A single small brass pistol shell casing drops and bounces twice on a wooden floor, light bright tinkling, close and dry, no gunshot, no voices"),
    "door": ("sfx", "the bedroom door thrown open: his brother comes in", 1.4,
             "A wooden bedroom door thrown open hard: the handle turns, the door swings and knocks once against a wall, close, a small room, no voices"),
    "slow": ("sfx", "the frame holds: time slows for a beat after a bullet is knocked away or slipped", 1.2,
             "A short soft low whoosh that falls in pitch, as if the air slowed down, then silence, subtle, no music, no voices"),
    "gallery": ("sfx", "the public gallery murmuring: the film's first seconds, a court session already running", 9.0,
                "A crowded old courtroom public gallery murmuring: many low voices talking over each other, indistinct, no clear words, a cough, shuffling feet, benches creaking, reverberant stone room, no music"),
    "kneel": ("sfx", "a body going down on its knees: her guard breaking, each figure of the last charge", 1.0,
              "A body dropping to its knees on a wooden floor: two dull thumps and a rustle of cloth, close and dry, no voice"),
    # Nov 13 afternoon, after the human's "a lot of things happen with zero sfx": deaths and the guard were silent.
    "fall": ("sfx", "a body falling full length to the floor: every death in a fight, his and theirs", 1.2,
             "A grown man collapsing full length onto a wooden floor: one heavy dull body thud, a softer second knock, a rustle of clothes settling, close and dry, no voice, no music"),
    "guard": ("sfx", "his knife snapped up into a guard (right mouse), every time it goes up", 1.0,
              "A small knife flicked up quickly in a hand: a sharp short rustle of a coat sleeve and a tiny light steel whisper, very close and dry, no impact, no ring, no voices"),
    # Nov 13 afternoon, the SFX session's inventory (DEVLOG): what still happened in silence.
    "step_stone": ("sfx", "a leather shoe on stone: the court, the dream hall, the practice room", 0.6,
                   "A single leather dress shoe footstep on a polished stone floor in a large hall, crisp heel click, close, a little room, no voices"),
    "step_roof": ("sfx", "a shoe on the roof (remade Nov 13: the first was harsh and loud; kept as sfx_step_roof_v_nov13_harsh)", 0.5,
                  "A single soft leather shoe footstep on a flat gravel and tar rooftop, a gentle low gritty crunch, quiet and close, no echo, no voices"),
    "step_wood2": ("sfx", "a second take of the wooden step, alternated with the first", 0.6,
                   "A single leather shoe footstep on old wooden floorboards, a soft knock and a faint creak of the board, close and dry, no voices"),
    "casing_stone": ("sfx", "his spent shell landing on the roof's tar and stone", 1.2,
                     "A single small brass pistol shell casing drops and bounces twice on a concrete floor, bright metallic tinkle, close and dry, outdoors, no gunshot, no voices"),
    # Nov 14 night (claude-side): more takes of the sounds heard most often that had one (the bank picks name, name_2,
    # name_3 at random, never the same twice running): footsteps on stone and the roof, the bullet's near miss and
    # ricochet, the casing, the fall. Same places, the prompt varied a little so each take is its own.
    "step_stone_2": ("sfx", "a leather shoe on stone (take two)", 0.6,
                     "A single leather dress shoe footstep on a polished marble floor in a large hall, a softer heel and sole, close, a little room, no voices"),
    "step_stone_3": ("sfx", "a leather shoe on stone (take three)", 0.6,
                     "A single leather shoe footstep on a stone floor in a large quiet hall, a firm heel tap with a faint scuff, close, a little room, no voices"),
    "step_roof_2": ("sfx", "a shoe on the roof (take two)", 0.5,
                    "A single soft leather shoe footstep on a wet flat tar rooftop with a little grit, a gentle low crunch, quiet and close, no echo, no voices"),
    "step_roof_3": ("sfx", "a shoe on the roof (take three)", 0.5,
                    "A single quiet leather shoe step on a gravel rooftop, a short soft gritty scrape, close, outdoors, no echo, no voices"),
    "ricochet_2": ("sfx", "a bullet turned aside by his guard (take two)", 1.0,
                   "A bullet ricocheting off a heavy steel blade: a full, solid metallic clang-ping with weight and a short falling whine, close and dry, no gunshot, no voices"),
    "whizz_2": ("sfx", "a bullet that misses him (take two)", 1.0,
                "A single bullet flying past very close to the head: a fast crack and a short whistling whine that falls away, close and dry, no gunshot, no voices"),
    "casing_2": ("sfx", "a spent shell landing after each of his shots (take two)", 1.2,
                 "A single small brass pistol shell casing falls onto a wooden floor, one bright clink and a quick rolling rattle, close and dry, no gunshot, no voices"),
    "fall_2": ("sfx", "a body falling to the floor (take two)", 1.2,
               "A man falling heavily onto old floorboards: a deep dull body thump, an elbow knocking the boards, cloth settling, close and dry, no voice, no music"),
    # Ideas 18 and 19 (claude-side, Nov 14 night). 18: a tone that rises for as long as a gunman's aim line tightens
    # (the game stretches or cuts it to the aim time) and stops on the flash. 19: one felt piano note; each cut he
    # makes in the duel plays the next note of a phrase in the duel piece's key (A major / F# minor, measured), pitched
    # from this one; the phrase is in Handoff/sound/cut_phrase.json.
    # "aim_tone" was asked once (Nov 14 night): it came back a flat, shrill 4 kHz tone that only grows louder, not a
    # riser; kept in generated/fal/sfx_aim_tone. Idea 18 is better made in the engine: a MetaSound oscillator ramped over the aim time.
    "piano_note": ("sfx", "one note of the phrase his cuts play in the duel (idea 19)", 3.0,
                   "A single soft note on a felt upright piano, the A below middle C, played once and left to ring and fade naturally, close, intimate, dry room, no other notes, no music, no voices"),
    "cock": ("sfx", "the pistol's hammer drawn back: the court's first fragment, and both endings", 0.8,
             "A pistol hammer cocked back slowly: one firm mechanical double click of steel, very close and dry, no gunshot, no voices"),
    "holster": ("sfx", "the pistol drawn from leather: he raises it", 1.0,
                "A heavy pistol pulled quickly out of a stiff leather holster: a short leather scrape and a light metal tick, close and dry, no gunshot, no voices"),
    "knife_draw": ("sfx", "the knife taken up at the start of a fight", 1.0,
                   "A small steel knife drawn quickly from a leather sheath: a short bright metallic slide, close and dry, no ring, no voices"),
    "ignite": ("sfx", "the house catching fire: the press that lights it", 3.0,
               "Fire catching all at once in a room: a deep soft whoomph as flames rush up curtains and wood, then roaring crackle, close, no explosion, no voices, no music"),
    "gallery_react": ("sfx", "the gallery answering the fourth count and the plea", 4.0,
                      "A courtroom public gallery reacting in shock: a sharp collective intake of breath, then a low uneasy murmur that rises and is hushed, many people, indistinct, no clear words, reverberant stone room, no music"),
    "flee": ("sfx", "the brother running off across the roof when he is hurt", 2.5,
             "One man running away fast across a flat gritty rooftop, quick footsteps fading into the distance, outdoors at night, no voices, no music"),
    "chair": ("sfx", "the brother leaning back in his kitchen chair", 1.0,
              "A wooden kitchen chair creaks as a man leans back in it, one short scrape of a chair leg on a wooden floor, close and dry, no voices"),

    # The last charge, the 114 (lane/charge, Nov 14): the percussion that answers the chain, one hit a kill.
    "charge_drum": ("sfx", "the 114: a drum on every kill, pitched up as the chain grows", 1.0,
                    "One single huge deep cinematic war drum hit in a big dark hall, a hard punchy low attack and a short booming room tail, no music, no voices"),
    "charge_drum_2": ("sfx", "the 114: a drum on every kill (take two)", 1.0,
                      "One single huge deep cinematic war drum hit in a big dark hall, a hard punchy low attack and a short booming room tail, no music, no voices"),
    "charge_drum_3": ("sfx", "the 114: a drum on every kill (take three)", 1.0,
                      "One single huge deep cinematic war drum hit in a big dark hall, a hard punchy low attack and a short booming room tail, no music, no voices"),
    "charge_boom": ("sfx", "the 114: every tenth kill of a chain, and the last of the hundred and fourteen", 2.5,
                    "One enormous cinematic trailer impact: a sub-bass boom with a metallic slam and a long dark rumbling tail, no music, no voices"),
    "charge_lamp": ("sfx", "the 114: a hall lamp dying behind him", 1.5,
                    "A big old theatre stage light switched off: an electrical crackle and fizz, a heavy relay clunk, the hum cutting out, in a large empty hall, no voices"),
    "charge_lamp_2": ("sfx", "the 114: a hall lamp dying behind him (take two)", 1.5,
                      "A big old theatre stage light switched off: an electrical crackle and fizz, a heavy relay clunk, the hum cutting out, in a large empty hall, no voices"),
    "charge_firm": ("loop", "the 114: the firm talking among themselves before he comes in (cut dead by the first kill)", 15.0,
                    "A large dark hall full of men and women in suits talking low among themselves after hours, many indistinct voices, one short laugh, a glass set down, slow footsteps, smoke and murmur, reverberant stone room, no music, no clear words"),
    "charge_sawnoff": ("sfx", "the 114: a sawn-off shotgun fired, his or the firm's", 1.6,
                       "One single sawn-off double barrel shotgun blast fired indoors in a big stone hall: an enormous booming roar with a hard punch, a scatter of pellets and a long rolling echo, cinematic, no voices"),
    "charge_sawnoff_2": ("sfx", "the 114: a sawn-off shotgun fired (take two)", 1.6,
                         "One single sawn-off double barrel shotgun blast fired indoors in a big stone hall: an enormous booming roar with a hard punch, a scatter of pellets and a long rolling echo, cinematic, no voices"),
    "charge_sawnoff_take": ("sfx", "the 114: he takes a sawn-off off the floor", 1.0,
                            "A double barrel shotgun snapped shut: a heavy metallic break-action clack and two shells clicking home, close and dry, no voices"),
    "charge_sword_take": ("sfx", "the 114: he takes a sword off the floor", 1.2,
                          "A steel sword lifted from a stone floor and turned in the hand: a bright ringing metallic shing with a long shimmer, close, cinematic, no voices"),
    "charge_swing": ("sfx", "the 114: his sword cutting the air", 0.8,
                     "A heavy sword swung very fast through the air once: a deep powerful whoosh with a sharp edge whistle, close, cinematic, no impact, no voices"),
    "charge_swing_2": ("sfx", "the 114: his sword cutting the air (take two)", 0.8,
                       "A heavy sword swung very fast through the air once: a deep powerful whoosh with a sharp edge whistle, close, cinematic, no impact, no voices"),
    "charge_slice": ("sfx", "the 114: his sword landing on a body", 0.8,
                     "A sword slash landing on a man in a heavy coat: a sharp fast cloth tear with a heavy dull thump under it and a short metallic ring, close and dry, cinematic, no gore, no voices"),
    "charge_slice_2": ("sfx", "the 114: his sword landing on a body (take two)", 0.8,
                       "A sword slash landing on a man in a heavy coat: a sharp fast cloth tear with a heavy dull thump under it and a short metallic ring, close and dry, cinematic, no gore, no voices"),
    "charge_skewer": ("sfx", "the 114: the thrown sword takes a body with it", 0.8,
                      "A thrown sword punching through a heavy wool coat: a fast hard thud with a cloth rip and a metallic scrape, close, cinematic, no gore, no voices"),
    "charge_thunk": ("sfx", "the 114: the thrown sword sticks in a pillar", 1.4,
                     "A thrown sword slamming point first into a thick wooden pillar: a huge hard thunk, the blade quivering with a ringing metallic twang that fades, big hall, no voices"),
    "charge_clonk": ("sfx", "the 114: an empty shotgun thrown into a man", 0.8,
                     "A heavy empty shotgun thrown hard into a man: a solid wooden and metal clonk on a body, a grunt-free dull thud, then the gun clattering on a stone floor, close, no voices"),
    # His play (Nov 15, 02:40): the dash should "auto zoom straight to them regardless of distance" with "cool sfx";
    # "a cool down based little super attack"; and the throw's sound "needs to be much better".
    "charge_flash": ("sfx", "the 141: he crosses the hall to one of them in an instant", 1.2,
                     "A sudden razor-sharp whoosh as a figure crosses a room in an instant, a blade ringing as it is drawn mid-air, a hard air-tear at the end, cinematic action, no music, no voices"),
    "charge_super": ("sfx", "the 141: time slows and he goes through eight of them", 2.0,
                     "Time slowing down: a deep sub-bass swell that sucks the air out, a heartbeat thump, a long reversed whoosh, cinematic slow motion, no music, no voices"),
    "charge_throw": ("sfx", "the 141: the katana thrown, spinning through the air", 1.4,
                     "A sword thrown hard and spinning end over end through the air, a fast rhythmic whirring whoosh that passes by, metallic hum, no music, no voices"),
    # His play (Nov 15, ~15:10): the Q fury "isn't as grand as I was hoping for, visually, SFX or animation". Now a held
    # breath: time stops, each of them is marked, he goes through them all, his blade goes home, and they fall at once.
    "charge_fury_in": ("sfx", "the 141: Q, time stops dead in the hall", 2.0,
                       "A cinematic time-freeze hit: a massive deep sub-bass boom with a sharp glassy crack on top, then a thin high ringing tone hanging in a sudden vacuum of silence, no music, no voices"),
    # first take (0.5 s) came back silent; kept in generated/fal/sfx_charge_fury_mark_silent. Asked again, longer.
    "charge_fury_mark": ("sfx", "the 141: Q, each of them marked in turn while time stands still", 1.0,
                         "A single crisp bright metallic ting, a steel sword blade struck once lightly, short clear ring that fades fast, close, no voices"),
    "charge_fury_fall": ("sfx", "the 141: Q, his blade goes home and every one he passed falls at once", 2.5,
                         # first prompt (with the falls in it) was refused by the content checker; the falls are the game's own
                         "A huge cinematic sword release: one long bright blade ring that bursts open into a deep heavy boom and a rolling low rumble, no music, no voices"),
    "charge_sheath": ("sfx", "the 114: the line his dash cut falls, and his blade goes home", 1.0,
                      "A sword blade sliding fast into a wooden scabbard and locking home with one sharp hard click, close and dry, no music, no voices"),
    "charge_return": ("sfx", "the 114: a bullet cut out of the air and sent back down its line", 1.2,
                      "A bullet struck by a steel blade: a sharp bright metallic ping and a fast whip crack zipping away, then a dull distant thud, close, cinematic, no voices"),

    "amb_court": ("loop", "the court's room tone, under every court scene", 15.0,
                  "Room tone of a large quiet stone courtroom: a faint air hum, a distant cough, one chair creak, a page turned, hushed and still, no speech"),
    "amb_home": ("loop", "the kitchen, under the warm minute", 15.0,
                 "A quiet kitchen at night: a pot simmering softly on a stove, a wall clock ticking, a faint hum, calm and cosy, no speech, no music"),
    "amb_room": ("loop", "the bedroom, under the duel", 15.0,
                 # The first one (generated/fal/sfx_amb_room_v1_whine) was two thirds rumble below 80 Hz with a whine at 1.6, 2.4
                 # and 4.4 kHz. On the human's laptop the rumble vanished and the whine stayed: "a bizzare noise always playing".
                 "Very quiet natural room tone of a bedroom at night: soft broadband air, a faint slow clock ticking in another room, the lightest movement of a curtain, no hum, no whine, no ringing tones, no rumble, no speech, no music"),
    "amb_roof": ("loop", "the roof at night", 15.0,
                 "Night wind on a city rooftop: steady low wind, the far hum of traffic below, a loose sheet of metal ticking, no speech, no music"),
    "amb_fire": ("loop", "the house burning behind him", 15.0,
                 "A house on fire close by: steady roaring flames with crackling and popping timber, no voices, no sirens, no music"),
    "amb_dream": ("loop", "the hall of the last charge", 15.0,
                  "A deep ominous drone in a vast empty hall: slow pulsing sub bass and a low breath-like rumble, dark, no melody, no voices"),

    "music_court": ("music", "the court: under the counts", 0,
                    "Instrumental film score cue for a cold courtroom. A low sustained string drone, sparse deep piano notes far apart, a slow muffled timpani pulse, a lot of silence and air. Tense, procedural, patient. No melody, no vocals. 60 bpm, steady from start to end so it can loop."),
    "music_home": ("music", "the warm minute at home, and again over the end card", 0,
                   "Instrumental, intimate and warm. A simple slow melody on a felt upright piano with soft room noise, a few gentle sustained strings underneath. Tender, domestic, a little sad. No drums, no vocals. 70 bpm."),
    "music_duel": ("music", "the duel, all three phases, and the roof", 0,
                   # Nov 12, evening: the first version was taiko, frame drums and wooden clacks at 96 bpm. The human, on
                   # hearing it: "weirdly happy and very japnese??? It's one hell of a sad scene." It is the home theme's own
                   # piano now, breaking.
                   "Instrumental film score cue for a tragic fight between a husband and wife at night. Slow and grieving, never heroic. A felt upright piano plays sparse single notes far apart in a minor key, under a solo cello line that aches and holds long notes. Low sustained strings swell and recede with held dissonance. A very quiet slow pulse like a heartbeat on a muffled bass drum. Intimate, close, restrained, a lot of air. No drum kit, no rhythmic percussion patterns, no folk or ethnic instruments, no brass, no vocals. 58 bpm, steady from start to end so it can loop."),
    "music_charge": ("music", "the last charge", 0,
                     "Instrumental, furious and relentless. Pounding distorted drums, low strings driving in fast repeated notes, heavy brass stabs, a choir of wordless low voices swelling behind. Dark and cathartic. No lyrics. 150 bpm, full intensity from the first bar."),

    "vo_stand": ("voice", "the court's first words", 0, "The accused will stand and hear the charges."),
    "vo_count1": ("voice", "the first count", 0, "Count one. The murder of his wife."),
    "vo_count2": ("voice", "the second count", 0, "Count two. The murder of his brother."),
    "vo_count3": ("voice", "the third count", 0, "Count three. The burning of the house they shared."),
    "vo_seen": ("voice", "the court, before the turn", 0, "The court has seen what it needs to see."),
    "vo_count4": ("voice", "the fourth count", 0, "Count four. The murder of one hundred and fourteen others."),
    "vo_plead": ("voice", "the court's last question", 0, "How does the accused plead?"),
    "vo_ascharged": ("voice", "the accused's only spoken words", 0, "As charged."),
}

# Who speaks a line when it is not the court.
VOICES = {"vo_ascharged": "Brian"}

# Mastering, decided from measurements (tools/audio_check.py), since nobody here can hear:
# every spoken line is brought to the same loudness, so no line is lost under the music and none jumps out.
VOICE_LUFS = -19.0
# Sounds that came back as one spike over a thin body are pushed into a limiter by this many dB,
# which lifts the body and leaves the peak where it was. Measured before: ricochet -27.7 LUFS, fire -32.2.
LIFT_DB = {"ricochet": 8.0, "ricochet_2": 8.0, "pistol": 5.0, "pistol_2": 5.0, "pistol_3": 8.0, "hit": 3.0, "gavel": 3.0, "amb_fire": 10.0}
CEILING_DB = -1.0
# Seconds cut from the front of a sound that answers a key: a press heard 140 ms late feels late (the guard's
# click came at 0.14 s after a rustle). A 15 ms fade-in keeps the cut from clicking.
END_AT = {"piano_note": (0.95, 0.25)}   # (cut at, fade over) seconds: the generator laid a second note at 1.0 s
TRIM_START = {"guard": 0.10, "step": 0.055, "step_roof": 0.020}   # step and roof step: impact at once (Nov 13)


# ---- Nov 13 evening (claude-sound): ideas 16, 20, 42 in IDEAS.md. All three work on the converted WAV, from the files
# already paid for (python gen_sounds.py --remaster --only ...): no generator call, no cost. Judged by measurement only.
# 16. Every one-shot starts on its transient: the first sample within ONSET_DB of the file's own peak, less 5 ms.
ONSET_DB = 40.0
ONSET_DB_IMPACT = {"casing": 30.0, "chair": 24.0, "cloth": 30.0, "cut": 30.0, "cut_2": 30.0, "cut_3": 30.0, "fall": 30.0, "fall_2": 30.0, "casing_2": 30.0}
# Left alone: loops, music, speech lines, and sounds that are meant to build or run on (the crowd, a fire taking, a run).
NO_ONSET_TRIM = {"gallery", "gallery_gasp", "gallery_react", "gallery_stir", "flee", "slow", "ignite", "knife_draw", "reload"}
ONSET_LEAD = 0.005      # kept before the transient
ONSET_MIN_CUT = 0.010   # a lead-in shorter than this is left as it is
ONSET_FADE = 0.002      # fade-in over the cut, against a click

# 20. A stone hall baked into the court's voice, the gavel and the gallery: wet level (linear, against the dry sound)
# and the longest tail kept. The court's scenes wait for a line's file length (ACDirector::After), so a voice's tail
# is kept short; the gavel is not waited for. Written to SourceAudio/hall_tails.json: seconds each file grew.
HALL_RT60 = {"low": 2.6, "mid": 2.1, "high": 0.9}     # seconds, below 400 Hz / to 3 kHz / above
HALL = {  # name: (wet, longest tail in seconds)
    "gavel": (0.65, 2.4),
    "gallery_gasp": (0.25, 1.2), "gallery_react": (0.25, 1.2), "gallery_stir": (0.25, 1.2),
}
for _line in ("vo_stand", "vo_count1", "vo_count2", "vo_count3", "vo_count4", "vo_seen", "vo_plead",
              "vo_c_cleared", "vo_c_where", "vo_c_stand", "vo_c_remain", "vo_c_count1", "vo_c_count2", "vo_c_count3",
              "vo_c_plead1", "vo_c_plead2", "vo_c_record", "vo_m_proceed", "vo_m_ordered", "vo_m_adjourned", "vo_m_recess", "vo_m_resume", "vo_clerk_read", "vo_rec_side", "vo_rec_run", "vo_rec_face"):
    HALL[_line] = (0.55, 1.4)

# 42. Weight under the gavel: a low thump laid under its blow, felt more than heard. A pitched-down sine with a second
# harmonic (a laptop's speakers cannot play 50 Hz; the harmonic is what they play), level against the gavel's peak.
THUMP = {"gavel": dict(f0=95.0, f1=52.0, sweep=0.045, decay=0.075, length=0.32, level_db=-5.0, harmonic_db=-6.0)}


def read_wav(path):
    with wave.open(path, "rb") as w:
        sr, ch = w.getframerate(), w.getnchannels()
        data = np.frombuffer(w.readframes(w.getnframes()), dtype="<i2").astype(np.float64) / 32768.0
    return (data.reshape(-1, ch) if ch > 1 else data), sr


def write_wav(path, data, sr):
    pcm = np.clip(np.round(data * 32767.0), -32768, 32767).astype("<i2")
    with wave.open(path, "wb") as w:
        w.setnchannels(pcm.shape[1] if pcm.ndim > 1 else 1)
        w.setsampwidth(2)
        w.setframerate(sr)
        w.writeframes(pcm.tobytes())


def trim_to_transient(name, wav):
    """Idea 16: cut the lead-in before the first sample within ONSET_DB of the peak, less 5 ms. Returns seconds cut."""
    if name in NO_ONSET_TRIM or name.startswith(("amb_", "music_", "vo_")):
        return 0.0
    data, sr = read_wav(wav)
    if data.ndim > 1 or len(data) == 0:
        return 0.0
    peak = np.abs(data).max()
    first = int(np.argmax(np.abs(data) >= peak * 10 ** (-ONSET_DB_IMPACT.get(name, ONSET_DB) / 20.0)))
    start = first - int(ONSET_LEAD * sr)
    if start < int(ONSET_MIN_CUT * sr):
        return 0.0
    data = data[start:].copy()
    fade = max(1, int(ONSET_FADE * sr))
    data[:fade] *= np.linspace(0.0, 1.0, fade)
    write_wav(wav, data, sr)
    return start / sr


def hall_ir(sr, tail):
    """A synthetic stone hall: a few early reflections and a dense tail that dies faster in the highs. Deterministic."""
    rng = np.random.default_rng(1113)
    n = int((tail + 0.05) * sr)
    t = np.arange(n) / sr
    spec = np.fft.rfft(rng.standard_normal(n))
    freqs = np.fft.rfftfreq(n, 1.0 / sr)
    bands = {"low": freqs < 400.0, "mid": (freqs >= 400.0) & (freqs < 3000.0), "high": freqs >= 3000.0}
    ir = np.zeros(n)
    for band, mask in bands.items():
        part = np.fft.irfft(np.where(mask, spec, 0.0), n)
        ir += part * np.exp(-6.9078 * t / HALL_RT60[band])
    ir[: int(0.020 * sr)] = 0.0                                   # a 20 ms gap before the hall answers
    for when, gain in ((0.034, 0.6), (0.058, 0.5), (0.091, 0.4), (0.127, 0.3)):   # slap off the walls
        ir[int(when * sr)] += gain * np.abs(ir).max() * 4.0
    # nothing under 180 Hz in the wet path, so the hall does not turn the thump or a low voice to mud
    ir = np.fft.irfft(np.fft.rfft(ir) * np.clip((freqs - 120.0) / 120.0, 0.0, 1.0), n)
    ir *= np.clip((tail - t) / 0.3, 0.0, 1.0)                    # the last 0.3 s fades out
    return ir / np.sqrt(np.sum(ir ** 2))


def add_hall(name, wav):
    """Idea 20: dry sound plus the hall's answer; the file grows by the tail. Returns seconds added (0 if not a hall sound)."""
    if name not in HALL:
        return 0.0
    wet, tail = HALL[name]
    data, sr = read_wav(wav)
    if data.ndim > 1:
        return 0.0
    ir = hall_ir(sr, tail)
    n = len(data) + len(ir)
    wet_sig = np.fft.irfft(np.fft.rfft(data, n) * np.fft.rfft(ir, n), n) * wet
    out = np.zeros(n)
    out[: len(data)] = data
    out += wet_sig
    keep = np.nonzero(np.abs(out) > np.abs(out).max() * 10 ** (-55.0 / 20.0))[0]
    out = out[: keep[-1] + 1]
    fade = min(len(out), int(0.05 * sr))
    out[-fade:] *= np.linspace(1.0, 0.0, fade)
    out = out[: len(data) + int(tail * sr)]
    write_wav(wav, out, sr)
    grew = (len(out) - len(data)) / sr
    notes = os.path.join(os.path.dirname(wav), "hall_tails.json")   # seconds each file grew: the driver reads it
    try:
        with open(notes, encoding="utf-8") as handle:
            table = json.load(handle)
    except (OSError, ValueError):
        table = {}
    table[name] = round(grew, 3)
    with open(notes, "w", encoding="utf-8") as handle:
        json.dump(dict(sorted(table.items())), handle, indent=1)
    return grew


def add_thump(name, wav):
    """Idea 42: a short low thump under the blow (the sound starts on its transient, so the thump starts at 0)."""
    if name not in THUMP:
        return False
    cfg = THUMP[name]
    data, sr = read_wav(wav)
    peak = np.abs(data).max()
    n = int(cfg["length"] * sr)
    t = np.arange(n) / sr
    freq = cfg["f1"] + (cfg["f0"] - cfg["f1"]) * np.exp(-t / cfg["sweep"])
    phase = 2 * np.pi * np.cumsum(freq) / sr
    body = np.sin(phase) + 10 ** (cfg["harmonic_db"] / 20.0) * np.sin(2 * phase)
    body *= np.exp(-t / cfg["decay"]) * np.clip(t / 0.003, 0.0, 1.0)
    body *= peak * 10 ** (cfg["level_db"] / 20.0) / np.abs(body).max()
    out = np.concatenate([data, np.zeros(max(0, n - len(data)))])
    out[:n] += body
    write_wav(wav, out, sr)
    return True


TRIMMED, HALL_TAILS = {}, {}   # what this run changed, for the report


def run(command):
    return subprocess.run(command, capture_output=True, text=True)


def peak_of(path):
    probe = run(["ffmpeg", "-hide_banner", "-i", path, "-af", "volumedetect", "-f", "null", "-"])
    match = re.search(r"max_volume: (-?[0-9.]+) dB", probe.stderr)
    return float(match.group(1)) if match else 0.0


def loudness_of(path):
    """Integrated loudness in LUFS (ffmpeg ebur128); None when the file is too short to measure."""
    probe = run(["ffmpeg", "-hide_banner", "-nostats", "-i", path, "-af", "ebur128", "-f", "null", "-"])
    found = re.findall(r"I:\s+(-?[0-9.]+) LUFS", probe.stderr)
    value = float(found[-1]) if found else None
    return value if value is not None and value > -69.0 else None


def master_levels(name, kind, wav):
    """Second pass over the converted file: the peak after the mono fold-down, loudness for speech, lift for thin sounds."""
    if name in TRIM_START:
        cut = wav + ".cut.wav"
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", wav, "-af",
                        f"atrim=start={TRIM_START[name]},asetpts=PTS-STARTPTS,afade=t=in:d=0.015", "-c:a", "pcm_s16le", cut],
                       check=True)
        os.replace(cut, wav)
    if name in END_AT:
        cut = wav + ".cut.wav"
        at, fade = END_AT[name]
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", wav, "-af",
                        f"atrim=0:{at},afade=t=out:st={at - fade}:d={fade}", "-c:a", "pcm_s16le", cut], check=True)
        os.replace(cut, wav)
    if kind in ("sfx", "voice"):
        trimmed = trim_to_transient(name, wav)
        if trimmed:
            TRIMMED[name] = trimmed
        if add_thump(name, wav):
            TRIMMED[name + "+thump"] = 0.0
    peak = peak_of(wav)
    target_peak = CEILING_DB if kind in ("sfx", "voice") else -3.0
    gain = target_peak - peak
    limit = False
    if kind == "voice":
        loud = loudness_of(wav)
        if loud is not None:
            gain = VOICE_LUFS - loud
            limit = peak + gain > CEILING_DB
    if name in LIFT_DB:
        gain = (target_peak - peak) + LIFT_DB[name]
        limit = True
    if abs(gain) < 0.05 and not limit:
        return 0.0
    chain = f"volume={gain:.2f}dB"
    if limit:
        ceiling = 10 ** (CEILING_DB / 20.0) if kind in ("sfx", "voice") else 10 ** (-3.0 / 20.0)
        chain += f",alimiter=limit={ceiling:.3f}:attack=2:release=80:level=disabled"
    temp = wav + ".tmp.wav"
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", wav, "-af", chain, "-c:a", "pcm_s16le", temp], check=True)
    os.replace(temp, wav)
    return gain


def body_db(wav):
    """The loudest 20 ms of a sound (RMS, dB): what the ear compares between two takes of one short sound."""
    data, sr = read_wav(wav)
    if data.ndim > 1:
        data = data.mean(axis=1)
    hop = max(1, int(0.02 * sr))
    return max(20 * np.log10(np.sqrt(np.mean(data[i:i + hop] ** 2)) + 1e-9) for i in range(0, max(1, len(data) - hop), hop))


# Nov 14 night (claude-side): takes added later are matched to the first take's body, not its peak; peak-normalised
# footsteps came out 4-5 dB softer than the take they alternate with.
MATCH_TAKES = ("step_stone_2", "step_stone_3", "step_roof_2", "step_roof_3", "ricochet_2", "whizz_2", "casing_2", "fall_2")


def match_take(name, wav):
    if name not in MATCH_TAKES:
        return 0.0
    first = os.path.join(os.path.dirname(wav), name.rsplit("_", 1)[0] + ".wav")
    if not os.path.exists(first):
        return 0.0
    ceiling = 10 ** (CEILING_DB / 20.0)
    total = 0.0
    for _ in range(4):   # the limiter takes back part of each step on a spiky sound: go again until within 0.7 dB
        gain = body_db(first) - body_db(wav)
        if abs(gain) < 0.7:
            break
        temp = wav + ".tmp.wav"
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", wav, "-af",
                        f"volume={gain:.2f}dB,alimiter=limit={ceiling:.3f}:attack=1:release=60:level=disabled", "-c:a", "pcm_s16le", temp], check=True)
        os.replace(temp, wav)
        total += gain
    return total


def master(name, kind, wav):
    """master_levels, then the hall on last, so the dry sound keeps the level it was given; the peak stays under -1 dB."""
    gain = master_levels(name, kind, wav)
    gain += match_take(name, wav)
    if kind in ("sfx", "voice"):
        grew = add_hall(name, wav)
        if grew:
            HALL_TAILS[name] = round(grew, 3)
            over = peak_of(wav) - CEILING_DB
            if over > 0.0:
                temp = wav + ".tmp.wav"
                subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", wav, "-af", f"volume={-over:.2f}dB", "-c:a", "pcm_s16le", temp], check=True)
                os.replace(temp, wav)
    return gain


def length_of(path):
    probe = run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", path])
    try:
        return float(probe.stdout.strip())
    except ValueError:
        return 0.0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--only")
    parser.add_argument("--kind")
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--remaster", action="store_true", help="convert again from the files already paid for; never generate")
    opts = parser.parse_args()
    names = opts.only.split(",") if opts.only else [n for n in SOUNDS if not opts.kind or SOUNDS[n][0] == opts.kind]
    wav_dir = os.path.join(REPO, "AsCharged", "SourceAudio")
    os.makedirs(wav_dir, exist_ok=True)
    total = 0.0
    for name in names:
        kind, place, seconds, prompt = SOUNDS[name]
        folder = {"sfx": "sfx_", "loop": "sfx_", "music": "", "voice": ""}[kind] + name
        out_dir = os.path.join(REPO, "generated", "fal", folder)
        found = [f for f in glob.glob(os.path.join(out_dir, "*")) if f.lower().endswith((".mp3", ".wav", ".ogg", ".flac"))]
        if not found and opts.remaster:
            print(f"{name}: no source file; skipped (remaster never generates)")
            continue
        if not found:
            if kind in ("sfx", "loop"):
                endpoint, units, cost = SFX, seconds, seconds * 0.002
                body = {"text": prompt, "duration_seconds": seconds, "prompt_influence": 0.6}
            elif kind == "music":
                endpoint, units, cost = MUSIC, 1, 0.10
                body = {"prompt": prompt}
            else:
                endpoint, units, cost = VOICE, len(prompt) / 1000.0, len(prompt) * 0.00008
                body = {"text": prompt, "voice": VOICES.get(name, JUDGE), "stability": 0.7, "similarity_boost": 0.75}
            command = [sys.executable, os.path.join(REPO, "tools", "fal.py"), "run", endpoint, "--input", json.dumps(body),
                       "--units", str(units), "--out", out_dir, "--max-usd", "0.12"]
            if opts.dry_run:
                command.append("--dry-run")
            print(f"{name}: generating for '{place}' (about ${cost:.4f})")
            result = subprocess.run(command)
            if result.returncode != 0:
                print(f"{name}: THE JOB FAILED. Look at it, then decide.")
                continue
            total += cost
            found = [f for f in glob.glob(os.path.join(out_dir, "*")) if f.lower().endswith((".mp3", ".wav", ".ogg", ".flac"))]
            if found:
                with open(os.path.join(out_dir, "place.json"), "w", encoding="utf-8") as handle:
                    json.dump({"name": name, "kind": kind, "place": place, "prompt": prompt, "seconds": seconds}, handle, indent=1)
        if not found:
            continue
        source = found[0]
        wav = os.path.join(wav_dir, name + ".wav")
        peak = peak_of(source)
        if peak < (-52.0 if kind == "loop" else -40.0):   # a room tone is meant to be quiet
            print(f"{name}: SILENT OUTPUT (peak {peak} dB); not converted. Look at it, then decide.")
            continue
        # Every sound is brought to the same peak; how loud each plays is set in the game.
        gain = (-1.0 if kind in ("sfx", "voice") else -3.0) - peak
        trim = "silenceremove=start_periods=1:start_threshold=-55dB:start_silence=0.005"
        if kind in ("sfx", "voice"):
            # Mono, 48 kHz, 16-bit; silence trimmed from both ends (reverse, trim the start, reverse back).
            chain = f"volume={gain:.1f}dB,{trim},areverse,{trim},areverse"
            subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", source, "-ac", "1", "-ar", "48000",
                            "-af", chain, "-c:a", "pcm_s16le", wav], check=True)
        else:
            # A loop: the first seconds are cross-faded onto the end, so the end runs into the start.
            fade = 1.5 if kind == "loop" else 3.0
            length = length_of(source)
            if length < fade * 3:
                print(f"{name}: only {length:.1f} s long; not converted. Look at it, then decide.")
                continue
            # A generated track ends by fading away; the last part is dropped so the loop does not dip.
            keep = length * (0.93 if kind == "music" else 1.0)
            graph = (f"[0:a]atrim=0:{keep:.2f},volume={gain:.1f}dB,aresample=48000,asplit=2[a][b];"
                     f"[a]atrim=0:{fade},asetpts=N/SR/TB[head];[b]atrim={fade},asetpts=N/SR/TB[rest];"
                     f"[rest][head]acrossfade=d={fade}:c1=tri:c2=tri[out]")
            subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", source, "-filter_complex", graph, "-map", "[out]",
                            "-ac", "2", "-c:a", "pcm_s16le", wav], check=True)
        extra = master(name, kind, wav)
        loud = loudness_of(wav)
        print(f"{name}: {wav} ({length_of(wav):.1f} s, gain {gain:+.1f} dB, mastering {extra:+.1f} dB, peak {peak_of(wav):.1f} dB, "
              + (f"{loud:.1f} LUFS)" if loud is not None else "too short for LUFS)"))
    print(f"spent about ${total:.4f} in this run")


if __name__ == "__main__":
    main()
