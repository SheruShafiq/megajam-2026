# New bodies for the game: what they are and how to install them (2026-11-13, character session)

The human asked for the new characters in the game "so that we can begin animating better". They are rigged on the
game's own skeleton family and proven in a probe editor (D:\t\AnimProbe, port 18079); the game's editor (18059) was
never touched, because one session drives it. Installing is the lead's job; everything below is ready.

## The bodies (all in `Handoff/anim/bodies/`, rig proof sheets in `Handoff/anim/sheets/`)
| File | Who (the human's Meshy model) | Replaces / adds | Height | Notes |
|---|---|---|---|---|
| `clyde_v2_ue.glb` | Clyde, the protagonist: long open coat, waistcoat, tie, gloves | **accused** | 1.80 | coat skirt is material slot 1 (`CoatSkirt`) for cloth |
| `vee_v3_ue.glb` | Vee, the wife: cream cropped shirt, high-waisted flared trousers | **wife** | 1.70 | hair fused to the head (no hair chains yet) |
| `brother_v2_ue.glb` | the brother: open jacket, white shirt | **brother** | 1.78 | |
| `judge_v2_ue.glb` | the judge: long double-breasted coat, beard | the judge (now **faceless**) | 1.80 | coat also wants cloth |
| `elder_man_ue.glb`, `elder_woman_ue.glb` | two elders (gallery, the street) | new | 1.72 / 1.62 | her pleated skirt wants cloth |

All: 60,000 triangles (reduced by us from Meshy's full detail, UVs and its three textures kept), the 68 bones of the
game skeleton (human_UE names and hierarchy, the accused's or the wife's), every reference bone's axes kept so a local
rotation means the same as on the old bodies, bone-heat weights, at most 4 influences. GLB, Blender-to-Unreal as the
game already imports them (`import_assets.py` BODIES: point the paths at these files).

## Three things that differ from the old bodies (read before importing over them)
1. **Rest pose.** Clyde, Vee and the judge stand in a T; the others in an A. Bone lengths are their own. Clips keyed
   or baked for the old bodies carry the old bodies' bone translations: played straight on a new skeleton they give the
   old proportions (we saw this with finger curls). Either set the skeleton's translation retargeting to Skeleton for
   every bone below the pelvis, or bring clips across through the IK retargeter (`Handoff/anim/scripts/retarget.py`, the
   way every probe clip was made). Keyed poses from `ACPoses.h` will need re-baking per body (`bake_poses.py --body`).
2. **Grips.** Curl clips (`A_Grip_*`) must be rotation-only on new bodies (`Handoff/held/scripts/compose_grip.py
   --rot-only --curl-from <old body>`). Measured grip locations (cm, hand_r space; rotation: the curl donor's r_fist):
   Clyde (-0.27, -3.32, 7.84) with accused's rotation, Vee (-0.42, -3.87, 7.92) with wife's. Others: measure with
   `Handoff/held/scripts/ue_fist_centre.py` on a held clip, then the same rule (x+0.2, y-1.9, z*0.685 of the fist centre).
   Clyde's own pistol (the human's model, in the held pistol's frame): `Handoff/held/meshes/PistolClyde.glb`.
3. **Look.** In the probe the figure look is `M_FigureRim` per slot (RimStrength 0.8, RimPower 5) plus `M_FigureOutline`
   as the overlay (`Handoff/art/scripts/ue_figure_materials.py`). The game has its own look; check them under it.

## Cloth (Clyde's coat skirt works; the same recipe fits the judge's coat and the elder woman's skirt)
`Handoff/anim/scripts/split_skirt.py` (the skirt as its own slot, plus its band and lower part as meshes), then in the
editor `Handoff/art/scripts/ue_cloth_setup.py` and `ue_cloth_graph.py` (a Chaos Cloth asset from the engine's Skeletal
Mesh Cloth template; the pinned band transferred by position; max distance 0-40 cm; tethers; the body's physics asset),
the terminal's Refresh, then the cloth toolset's CreateClothingAsset and AssignClothingToSection (LOD 0, section 1).
Seen moving in `Handoff/art/clyde_coat_cloth.mp4`. Values are the template's; tune once a person has seen it in play.

## Films of each (probe)
`Handoff/art/figures_v3_in_action.mp4` (Vee, Clyde), `Handoff/art/clyde_coat_cloth.mp4`, `Handoff/art/brother_and_elders.mp4`.
