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
