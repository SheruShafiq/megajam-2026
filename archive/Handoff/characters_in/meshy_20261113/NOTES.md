# The human's second Meshy cast (Nov 13, 19:20 local)

Made by the human in Meshy (his own models, AI-generated: log the tool, not a sourced asset). Each in two versions:
`*_generate_*` (untextured) and `*_image-to-3d-texture_*` (textured: use this one). All unrigged, T-pose, 1.9 m tall
as exported, about 250,000 vertices and 25 to 30 MB each: reduce to 60,000 triangles before anything else (the zip
limit is 1 GB and the build stood at 843.8 MB on Nov 13).

Who is who (the human's word, with his reference pictures, Nov 13):

| Model | Who |
|---|---|
| 10 Male Trench Coat | **Clyde** (replaces clydev2) |
| 3 Male Cardigan | **Axon**, Vee's nineteen-year-old brother |
| 4 Male Long Trench Coat | **The judge** |
| 1 Female Ponytail, 2 Female Business Suit, 5 Female Pleated Skirt, 6 Female Bun Hairstyle, 7 Male Casual Shirt, 8 Male Stout Sweater, 9 Male Three Piece Suit | Background: the court's gallery and clerk, the prosecution, people on the street |

Vee keeps her current model. Pipeline that fitted the last cast (DEVLOG, "the human's cast"): reduce to 60,000
triangles, Meshy auto-rig for joint positions only (5 credits each, logged), fit the game skeleton
(`Handoff/art/scripts/prep_bodies.py`, the hands found by cross-sections), install beside the old bodies wearing the
old skeletons so every clip and pose serves them.
