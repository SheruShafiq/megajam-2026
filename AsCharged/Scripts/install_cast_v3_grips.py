"""The second cast's own finger curls (claude-cast, grip_curls_cast.json) as one-frame clips in /Game/Anim/<ClydeV3|JudgeV3|AxonV3>,
where ACFighter::SetBody looks first for a v3 body. Then save with save_all.py. Written during the jam (2026-11-13).

  python AsCharged/Scripts/install_cast_v3_grips.py
"""
import json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402
sys.path.insert(0, os.path.join(REPO, "Handoff", "anim", "scripts"))
from clip_film import patient  # noqa: E402

BODIES = {"clydev3": ("ClydeV3", "/Game/Characters/Accused/clydev3_ue/SkeletalMeshes/SK_ClydeV3.SK_ClydeV3"),
          "judgev3": ("JudgeV3", "/Game/Characters/Faceless/judgev3_ue/SkeletalMeshes/SK_JudgeV3.SK_JudgeV3"),
          "axonv3": ("AxonV3", "/Game/Characters/Brother/axonv3_ue/SkeletalMeshes/SK_AxonV3.SK_AxonV3")}
# the background figures' own relaxed hands (grip_curls_npc.json): python install_cast_v3_grips.py npc
NPC = {"npc_ponytail": ("NpcPonytail", "/Game/Characters/Wife/npc_ponytail_ue/SkeletalMeshes/SK_NpcPonytail.SK_NpcPonytail"),
       "npc_suitm": ("NpcSuitM", "/Game/Characters/Faceless/npc_suitm_ue/SkeletalMeshes/SK_NpcSuitM.SK_NpcSuitM"),
       "npc_casual": ("NpcCasual", "/Game/Characters/Faceless/npc_casual_ue/SkeletalMeshes/SK_NpcCasual.SK_NpcCasual"),
       "npc_suitw": ("NpcSuitW", "/Game/Characters/Wife/npc_suitw_ue/SkeletalMeshes/SK_NpcSuitW.SK_NpcSuitW")}
if len(sys.argv) > 1 and sys.argv[1] == "npc":
    BODIES = NPC
c = uemcp.Client(timeout=600)
curls = json.load(open(os.path.join(REPO, "Handoff/characters_in/meshy_20261113/fitted/" + ("npc/grip_curls_npc.json" if BODIES is NPC else "grip_curls_cast.json")), encoding="utf-8"))["poses"]
for key, (folder, mesh) in BODIES.items():
    poses = {k.replace("SheathedSword", "Sheath"): v for k, v in curls[key].items()}
    # ue_write_grips capitalises the body name into the folder
    r = patient(c.python, os.path.join(REPO, "Handoff/held/scripts/ue_write_grips.py"), {"body": folder, "folder": "/Game/Anim/" + folder, "mesh": mesh, "poses": poses})
    print(key, r)
