"""Runs inside a probe editor during play: fire one effect at a point on the fx stage, as the game would.
ARGS: system (asset path), at (x, y, z), yaw, count/speed (optional user values). Written during the jam (2026-11-13)."""
import unreal

world = unreal.EditorLevelLibrary.get_game_world()
args = globals().get("ARGS") or {"system": "/Game/FX/NS_Sparks", "at": [0, 0, 130], "yaw": 90}
comp = unreal.NiagaraFunctionLibrary.spawn_system_at_location(
    world, unreal.load_asset(args["system"]), unreal.Vector(*args["at"]), unreal.Rotator(0, args.get("pitch", 0), args.get("yaw", 0)))
for key, value in args.get("user", {}).items():
    comp.set_variable_float(key, float(value)) if isinstance(value, float) else comp.set_variable_int(key, int(value))
"fired"
