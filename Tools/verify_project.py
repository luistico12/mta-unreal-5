#!/usr/bin/env python3
"""Static checks for the MTA Unreal project.

Runs without Unreal Engine: validates the .uproject, local include paths,
brace/paren balance, ASCII-only source, generated.h include order and the
presence of the config files. Exits non-zero on any problem.
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "Source"
ERRORS: list[str] = []


def err(msg: str) -> None:
    ERRORS.append(msg)


def strip_code(text: str) -> str:
    """Remove comments and string/char literals so brackets can be counted."""
    out: list[str] = []
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if c == "/" and nxt == "/":
            while i < n and text[i] != "\n":
                i += 1
            continue
        if c == "/" and nxt == "*":
            i += 2
            while i + 1 < n and not (text[i] == "*" and text[i + 1] == "/"):
                i += 1
            i += 2
            continue
        if c in ('"', "'"):
            quote = c
            i += 1
            while i < n:
                if text[i] == "\\":
                    i += 2
                    continue
                if text[i] == quote:
                    i += 1
                    break
                i += 1
            out.append(" ")
            continue
        out.append(c)
        i += 1
    return "".join(out)


def check_brackets(path: Path, code: str) -> None:
    pairs = {"{": "}", "(": ")", "[": "]"}
    closing = {v: k for k, v in pairs.items()}
    stacks: dict[str, list[int]] = {k: [] for k in pairs}
    line = 1
    for ch in code:
        if ch == "\n":
            line += 1
        elif ch in pairs:
            stacks[ch].append(line)
        elif ch in closing:
            opener = closing[ch]
            if not stacks[opener]:
                err(f"{path.relative_to(ROOT)}: unmatched '{ch}' at line {line}")
            else:
                stacks[opener].pop()
    for opener, lines in stacks.items():
        if lines:
            err(f"{path.relative_to(ROOT)}: {len(lines)} unclosed '{opener}' (first at line {lines[0]})")


def check_uproject() -> None:
    proj_path = ROOT / "MTAUnreal.uproject"
    if not proj_path.exists():
        err("MTAUnreal.uproject is missing")
        return
    try:
        proj = json.loads(proj_path.read_text(encoding="utf-8"))
    except json.JSONDecodeError as exc:
        err(f"MTAUnreal.uproject is not valid JSON: {exc}")
        return
    if proj.get("FileVersion") != 3:
        err("uproject FileVersion must be 3")
    if proj.get("EngineAssociation") != "5.9":
        err('uproject EngineAssociation must be "5.9"')
    modules = proj.get("Modules", [])
    names = [m.get("Name") for m in modules]
    if "MTAUnreal" not in names:
        err("uproject must list the MTAUnreal module")
    for m in modules:
        if m.get("Name") == "MTAUnreal":
            if m.get("Type") != "Runtime":
                err("module MTAUnreal must be Type Runtime")
            if m.get("LoadingPhase") != "Default":
                err("module MTAUnreal must be LoadingPhase Default")
    plugins = {p.get("Name"): p for p in proj.get("Plugins", [])}
    pmp = plugins.get("ProceduralMeshComponent")
    if not pmp or not pmp.get("Enabled"):
        err("ProceduralMeshComponent plugin must be enabled")


def check_sources() -> None:
    if not SOURCE.exists():
        err("Source directory is missing")
        return
    files = sorted(p for p in SOURCE.rglob("*") if p.suffix in (".h", ".cpp", ".cs"))
    if not files:
        err("no source files found")
    local_names = {p.name for p in SOURCE.rglob("*.h")} | {"UI/MTAGameUI.h"}

    def is_local(inc: str) -> bool:
        return inc in local_names or inc.startswith("Core/") or inc.startswith("UI/")
    for path in files:
        try:
            text = path.read_text(encoding="utf-8")
        except UnicodeDecodeError:
            err(f"{path.relative_to(ROOT)} is not valid UTF-8")
            continue
        rel = path.relative_to(ROOT)
        if any(ord(ch) > 127 for ch in text):
            err(f"{rel}: non-ASCII character found")
        if not text.endswith("\n"):
            err(f"{rel}: file does not end with a newline")
        if "\r" in text:
            err(f"{rel}: CRLF line endings")
        if path.suffix == ".h":
            includes = re.findall(r'^#include\s+"([^"]+)"', text, re.M)
            for inc in includes:
                if inc.endswith(".generated.h"):
                    expected = path.stem + ".generated.h"
                    if inc != expected:
                        err(f"{rel}: generated include '{inc}' should be '{expected}'")
                    continue
                candidates = [path.parent / inc, SOURCE / "MTAUnreal" / inc, SOURCE / inc]
                if is_local(inc) and not any(c.exists() for c in candidates):
                    err(f"{rel}: local include '{inc}' not found")
            if "GENERATED_BODY()" in text:
                if not includes or not includes[-1].endswith(".generated.h"):
                    err(f"{rel}: {path.stem}.generated.h must be the last include")
            if "UCLASS" in text and "GENERATED_BODY()" not in text:
                err(f"{rel}: UCLASS without GENERATED_BODY")
        elif path.suffix == ".cpp":
            for inc in re.findall(r'^#include\s+"([^"]+)"', text, re.M):
                if inc.endswith(".generated.h"):
                    continue
                candidates = [path.parent / inc, SOURCE / "MTAUnreal" / inc, SOURCE / inc]
                if is_local(inc) and not any(c.exists() for c in candidates):
                    err(f"{rel}: local include '{inc}' not found")
        if path.suffix in (".h", ".cpp"):
            check_brackets(path, strip_code(text))
            for bad in ("Row_Placeholder", "TODO", "FIXME"):
                if bad in text:
                    err(f"{rel}: stray marker '{bad}'")


def check_config() -> None:
    for rel in ("Config/DefaultEngine.ini", "Config/DefaultGame.ini", "Config/DefaultInput.ini",
                "Source/MTAUnreal.Target.cs", "Source/MTAUnrealEditor.Target.cs",
                "Source/MTAUnreal/MTAUnreal.Build.cs"):
        p = ROOT / rel
        if not p.exists() or p.stat().st_size == 0:
            err(f"{rel} is missing or empty")
    engine_ini = (ROOT / "Config/DefaultEngine.ini").read_text(encoding="utf-8") if (ROOT / "Config/DefaultEngine.ini").exists() else ""
    for needle in ("GameDefaultMap=/Engine/Maps/Entry", "GlobalDefaultGameMode=/Script/MTAUnreal.MTAGameMode",
                   "EditorStartupMap=/Engine/Maps/Entry"):
        if needle not in engine_ini:
            err(f"DefaultEngine.ini does not contain '{needle}'")
    build_cs = (ROOT / "Source/MTAUnreal/MTAUnreal.Build.cs").read_text(encoding="utf-8") if (ROOT / "Source/MTAUnreal/MTAUnreal.Build.cs").exists() else ""
    for dep in ('"Core"', '"CoreUObject"', '"Engine"', '"Slate"', '"SlateCore"', '"ProceduralMeshComponent"', '"Json"'):
        if dep not in build_cs:
            err(f"MTAUnreal.Build.cs does not list dependency {dep}")
    for rel in ("Source/MTAUnreal.Target.cs", "Source/MTAUnrealEditor.Target.cs"):
        target_cs = (ROOT / rel).read_text(encoding="utf-8") if (ROOT / rel).exists() else ""
        for needle in ("BuildSettingsVersion.V8", "EngineIncludeOrderVersion.Unreal5_9"):
            if needle not in target_cs:
                err(f"{rel} does not contain '{needle}'")


# Headers that UE 5.9's include order (Unreal5_9) needs explicitly instead of
# relying on transitive engine includes.
UE59_REQUIRED_INCLUDES = {
    "Source/MTAUnreal/UI/MTAGameUI.cpp": [
        "Brushes/SlateColorBrush.h",
        "Fonts/SlateFontInfo.h",
        "Input/Reply.h",
        "Layout/Margin.h",
        "Layout/Visibility.h",
        "Styling/CoreStyle.h",
        "Styling/SlateColor.h",
        "Types/SlateEnums.h",
    ],
    "Source/MTAUnreal/UI/MTAGameUI.h": ["UObject/WeakObjectPtrTemplates.h"],
    "Source/MTAUnreal/MTAPlayerController.cpp": ["InputCoreTypes.h", "Templates/Casts.h"],
    "Source/MTAUnreal/MTAAudio.h": ["UObject/ObjectPtr.h"],
    "Source/MTAUnreal/MTAAsteroid.cpp": ["Math/RandomStream.h", "Math/RotationMatrix.h"],
    "Source/MTAUnreal/MTASpaceBackdrop.cpp": ["Math/RandomStream.h", "Math/RotationMatrix.h", "Math/Transform.h"],
    "Source/MTAUnreal/MTAPawn.cpp": ["Math/Quat.h", "Math/RotationMatrix.h"],
    "Source/MTAUnreal/MTAStation.cpp": ["Math/RotationMatrix.h"],
    "Source/MTAUnreal/MTAStationInterior.cpp": ["Math/RotationMatrix.h"],
    "Source/MTAUnreal/MTAStorage.cpp": ["Misc/DateTime.h"],
    "Source/MTAUnreal/MTAVisuals.cpp": ["UObject/UObjectGlobals.h", "Math/Transform.h"],
}


def check_ue59_includes() -> None:
    for rel, includes in UE59_REQUIRED_INCLUDES.items():
        path = ROOT / rel
        if not path.exists():
            err(f"{rel} is missing")
            continue
        text = path.read_text(encoding="utf-8")
        for inc in includes:
            if f'#include "{inc}"' not in text:
                err(f"{rel} must include '{inc}' for UE 5.9 include order")


def main() -> int:
    check_uproject()
    check_sources()
    check_config()
    check_ue59_includes()
    if ERRORS:
        print(f"verify_project: {len(ERRORS)} problem(s)")
        for e in ERRORS:
            print("  - " + e)
        return 1
    src = list(SOURCE.rglob("*"))
    n_h = sum(1 for p in src if p.suffix == ".h")
    n_cpp = sum(1 for p in src if p.suffix == ".cpp")
    print(f"verify_project: OK ({n_h} headers, {n_cpp} cpp files)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
