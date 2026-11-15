# The house, remade as one place you walk through (proposal, 2026-11-13 afternoon)

**Status: a proposal, trimmed by NOW.md decision 2 and then built smaller on Nov 13 evening (hall, stair, landing,
bedroom, kitchen; no front room, bathroom, box room or roof terrace). What was built and how it goes in:
`Handoff/house/INSTALL.md`.** Picture of the proposal: `Handoff/house/house_plan_v1.png` (made by `draw_plan.py`).

## Why
The human, Nov 13: the house is "the only location you get to play in, it should be worth while", "so cramped", the
rug and curtains "awful", the lighting "mediocre"; "pretty and fit the mood and aesthetic and the nature of the
story", not ultra-real; "it should be all explorable".
Today the house is four separate boxes 90 m apart (kitchen 8.6 x 6.2 x 2.9 m), joined by teleports. The camera hangs
3.35 m behind his shoulder: in that kitchen it has nowhere to be.

The story already moves through one house: in at the front door, the kitchen, "go up and wash", the bedroom
(Axon at the door, "blue from the landing"), the roof, back down, carrying them, out of the front door, the fire.
So: one house, walked through without cuts.

## The house
- Footprint 15 x 13 m, two storeys with 3.4 m ceilings, a flat roof terrace on top. Detached, brick, in the
  terraced street (the Tripo houses either side).
- Ground floor: hall 2.6 m wide with the stair; the front room (12.4 x 6 m: fire, sofa, armchairs); the kitchen
  and dining room behind (12.4 x 7 m: range, table, dresser), joined to the front room by a 5.5 m arch, so the
  ground floor reads as one 13 m space. Doors 1.4 m wide, 2.4 m high.
- First floor: landing over the hall; the bedroom (12.4 x 9 m, the fight room, about today's size); a bathroom
  ("go up and wash"); a box room with Axon's things. The bedroom door opens off the landing: Axon fires from it.
- Roof: 15 x 13 m terrace, 0.5 m parapets, the stair hut, chimneys, the tank and the air unit as cover, the city
  all round.
- Sizes come from the camera, not from a real house (shipped third-person games do the same: big doors, high rooms):
  rooms at least 6 m along the main sight line, hall and stair at least 1.5 m clear.

## How it is built (each choice and why)
1. **Architecture by script in Blender** (`Handoff/house/make_house.py`, to write): one mesh per wall run, floor,
   ceiling, stair and trim, walls 20 cm thick, openings made by laying wall pieces round them (no booleans),
   UVs at true scale so tiling textures sit right. Exported as GLBs, imported like the props, placed by
   `make_sets.py`. Why: Lumen wants simple closed pieces, one per wall (one mesh per room or floor gives poor
   lighting cards and leaks); Blender work needs no editor, which three sessions are sharing.
2. **Surfaces from a generator, not drawn by hand.** Tiling textures from fal's tiling image model (about $0.045
   each, about 12 images, under $1): two wallpapers, plaster, floorboards, kitchen tiles, stair runner, two rugs,
   curtain velvet, brick, roof felt. Checked as 2x2 tiles before use. One set material in the engine, one
   instance per room (wallpaper above a dado rail, paint below, skirting). A few decals for wear.
3. **Light as its own pass, judged in the game's frames.** One or two warm lamps per room, their real lights inside
   the shades and the shades glowing softly; pools of light, dark corners left dark; cold moonlight through the
   windows in visible shafts through a light haze; a post-process volume for the house with its own grade (warm
   mid-tones, deep but not black shadows, local exposure so lamps do not burn out). Palette: honey and amber inside,
   blue-violet night outside.
4. **Fabrics**: curtains remade heavier (velvet, fewer deeper folds, tie-backs) with the generated velvet; the
   rugs from generated textures.
5. **Furniture**: the Tripo pieces already made (bed, wardrobe, range, table, chairs, dresser, armchairs,
   bookcases, screen, lamps), plus a list for Codex: sofa, fireplace with mantel, coat stand, bath, washbasin and
   mirror, radio, side tables, a hall runner, picture frames, a banister and newel post, a bedside clock, boxes and
   a trunk for the box room. One room, one owner, one story (Edith Finch's way): the kitchen is hers, the box room
   is Axon's, the hall is both of theirs coming home.
6. **Camera indoors**: keep what works today (walls tagged to lift, tall furniture blocking the camera), rooms big
   enough that the arm rarely shortens. A shorter arm indoors only if play shows it is needed.

## What has to change in the game (found in the code)
- Marks and shots move into the house (`make_sets.py`, data only).
- **Teleports become walking** (C++, `ACDirector.cpp`, owned by the animation session today; a small change):
  Home ends when he reaches the bedroom (not "SPACE go up" at the stairs and a jump); after Vee falls he climbs to
  the roof himself; the fire starts when he walks out of the front door. Each start mark only places him if he is
  not already there.
- The self-play hand's walk in the kitchen (`ACDirector.cpp:1010`), `smoke_views.json` and `look_from` origins.
- The night sky sphere wraps the house (it wrapped the roof and front sets, 90 m apart).
- The practice partner and the court stay far away; the exhibit room is untouched.

## Order of work (the slice first)
1. Ground floor and stair at finished quality: shell, surfaces, light, dressing; walk in from the street to the
   foot of the stairs. Pictures; the human plays 10 minutes. About 4-5 hours.
2. Upstairs and the roof the same way; the walking transitions in C++. About 4 hours.
3. The outside: the house's front and the yard joined to the street (the street session's work carries over), fire
   at the new windows. About 2 hours.
4. Lived-in details: 3 to 5 things per room he can look at, each with one line of his thought (if time).

Total about a day of work: the house would be playable in its new form on Nov 14, before the second package.
Cost: under $1 of fal; Codex's time for about 12 models. No Rodin, no Meshy.

## Risks
- Time: the deadline is Nov 15 18:00 ET; the slice must be good on the first day or we stop and keep the old rooms.
- Lights in a connected house: more lamps and fog cost frame time; checked on his RTX 4060 laptop in a package.
- The animation session owns `ACDirector.cpp`; the walking transitions need a turn there.
