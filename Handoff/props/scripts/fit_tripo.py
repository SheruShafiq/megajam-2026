"""Fit Codex's Tripo models (Handoff/props_in) to their real sizes and write one manifest per set.

    python Handoff/props/scripts/fit_tripo.py court [--only CourtPewShort,...]

Each piece below names its source model, the size it is fitted to (Unreal cm, after the turn), the turn that
makes its front face the way the set needs (fit_yaw), and where make_sets.py stands it. Facing was read from
flat renders of every side (views_sheet.py), not assumed. The models keep their full detail (15-19k triangles;
no reduction) and their one colour texture. Output: Handoff/props/generated/tripo/SM_<name>.glb and
Handoff/props/manifest_generated_tripo_<set>.json, which `import_assets.py --only furniture` reads.
Written during the jam (2026-11-13).
"""
import json
import os
import subprocess
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
BLENDER = r"C:\Program Files\Blender Foundation\Blender 5.1\blender.exe"
SRC = os.path.join(REPO, "Handoff", "props_in")
OUT = os.path.join(REPO, "Handoff", "props", "generated", "tripo")

SETS = {
    "court": {
        # The bench front in three sections (one model stretched to 470 cm would triple its panels' width);
        # the green-leather top of judge_bench_top cut off as a slab on each. Front +X as made: turned to the dock.
        "CourtBenchFront": dict(src="court_bench", size=(92, 157, 236.3), fit_yaw=180, square=True,
                                front="-X (toward the dock)", note="three side by side; top at 236.3, the slab brings it to 240.3"),
        "CourtBenchTop": dict(src="judge_bench_top", size=(100, 115, 4), fit_yaw=0, keep_above=0.86,
                              front="any", note="the top slice only: green leather in a brass-studded rim; top at 240.3; the two ends"),
        "CourtBenchTopWide": dict(src="judge_bench_top", size=(100, 240, 4), fit_yaw=0, keep_above=0.86, front="any",
                                  note="the middle: one piece wide enough that the menu's camera sees no seam"),
        "CourtPewShort": dict(src="court_pew", size=(60, 136, 95), fit_yaw=0, front="+X (toward the judge)",
                              note="three per row of the gallery; seat faces +X as made"),
        "CourtBalustrade": dict(src="court_balustrade", size=(12, 290, 100), fit_yaw=0, front="either side",
                                note="two per side of the bar"),
        "CourtWindow": dict(src="court_window", size=(30, 180, 380), fit_yaw=0, square=True, front="both sides glazed",
                            note="came out turned about 20 degrees in plan; squared"),
        "CourtDoors": dict(src="court_doors", size=(30, 240, 300), fit_yaw=0, square=True, front="+X (into the room)"),
        "CourtPendant": dict(src="court_pendant", size=(100, 100, 170), fit_yaw=0, front="any",
                             note="origin at the bottom globe; the chain reaches the 760 cm ceiling from z 590"),
        "ClerkDesk": dict(src="clerk_desk", size=(60, 90, 115), fit_yaw=0,
                          front="+X: the writer's side (drawer, slope down to him); the tall back faces the dock"),
        "BenchLamp": dict(src="brass_desk_lamp", size=(29, 35, 40), fit_yaw=0, front="shade over +X (the judge)"),
        "CaseFiles": dict(src="case_files", size=(30, 36, 22), fit_yaw=0, front="any"),
        "Inkwell": dict(src="inkwell_tray", size=(16, 13, 11), fit_yaw=0, front="any"),
        "Stamp": dict(src="rubber_stamp", size=(8, 8, 13), fit_yaw=0, front="any"),
    },
    "bedroom": {
        # fronts match the Nov 12 pieces they replace, so their placements in make_sets.py stand
        "BedT": dict(src="double_bed", size=(220, 162, 124), fit_yaw=180, front="headboard at +X", note="pillows were at -X as made"),
        "WardrobeT": dict(src="wardrobe", size=(120, 60, 210), fit_yaw=90, front="+Y (doors and mirror)"),
        "NightstandLamp": dict(src="bedside_table", size=(42, 52, 96), fit_yaw=180, front="-X (drawer)",
                               note="the table and its lamp in one; the lamp's light stays scripted"),
        "DresserT": dict(src="chest_of_drawers", size=(140, 50, 92), fit_yaw=-90, front="-Y (drawers)"),
        "ScreenT": dict(src="folding_screen", size=(180, 14, 180), fit_yaw=90, front="either face (+Y / -Y)"),
        "BookcaseT": dict(src="bookcase", size=(80, 38, 210), fit_yaw=90, front="+Y (books)", note="two side by side"),
        "ArmchairT": dict(src="red_armchair", size=(84, 92, 86), fit_yaw=0, front="+X (the seat)"),
    },
    "roof": {
        "ChimneyStack": dict(src="chimney_stack", size=(100, 88, 250), fit_yaw=0, square=True, front="any",
                             note="one clay pot on a brick stack; also the two stacks the pistol duel hides behind"),
        "WaterTank": dict(src="roof_water_tank", size=(146, 146, 280), fit_yaw=0, front="any"),
        "AccessHut": dict(src="roof_access_hut", size=(300, 200, 420), fit_yaw=90, front="+Y (the door)",
                          note="made with a 1.2 m door at the old hut's size: grown until the door is 2 m, pressed to 2 m deep"),
    },
    "street": {
        # the car (saloon_car) is left out: close in shape to a well-known real small car (jam rule on look-alikes)
        "HouseTerraced": dict(src="terraced_house_front", size=(605, 725, 725), fit_yaw=180, front="-X (door and windows)",
                              note="a whole house, L-shaped behind; sized from its render so its door is 104 x 216, the set's doorway"),
        "HouseBay": dict(src="bay_window_house_front", size=(760, 860, 900), fit_yaw=180, front="-X (the bay)",
                         note="the neighbour"),
        "StreetLampT": dict(src="street_lamp", size=(60, 60, 400), fit_yaw=0, front="any"),
        "WinterTree": dict(src="winter_tree", size=(420, 560, 650), fit_yaw=0, front="any"),
        "PrivetHedge": dict(src="privet_hedge", size=(65, 220, 130), fit_yaw=90, front="either side", note="made long along X: turned"),
        "PrivetBush": dict(src="privet_hedge", size=(70, 120, 80), fit_yaw=90, front="either side", note="under the windows"),
        "GardenGate": dict(src="garden_wall_gate", size=(40, 260, 130), fit_yaw=0, front="either side"),
        "Dustbin": dict(src="dustbin", size=(55, 55, 85), fit_yaw=0, front="any"),
        "BicycleT": dict(src="bicycle", size=(175, 56, 105), fit_yaw=0, front="along X"),
    },
    "kitchen": {
        "KitchenTableT": dict(src="kitchen_table", size=(190, 95, 77), fit_yaw=90, front="any", note="made long along Y: turned"),
        "KitchenChairT": dict(src="kitchen_chair", size=(48, 44, 95), fit_yaw=0, front="+X (the seat's front)",
                              note="each chair turned by its own yaw in make_sets.py"),
        "KitchenRange": dict(src="kitchen_range", size=(90, 66, 98), fit_yaw=-90, front="-Y (into the room from the +Y wall)",
                             note="oven door was +X as made"),
        "KitchenCupboardsSink": dict(src="kitchen_cupboards", size=(250, 64, 128), fit_yaw=-90,
                                     front="-Y (into the room)", note="the sink comes to the -X end; 128 is to the tap's top, the worktop is at 92"),
        "KitchenCupboardsPlain": dict(src="kitchen_cupboards", size=(175, 56, 92), fit_yaw=-90, keep_span=("y", 0.0, 0.72),
                                      front="-Y (into the room)",
                                      note="the same run with its sink end cut off; its cut end meets the sink run's closed end; same scale as the sink run (worktop 92)"),
        "KitchenPendant": dict(src="kitchen_pendant", size=(55, 55, 93), fit_yaw=0, front="any",
                               note="origin at the shade's rim; the cord reaches the 290 cm ceiling from z 197"),
        "KitchenDresser": dict(src="kitchen_dresser", size=(45, 160, 185), fit_yaw=0, front="+X (plates on show)",
                               note="against the -X wall, made 102 cm deep: pressed to 45"),
    },
}


def main():
    which = sys.argv[1]
    only = sys.argv[sys.argv.index("--only") + 1].split(",") if "--only" in sys.argv else None
    os.makedirs(OUT, exist_ok=True)
    manifest_path = os.path.join(REPO, "Handoff", "props", "manifest_generated_tripo_%s.json" % which)
    manifest = json.load(open(manifest_path, encoding="utf8")) if os.path.exists(manifest_path) else {}
    for name, p in SETS[which].items():
        if only and name not in only:
            continue
        dst = os.path.join(OUT, "SM_%s.glb" % name)
        cmd = [BLENDER, "-b", "--factory-startup", "--python", os.path.join(REPO, "Handoff", "props", "scripts", "fit_generated.py"),
               "--", os.path.join(SRC, p["src"] + ".glb"), dst, "--name", name,
               "--size", *[str(v) for v in p["size"]], "--yaw", str(p["fit_yaw"]), "--tris", "40000", "--slot", name]
        if p.get("square"):
            cmd.append("--square")
        if "keep_span" in p:
            cmd += ["--keep-span", *[str(v) for v in p["keep_span"]]]
        if "keep_above" in p:
            cmd += ["--keep-above", str(p["keep_above"])]
        run = subprocess.run(cmd, capture_output=True, text=True)
        lines = [l for l in run.stdout.splitlines() if l.startswith("FIT")]
        print("\n".join(lines) if lines else run.stdout[-2000:] + run.stderr[-2000:])
        manifest[name] = {
            "file": "generated/tripo/SM_%s.glb" % name, "set": which.capitalize(), "size_cm": list(p["size"]),
            "origin": "middle of the footprint on the floor", "slot": name, "front": p["front"], "fit_yaw": p["fit_yaw"],
            "source": "Handoff/props_in/%s.glb (Tripo, made by Codex; receipt in devlog/tripo-generations.jsonl)" % p["src"],
            "texture": "generated (kept), one material slot", "note": p.get("note", ""),
        }
    with open(manifest_path, "w", encoding="utf8") as handle:
        json.dump(manifest, handle, indent=1)
    print("manifest", manifest_path)


if __name__ == "__main__":
    main()
