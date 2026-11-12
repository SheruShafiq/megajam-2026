"""Runs inside the editor during play (started by motion_probe.py): every frame, write down where the two
fighters' bodies are. ARGS: frames (how many to take), out (JSON file to write when done).

It samples after the frame's tick, so each row is the pose that frame showed. State lives on the unreal
module so that a second run can find and stop a first one.
"""
import json
import time

import unreal

BONES = ["pelvis", "spine_03", "head", "hand_r", "hand_l", "lowerarm_r", "foot_l", "foot_r", "calf_l", "calf_r"]

old = getattr(unreal, "_ac_motion_probe", None)
if old and old.get("handle") is not None:
    unreal.unregister_slate_post_tick_callback(old["handle"])

state = {"rows": [], "left": int(ARGS.get("frames", 600)), "out": ARGS["out"], "handle": None, "player": None, "enemy": None}
unreal._ac_motion_probe = state


def vec(v):
    return [round(v.x, 3), round(v.y, 3), round(v.z, 3)]


def body(actor):
    mesh = actor.mesh
    return {"c": vec(actor.get_actor_location()), "yaw": round(actor.get_actor_rotation().yaw, 3),
            "b": {name: vec(mesh.get_socket_location(name)) for name in BONES}}


def finish(error=None):
    if state["handle"] is not None:
        unreal.unregister_slate_post_tick_callback(state["handle"])
        state["handle"] = None
    with open(state["out"], "w", encoding="utf8") as handle:
        json.dump({"bones": BONES, "rows": state["rows"], "error": error}, handle)


def tick(_delta):
    try:
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
        if not world:
            return
        player = unreal.GameplayStatics.get_player_pawn(world, 0)
        if not player:
            return
        at = player.get_actor_location()
        enemy, best = None, 1.0e9
        for other in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.ACEnemy):
            if other.get_editor_property("hidden"):
                continue
            gap = (other.get_actor_location() - at).length()
            if gap < best:
                enemy, best = other, gap
        row = {"t": round(unreal.GameplayStatics.get_time_seconds(world), 5),
               "rt": round(unreal.GameplayStatics.get_real_time_seconds(world), 5),
               "wall": round(time.perf_counter(), 4),
               "dil": round(unreal.GameplayStatics.get_global_time_dilation(world), 5),
               "p": body(player)}
        camera = unreal.GameplayStatics.get_player_camera_manager(world, 0)
        if camera:
            look = camera.get_camera_rotation()
            row["cam"] = {"c": vec(camera.get_camera_location()), "yaw": round(look.yaw, 3), "pitch": round(look.pitch, 3)}
        if enemy:
            row["e"] = body(enemy)
            row["gap"] = round(best, 2)
        state["rows"].append(row)
        state["left"] -= 1
        if state["left"] <= 0:
            finish()
    except Exception as error:  # never leave a callback that throws every frame
        finish(str(error))


state["handle"] = unreal.register_slate_post_tick_callback(tick)
str({"sampling": state["left"]})
