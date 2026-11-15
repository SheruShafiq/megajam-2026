# Bedroom furniture (for the dev log)

Work by the second Claude session (Claude Opus 5.5), 2026-11-12 from about 16:55 local.

## Scripted first, then the test that changed the route
- `scripts/build_props.py` models every bedroom piece in Blender by script (bevelled boxes, cylinders, cloth folds),
  one material slot per paint of `make_sets.py`, at the exact footprint and height of the boxes it replaces.
  Output: `meshes/SM_*.glb`, `manifest.json`, renders in `sheet/`. Bed, wardrobe, nightstand with lamp, dresser,
  chair, door leaf, door frame, window, curtains; 660 to 2,052 triangles each.
- The lead then asked for the sword-style test: the bed made both ways. Sheet `sheet/bed_scripted_vs_generated.png`
  (the scripted bed wears the game's own paints by slot name; top plain light, bottom dark with one warm lamp).
  Verdict, plainly: the generated bed wins. The scripted one is clean and on palette but reads as bevelled boxes;
  the generated one has a soft pillow, a blanket that drapes, panels with grain, and holds up in the dark.
  Its faults: lighter, warmer wood than the film's dark palette, and a few pale specks on the headboard's top edge.
- So the furniture is generated; the scripted pieces stay for exact-fit things (door leaf in its frame, window
  frame and bars), which generation does badly.

## Generated pieces (Hyper3D Rodin, AI-generated: ours, scored)
`scripts/gen_props.py` makes one Rodin generate per piece (Gen-2.5-Medium, Raw, 8,000 faces, GLB), then
`scripts/fit_generated.py` fits it: faces turned to the set's direction, each axis scaled to the exact footprint and
height of the boxes it replaces, origin at the middle of the footprint on the floor, decimated to about 3,000
triangles, one material slot named after the piece, the generated texture kept. Output `generated/SM_*.glb`;
the list with sizes, facing, set places and the `make_sets.py` labels each replaces is `manifest_generated.json`.

| Piece | Size (cm) | Faces | Replaces | Stretch to fit (x, y, z) |
|---|---|---|---|---|
| Bed | 224 x 164 x 144 | headboard +X | BedFrame, Mattress, Pillow, Headboard, Blanket | 1.18, 1.21, 1.44 |
| Wardrobe | 150 x 58 x 216 | doors +Y | Wardrobe | 1.46, 0.91, 1.14 |
| Nightstand (with its lamp) | 48 x 48 x 99 | drawer -X | Nightstand, Shade | uniform-ish |
| Chair | 42 x 42 x 98 | seat faces +X (set yaw 200) | Chair seat, legs, back | uniform-ish |
| Dresser | 156 x 52 x 92 | drawers -Y | Dresser, DresserTop | 0.82, 0.48, 0.66 |
| Curtains (with rod) | 256 x 14 x 197 | into the room, +Y | Window rod and both curtains | 1.35, 0.89, 1.05 |
Checked in the probe: the bed arrives at exactly 224 x 164 x 144 with its pivot at the footprint centre on the floor and
the headboard at +X; the importer gives each a convex collision hull. The whole set stood up in a stand-in bedroom
(`sheet/bedroom_generated_in_room.png`, plain and dark with the bedside lamp): every piece faces the room; the dresser's
three drawers face -Y. The glTF importer nests assets as `<folder>/<Name>/StaticMeshes/<Name>` and makes its own
material under `<Name>/Materials/`.

| Time (local) | Rodin call | Piece | Cost | Balance after (total) |
|---|---|---|---|---|
| 17:02 | generate | Bed | 0.5 | 426.5 |
| ~17:05-17:10 | generate x5 | Wardrobe, Nightstand, Chair, Dresser, Curtains | 2.5 | 424.0 |
Prompts: `pieces.json` (one per piece, in the voice of the bodies' prompts: "simple clean shapes, flat hand-painted
colours, low detail"). Log: `rodin_log.jsonl`. Furniture total 3.0 credits of the 40 ceiling.

## Stopped here, as asked
No kitchen, court, roof or yard until the human says yes to the art direction. Not done in the bedroom: framed
pictures (flat, could stay scripted), the rug (a flat painted plane is enough).
A stray render from an early path mistake sits in `C:\Handoff\props\sheet\SM_Bed.png`; a safety rule blocks me from
deleting it: delete the `C:\Handoff` folder by hand.

## The bedroom's new half, the kitchen and the court (2026-11-12, 19:15-20:05 local)
Same method (`scripts/gen_props.py`: one Rodin generate each, Gen-2.5-Medium, Raw, 8,000 faces; `fit_generated.py` to
the exact size, about 3,000 triangles, one slot named after the piece, the generated texture kept). One attempt each,
nothing regenerated. 17 generates, 8.5 credits (furniture total 11.5 of the ceilings 3 + 40 + 4).
- **Bedroom, six for the 13 x 9 m room**: Screen, Bookcase, Armchair, LowTable, Trunk, StandingLamp.
  `manifest_generated_bedroom2.json` (the lead places them). Renders `sheet/SM_<Name>_Gen.png`.
- **Kitchen**: KitchenTable, KitchenChair (three places), KitchenStove, KitchenCounter (cupboards, x -205..95),
  KitchenSink (cupboard with sink and tap, x -335..-205), KitchenLamp (shade and cord), KitchenDoor (door and frame).
- **Court**: CourtBench (the judge's bench front; the platform and the brass ring stay scripted), CourtDock,
  CourtPew (six places; it has a back, so it stands taller than the 48 cm boxes), CourtRail (two places).
  `manifest_generated_kitchen_court.json`: each piece with what it replaces (make_sets.py labels) and its place(s)
  and turn(s) in the set's own coordinates.
- **In-room sheets**: `sheet/kitchen_generated_in_room.png`, `sheet/court_generated_in_room.png`
  (`scripts/room_sheet.py`, stage `scripts/ue_room2.py`): every piece at its set place in a stand-in room of the
  set's size and paints; top row a neutral work light, bottom row the set's own lamps from make_sets.py. The
  probe's exposure is fixed for daylight, so its lamps are scaled down (kitchen 1/20, court 1/4); the game's
  exposure differs, so judge brightness in the game, not here.
**Facing** (cost a refit of six pieces, no credits): these generations come out with their front at Unreal -Y at
fit yaw 0, and +90 turns that front to -X (not +X). Every "front" in the new manifests was checked on a render
or in the room. The long pieces were generated short and stretched along their length (rail x3.1, bench x2.5,
pew x2.2): the rail's posts and the pew's ends are thick for it, but read as heavy wood.
Seen in the sheets: the counter came out as white-painted cupboards (plain under light); the pendant's shade is
its generated texture (swap the slot to the glow paint if it should light up); the stove's lit window
(Kitchen_StoveGlow) can stay scripted in front of it. Not made (not asked): the court's clerk desks, the kitchen
shelf with jars, the sideboard.

## The street (2026-11-12, 20:10-20:35 local; the new opening, the walk home)
13 pieces, `manifest_generated_street.json`, renders `sheet/SM_<Name>_Gen.png`; one generate each, plus a second for
the two that failed, 7.5 credits of the 8 ceiling (furniture and street total 19.0).
- The three house fronts are not blobs: each came out as a house (A: steps, four lit sash windows, brick and render;
  B: bay window, slate roof edge; C: shutters, low wall), its depth squeezed into the 60 cm shell. Front -Y.
- Lamp, fence, hedge (measures 82 cm deep, leaves out past the 70), gate, mailbox, car (generic, no badge), dustbin
  and bench came out right the first time.
- Bicycle: the first came out a tangle; the second (no basket) was generated lying along Y and is fitted turned 90.
- Tree: both attempts are nearly flat fans of branches (the depth is stretched about 10x to make 350 cm). The kept
  one reads as a full bare tree seen across its broad side (+X/-X) and thin edge-on.
