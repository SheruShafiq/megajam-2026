"""Nanite on the generated set props (PLAN.md, 5.9 audit item 5). Runs in the game's editor:

  python tools/uemcp.py py AsCharged/Scripts/nanite_props.py            # report only: what would change
  set APPLY = True below (or edit the copy you run) to turn it on, then save_all.py

Dense Tripo and Rodin meshes are what Nanite is for: their triangles stop costing per draw. A mesh qualifies when it
has at least MIN_TRIS triangles and none of its materials is translucent (Nanite does not draw translucency; masked
is fine in 5.9). Nothing is turned off. Written Nov 13 without an editor to try it on (another session held it):
the API calls follow the 5.9 Python docs; the first run in report mode is the test. Afterwards: zip size (Nanite
data adds to the cook) and frame time on the human's RTX 4060 laptop, before it is kept.
"""
import unreal

APPLY = False
ROOT = "/Game/Props/Set"
MIN_TRIS = 20000

meshes = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
report = []
for path in unreal.EditorAssetLibrary.list_assets(ROOT, recursive=True, include_folder=False):
    asset = unreal.EditorAssetLibrary.load_asset(path)
    if not isinstance(asset, unreal.StaticMesh):
        continue
    tris = asset.get_num_triangles(0)
    settings = asset.get_editor_property("nanite_settings")
    translucent = []
    for slot in asset.get_editor_property("static_materials"):
        material = slot.get_editor_property("material_interface")
        base = material.get_base_material() if material else None
        if base and base.get_editor_property("blend_mode") in (unreal.BlendMode.BLEND_TRANSLUCENT,
                                                             unreal.BlendMode.BLEND_ADDITIVE,
                                                             unreal.BlendMode.BLEND_MODULATE):
            translucent.append(material.get_name())
    on = settings.get_editor_property("enabled")
    want = tris >= MIN_TRIS and not translucent
    report.append((asset.get_name(), tris, on, want, translucent))
    if APPLY and want and not on:
        settings.set_editor_property("enabled", True)
        meshes.set_nanite_settings(asset, settings, apply_changes=True)

report.sort(key=lambda row: -row[1])
for name, tris, on, want, translucent in report:
    state = "already on" if on else ("TURN ON" if want else ("translucent: " + ", ".join(translucent) if translucent else "too light"))
    print(f"{name:40s} {tris:8d}  {state}")
print(f"{sum(1 for r in report if r[3] and not r[2])} of {len(report)} meshes {'turned on' if APPLY else 'would be turned on'}; "
      f"{sum(r[1] for r in report)} triangles in the set props")
