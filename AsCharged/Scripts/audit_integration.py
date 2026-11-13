"""Offline handoff check: source cues, imported assets, cook rules and optional loose cooked output.

No editor, generation or game launch. Exit 1 for a missing required file or cook rule.
This checks references and file presence, not animation contacts, sound quality or runtime loading.
  python AsCharged/Scripts/audit_integration.py [--cooked-content PATH] [--report PATH]
"""
import argparse
import json
from pathlib import Path
import re
import wave

ROOT = Path(__file__).resolve().parents[2]
CONTENT = ROOT / "AsCharged/Content"
# These are the current cast's essential action/hold clips, beyond literal /Game paths in the source.
# Optional clips with code fallbacks are deliberately not requirements.
CLIPS = {
    "Accused": "Idle Walk_F Pistol_Aim Pistol_Fire Reload Guard_Knife Deflect_Knife Grip_Knife_L Grip_Pistol_R Death_A",
    "Wife": "Idle Walk_F Atk_Cut Atk_Sweep Atk_Thrust Atk_Heavy Atk_Parried Grip_Knife_R Plead Fall_Knees",
    "Brother": "Idle Walk_F Pistol_Aim Pistol_Fire Grip_Pistol_R Fall_Back",
    "Judge": "Preside Gavel_Strike Grip_Gavel_R Grip_Paper_L Grip_Rest_L Grip_Rest_R",
}


def audit(cooked_content=None):
    files = sorted((ROOT / "AsCharged/Source/AsCharged").glob("*.cpp"))
    source = "\n".join(p.read_text(encoding="utf-8-sig") for p in files)
    # Remove comments without stripping // inside string literals.
    source = re.sub(r'"(?:\\.|[^"\\])*"|//[^\n]*|/\*[\s\S]*?\*/',
                    lambda m: m[0] if m[0].startswith('"') else " ", source)
    literals = set(re.findall(r'TEXT\("([^"\n]+)"\)', source))
    wavs = {p.stem for p in (ROOT / "AsCharged/SourceAudio").glob("*.wav")}
    imported = {p.stem[2:] for p in (CONTENT / "Audio").glob("S_*.uasset")}
    direct = set(re.findall(r'UACSoundBank::(?:Play|Music|Ambience|Duration)\([^;]*?TEXT\("([^"\n]+)"\)', source))
    # Also covers the director's count array and other indirect named cues. Dynamic names are a manual review.
    sounds = direct | (literals & (wavs | imported)) | {s for s in literals if s.startswith(("vo_", "gr_")) and not s.endswith("_")}
    required = {f"Audio/S_{s}.uasset" for s in sounds}
    required.update(f"Anim/{body}/A_{clip}.uasset" for body, clips in CLIPS.items() for clip in clips.split())
    hard_refs = {p[6:].split(".")[0] + ".uasset" for p in re.findall(
        r'ConstructorHelpers::FObjectFinder<[^>]+>\s+\w+\(TEXT\("(/Game/[^"%]+)"\)', source)}
    for value in literals:
        if value.startswith("/Game/") and "%" not in value and "." in value:
            required.add(value[6:].split(".")[0] + ".uasset")

    settings = (ROOT / "AsCharged/Config/DefaultGame.ini").read_text(encoding="utf-8-sig")
    cook_dirs = re.findall(r'^\+DirectoriesToAlwaysCook=\(Path="/Game/([^"]+)"\)', settings, re.M)
    maps = re.findall(r'^\+MapsToCook=\(FilePath="/Game/([^"]+)"\)', settings, re.M)
    required.update(m + ".umap" for m in maps)
    errors = []
    for expected in ("Maps/L_Boot", "Maps/L_Main"):
        if expected not in maps:
            errors.append(f"Map not explicitly cooked: {expected}")
    for asset in sorted(required):
        path = CONTENT / asset
        if not path.is_file():
            errors.append(f"Missing imported asset: {asset}")
        else:
            with path.open("rb") as handle:
                if handle.read(64).startswith(b"version https://git-lfs.github.com/spec/v1"):
                    errors.append(f"Unfetched LFS asset: {asset}")
        if asset not in hard_refs and not asset.endswith(".umap") and not any(asset.startswith(folder + "/") for folder in cook_dirs):
            errors.append(f"Runtime-loaded asset has no always-cook directory: {asset}")
        if cooked_content and not (cooked_content / asset).is_file():
            errors.append(f"Missing loose cooked asset: {asset}")
    durations = {}
    for name in sorted(sounds):
        path = ROOT / "AsCharged/SourceAudio" / (name + ".wav")
        if not path.is_file():
            errors.append(f"Missing source sound: {name}")
            continue
        try:
            with wave.open(str(path)) as handle:
                durations[name] = round(handle.getnframes() / handle.getframerate(), 3)
                if handle.getnframes() == 0:
                    errors.append(f"Empty source sound: {name}")
        except (wave.Error, EOFError) as error:
            errors.append(f"Invalid source sound {name}: {error}")
    return {
        "errors": errors,
        "required_assets": len(required),
        "referenced_sounds": len(sounds),
        "essential_clips": sum(len(c.split()) for c in CLIPS.values()),
        "cooked_content_checked": str(cooked_content) if cooked_content else None,
        "referenced_voice_seconds": {n: s for n, s in durations.items() if n.startswith("vo_")},
        "unwired_voice_and_grunt_files": sorted(n for n in wavs - sounds if n.startswith(("vo_", "gr_"))),
        "limits": "File/reference check only. Dynamic names outside the named-cue tables, animation contacts, final mix, package launch and visual quality need separate verification.",
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cooked-content", type=Path, help="Loose AsCharged/Content directory from an existing cook; does not run a cook")
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    result = audit(args.cooked_content)
    output = json.dumps(result, indent=2) + "\n"
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(output, encoding="utf-8")
    print(output, end="")
    return bool(result["errors"])


if __name__ == "__main__":
    raise SystemExit(main())
