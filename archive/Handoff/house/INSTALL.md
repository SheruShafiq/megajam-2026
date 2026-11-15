# The house, built: what it is and how it goes into the level (for the driver, NOW.md step H)

Built 2026-11-13 evening by the side session (claude-house) in Blender, by script. **Built and looked at in Blender's
own light; not in the engine, not played.** Pictures: `devlog/look/house/` (start with `house_sheet.jpg`).

## What there is
- `make_house.py`: the whole house from nothing, in Unreal's own centimetres. Rebuild and re-export:
  `blender -b --factory-startup --python Handoff/house/make_house.py -- --out Handoff/house/glb` (20 s; add
  `--render <dir>` for the look frames, `--views a,b` to pick some).
- `glb/`: 38 pieces, 7 MB, about 50,000 faces in all. `house_placement.json`: every piece, the door hinges, the
  walking marks, the wall runs (for blocking boxes), the openings, the lights as I framed them, the glow colours.
- `tex/`: the surfaces (generator pictures, kept copies). They are inside the GLBs already.

One house: hall with the front door and a straight stair, landing with a window, the bedroom door on the landing,
the kitchen off the hall. Ceilings 340, walls 20, doors 140 x 240. **The kitchen and the bedroom keep today's
inside sizes and door places**, so marks, props and lamps keep their numbers:
`KIT = house + (-450, 750, 0)` and `BED = house + (990, 280, 370)`.

## Putting it in (my estimate: 3 hours, so plan 6; fallback: the bedroom pieces alone into today's bedroom set)
1. Import the GLBs like the props. Spawn every piece at the house origin, no rotation, no scale; only `DoorLeaf`
   (four of them, hinges and closed yaws in the JSON) and the two `Sign_PictureHouse` pieces have their own place.
2. Drop `room("Kitchen")` and `room("Bedroom")` and what my pieces replace: `Bedroom_Window`, `Bedroom_Curtains`,
   `Bedroom_Door`, `Kitchen_Window` and its curtains, `Kitchen_StairDoor`, `Bedroom_Rug` (mine is 540 x 360 at
   bedroom (0, 20)), `Bedroom_CeilingLight` (my pendant hangs at bedroom (0, 120), its shade at 262 to 288 above
   the floor: put the soft top light under it).
3. Collision: walls, floors and lids as they are (complex as simple) or boxes from the JSON's wall list. The stair
   wants the unseen ramp as before (line in the JSON) and a blocker along the balustrade and the landing's edge.
   Tag the wall and lid pieces `Cutaway` (`*_S`, `*_N`, `*_E`, `*_W`, `*_Lid`) as `room()` did.
4. Materials: the `Glass` panes (three small meshes) want the engine's glass; `NeonRed`, `NeonCyan`, `NeonAmber`,
   `WinLit` and `Shade` want the game's glow material (powers in the JSON: the film's exposure eats a weak glow).
   `Mirror` over the mantel is a plain metal mirror: it faces the windows and should hold the sign in it.
5. The sky ball has to wrap the house and the hotel across the yard (it is 17 m south of the bedroom wall).
6. **What changed in the fight room, check against the marks:** a second window at bedroom x 220 (south wall); a
   chimney breast on the north wall, 180 wide, 36 deep, centred on bedroom x -230, with a hearth 46 further out:
   `Bedroom_Armchair_B` and the standing lamp stand next to it; the ceiling is 340 (was 300).

## The night (the human, Nov 13 evening: "You are the boss"; my call, with what each part costs the driver)
**The night after rain.** Cold, wet, the moon out between clouds, low fog, a light wind. No falling rain: rain
would hide the moon the bedroom and the roof are lit by, it argues with a house on fire in the last scene, and it
is a new effect and a new sound for every outdoor set. Wet ground gives the neon its reflections for nothing.
How it shows the theme: the street's two loud lights are a hotel and a **picture house**; the night he lived is the
film the court will cut.
1. The hotel sign through the bedroom windows (1 h): one deep-pink spot from the sign through both windows (numbers
   in the JSON), the tubes glowing. This is the frame that sells the room: `devlog/look/house/bedroom_windows.jpg`.
2. The same spot, narrower, through the landing window and the kitchen window (20 min).
3. Fog (30 min): the game's fog a little denser outside, so the sign has a halo; a local glow at the sign.
4. The moon (20 min): one pale blue directional light through the same south windows, at an angle to the neon, so
   the floor carries two sets of window shapes, pink and blue.
5. Life in the light (1 h, after the gates): one letter of HOTEL stutters; the hall lantern sways a little; the
   curtain by the open sash (bedroom window 1 is open a hand) moves; chimney smoke leans with the wind.
6. `Sign_PictureHouse` also belongs on a near roof of the roof set and at the far end of the street (its origin
   is the middle of its foot; it reads from +y).

## Style (the human, Nov 13, on the first frames: "too much of a realism route, I wanna remain stylised")
- **His answer (Nov 13, about 19:45): "Yes, keep the shapes."** The mouldings, stair, windows and doors stay as built;
  the house is matched to the rest of the film through paint and light, on the engine side (below).
- Every tiling surface is now a few flat tones (`make_tex.py`: softened, cut to 3 to 6 colours, pulled toward its
  average). No normal or roughness maps: a set was made and set aside (`generated/fal/map_*`).
- What still reads as real in my frames is Blender's soft light, not the surfaces. In the engine, put my pieces
  through the game's own paint material where you can (the picture as its colour, the game's flat response), and
  give the house the same hard light and grade as the court. That, not fewer mouldings, is what will make it sit
  with the rest of the film. If it still looks too fine next to the other sets, the first things to coarsen are
  the wallpaper patterns (drop to plain colour) and the glazing bars.

## Small things (ten generated models, `Handoff/props/generated/SM_*.glb`, manifest
`Handoff/props/manifest_generated_house_clutter.json`, places and yaws in the JSON under `clutter`)
Boots and an umbrella stand by the front door, two coats and a hat on the pegs, slippers by the bed, books and a
cup by the armchair, a wireless on the dresser, a coal scuttle at the hearth. Under the landing: a longcase clock facing up the passage (it
wants a tick, and it is what the eye lands on from the front door) and a hall table with a telephone and a lamp (the
lamp wants a small warm light: in the JSON). On the landing: a plant on a stand by the window. The clock, the table
and the plant stand should stop feet (the importer's hull will do). None needs collision. About 3,000
triangles each; the whole house with them adds about 10 MB to a zip that is already near its limit.

## Not done, said plainly
- Nothing is in the engine. The frames are Blender's light: they show shapes, surfaces and the idea of the light,
  not what the game will show. The curtains, the mirror and the camera in the hall are the three things I would
  look at first in the game.
- The house has no outside: the front set stays what the player sees from the street. The front door opens on
  nothing yet (a step and the street behind it are step H's or the street's).
- The kitchen got the shell, trim, window and curtains only; its dressing is today's props.
- The street itself is parked by NOW.md decision 4; nothing was built for it but the two signs.

## The roof's stairhead (claude-side, Nov 14 night): replaces the generated "brick hut" behind a switch
His note (Nov 13 night): the hut reads as a cottage (the generated one came with a 1.2 m door, so it stands 4.2 m).
`make_stairhead.py` builds a squat, flat-roofed stairhead from the house's own materials: sooty brick, a concrete
roof slab with a drip edge and kerb, a band under it, a lintel and a step, a vent pipe and a downpipe, a lamp bracket
over the door. 3.2 m by 2.2 m, 2.6 m to the kerb, door 92 by 206. Inside: dark, the first steps going down.
- `glb/SM_Roof_Stairhead.glb`: origin at the footprint's middle on the roof. Place at **(390, -400, 0) in ROOF, yaw 0**
  (x 230..550, y -510..-290; clear of the vents at x 600+). The door is in its +y face at y -290, where the level's
  bulb (`Roof_HutBulb`) and `Roof_HutLight` already are. Drop `Roof_HutRoof`, `Roof_HutDoorway` and the wooden
  `Roof_HutDoor` box when it is used.
- `glb/SM_Roof_StairheadDoor.glb`: the iron leaf alone (painted bottle green, two panels, strap hinges, handle), origin
  on the hinge. Place at (390 - 44, -290 + 12, 0), yaw about -70 to stand open as now.
- Proposed switch: `ac.Stairhead 1` (the generated hut stays the default until he has seen it). Proof:
  `devlog/look/review_nov14/roof_stairhead.png` (Eevee, moonlight and the bulb, a 1.8 m stand-in for scale).
