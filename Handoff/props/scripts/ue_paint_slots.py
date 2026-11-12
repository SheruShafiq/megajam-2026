# Editor Python (probe). ARGS: {"actor": "<actor path>"}
# Gives each material slot of a placed prop the game's paint of the same name (/Game/Look/MI_<Slot>),
# the way the lead assigns them, so a scripted prop is seen in its real colours.
import unreal

actor = unreal.load_object(None, ARGS["actor"])
comp = actor.static_mesh_component
done = []
for i, name in enumerate(comp.get_material_slot_names()):
    mi = unreal.EditorAssetLibrary.load_asset("/Game/Look/MI_%s" % name) if unreal.EditorAssetLibrary.does_asset_exist("/Game/Look/MI_%s" % name) else None
    if mi:
        comp.set_material(i, mi)
        done.append(str(name))
done
