#!/usr/bin/env python3
"""Stage installable TF1Effects cards without depending on numeric directory names.

The only card identity in a TOML manifest is its root `id`. Legacy numeric
Lua-only directories remain supported. No input image/source files are edited.
This script runs on the Linux host after PSPDEV packaging, never inside PSPDEV or the PSP.
"""
from __future__ import annotations

import argparse
import re
import shutil
import sys
import tempfile
from pathlib import Path

SAFE_DIR = re.compile(r"[A-Za-z0-9_-]+\Z")
ROOT_ID = re.compile(r"^\s*id\s*=\s*(\d+)\s*(?:#.*)?$", re.ASCII)
ROOT_SCHEMA = re.compile(r"^\s*schema_version\s*=\s*(2)\s*(?:#.*)?$", re.ASCII)
ROOT_MODE = re.compile(r'^\s*mode\s*=\s*"([^"]+)"\s*(?:#.*)?$')
STAGED = ("card.toml", "effect.lua", "cardh.gim", "cardm.gim", "thumbnail.gim")
# Must match include/tf1_lua_engine.h and include/tf1_dynamic_cards.h.
LUA_CARD_CAPACITY = 24
CUSTOM_CARD_CAPACITY = 24


class StageError(Exception):
    pass


def identity(toml: Path) -> tuple[int, str | None]:
    ids: list[int] = []
    versions: list[int] = []
    modes: list[str] = []
    try:
        contents = toml.read_text(encoding="utf-8")
    except (OSError, UnicodeError) as exc:
        raise StageError(f"Cannot read {toml}: {exc}") from exc
    multiline = None
    for line in contents.splitlines():
        stripped = line.strip()
        if multiline:
            if multiline in stripped:
                multiline = None
            continue
        if stripped.startswith("["):  # only root properties are authoritative
            break
        if not stripped or stripped.startswith("#"):
            continue  # comments are never multiline-string openers
        # TOML multiline descriptions may themselves contain `id =` lines.
        for delimiter in ('"""', "'''"):
            if stripped.count(delimiter) % 2:
                multiline = delimiter
                break
        found = ROOT_ID.match(line)
        if found:
            ids.append(int(found.group(1)))
        elif re.match(r"^\s*id\s*=", line):
            raise StageError(f"{toml}: invalid root id")
        found = ROOT_SCHEMA.match(line)
        if found:
            versions.append(int(found.group(1)))
        elif re.match(r"^\s*schema_version\s*=", line):
            raise StageError(f"{toml}: invalid schema_version")
        found = ROOT_MODE.match(line)
        if found:
            modes.append(found.group(1))
        elif re.match(r"^\s*mode\s*=", line):
            raise StageError(f"{toml}: invalid root mode")
    if multiline:
        raise StageError(f"{toml}: unterminated multiline text")
    if len(ids) != 1 or not (4000 <= ids[0] <= 6957):
        raise StageError(f"{toml}: missing, duplicate or invalid root id")
    if versions != [2]:
        raise StageError(f"{toml}: missing, duplicate or unsupported schema_version (requires 2)")
    if len(modes) > 1 or (modes and modes[0] != "vanilla_effect"):
        raise StageError(f"{toml}: duplicate or unsupported root mode")
    return ids[0], (modes[0] if modes else None)


def stage_cards(project: Path, output: Path, include_heroes: bool, lua_engine: bool,
                include_standby: bool = False, include_event_batch: bool = False,
                include_symbolic_batch: bool = False,
                include_end_phase_batch: bool = False,
                include_battle_batch: bool = False,
                include_identity_batch: bool = False,
                include_scoped_observers: bool = False) -> list[tuple[int, str]]:
    if sum([include_event_batch, include_symbolic_batch, include_end_phase_batch, include_battle_batch, include_identity_batch, include_scoped_observers]) > 1:
        raise StageError("Choose only one HERO test batch profile")
    sources = [(project / "cards", False)]
    if include_scoped_observers:
        sources.append((project / "examples/5G10_67_scoped_observers/cards", True))
    elif include_identity_batch:
        sources.append((project / "examples/5G10_65_identity_hero_batch/cards", True))
    elif include_battle_batch:
        sources.append((project / "examples/5G10_64_battle_hero_batch/cards", True))
    elif include_end_phase_batch:
        sources.append((project / "examples/5G10_63_end_phase_hero_batch/cards", True))
    elif include_symbolic_batch:
        sources.append((project / "examples/5G10_59_symbolic_hero_batch/cards", True))
    elif include_event_batch:
        # A single active test profile per original HERO ID: never stage two
        # different effect.lua files for the same vanilla card in one release.
        sources.append((project / "examples/5G10_58_level4_multi_event/cards", True))
    else:
        if include_heroes:
            sources.append((project / "examples/5G10_53_vanilla_heroes/cards", True))
        if include_standby:
            sources.append((project / "examples/5G10_57_standby_hero/cards", True))
    found_names: set[str] = set()
    found_ids: dict[int, Path] = {}
    planned: list[tuple[Path, str, list[str]]] = []
    summary: list[tuple[int, str]] = []
    lua_count = 0
    custom_count = 0

    for source_root, example in sources:
        if not source_root.is_dir():
            raise StageError(f"Missing card source directory: {source_root}")
        for folder in sorted(source_root.iterdir()):
            if not folder.is_dir() or folder.name.startswith("."):
                continue
            # Ignore unrelated directories, but fail on invalid authoring dirs.
            present = [name for name in STAGED if (folder / name).is_file()]
            if not present:
                continue
            if not SAFE_DIR.fullmatch(folder.name):
                raise StageError(f"Invalid card directory name: {folder.name!r}")
            if folder.name in found_names:
                raise StageError(f"Duplicate card directory: {folder.name!r}")
            manifest = folder / "card.toml"
            if manifest.is_file():
                card_id, mode = identity(manifest)
                if folder.name.isdecimal() and int(folder.name) != card_id:
                    raise StageError(f"Numeric folder {folder.name} disagrees with TOML id {card_id}")
            elif folder.name.isdecimal() and "effect.lua" in present and not example:
                # Legacy Lua-only overrides have no TOML. Do not break them.
                card_id, mode = int(folder.name), None
            else:
                raise StageError(f"Missing card.toml in named directory {folder}")
            if card_id in found_ids:
                raise StageError(f"Card id {card_id} appears twice: {found_ids[card_id]} and {folder}")
            if example and mode != "vanilla_effect":
                raise StageError(f"Example {folder} must use mode='vanilla_effect'")
            # A vanilla-effect override without Lua is never useful, even
            # when it lives in cards/ rather than examples/.
            if mode == "vanilla_effect" and (not lua_engine or "effect.lua" not in present):
                raise StageError(f"Vanilla effect {folder} requires an effect.lua and LUA_ENGINE=1")
            if not lua_engine:
                present = [name for name in present if name != "effect.lua"]
            if "effect.lua" in present:
                lua_count += 1
                if lua_count > LUA_CARD_CAPACITY:
                    raise StageError(f"Lua card limit exceeded: {lua_count} > {LUA_CARD_CAPACITY}")
            # Original vanilla-effect manifest is NOT a new custom database card.
            if manifest.is_file() and mode != "vanilla_effect":
                custom_count += 1
                if custom_count > CUSTOM_CARD_CAPACITY:
                    raise StageError(f"New-card database limit exceeded: {custom_count} > {CUSTOM_CARD_CAPACITY}")
            if mode == "vanilla_effect" and any(name.endswith(".gim") for name in present):
                raise StageError(f"Vanilla effect-only directory must not supply artwork: {folder}")
            found_names.add(folder.name)
            found_ids[card_id] = folder
            summary.append((card_id, folder.name))
            planned.append((folder, folder.name, present))

    output.parent.mkdir(parents=True, exist_ok=True)
    # Validate all inputs before replacing any previously staged release.
    with tempfile.TemporaryDirectory(prefix=".tf1-card-stage-", dir=output.parent) as tmp:
        staging = Path(tmp) / "cards"
        staging.mkdir()
        for source, name, files in planned:
            target = staging / name
            target.mkdir()
            for filename in files:
                shutil.copy2(source / filename, target / filename)
        if output.exists():
            if not output.is_dir():
                raise StageError(f"Release cards path is not a directory: {output}")
            shutil.rmtree(output)
        staging.rename(output)
    return summary


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project", type=Path, default=Path("."))
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--include-heroes", choices=["0", "1"], default="0")
    parser.add_argument("--lua-engine", choices=["0", "1"], default="1")
    parser.add_argument("--include-standby", choices=["0", "1"], default="0")
    parser.add_argument("--include-event-batch", choices=["0", "1"], default="0")
    parser.add_argument("--include-symbolic-batch", choices=["0", "1"], default="0")
    parser.add_argument("--include-end-phase-batch", choices=["0", "1"], default="0")
    parser.add_argument("--include-battle-batch", choices=["0", "1"], default="0")
    parser.add_argument("--include-identity-batch", choices=["0", "1"], default="0")
    parser.add_argument("--include-scoped-observers", choices=["0", "1"], default="0")
    args = parser.parse_args()
    try:
        staged = stage_cards(args.project.resolve(), args.output.resolve(),
                             args.include_heroes == "1", args.lua_engine == "1",
                             args.include_standby == "1", args.include_event_batch == "1",
                             args.include_symbolic_batch == "1",args.include_end_phase_batch == "1",
                             args.include_battle_batch == "1", args.include_identity_batch == "1",
                             args.include_scoped_observers == "1")
    except StageError as exc:
        print(f"[TF1CARDS] ERROR: {exc}", file=sys.stderr)
        return 1
    print(f"[TF1CARDS] staged={len(staged)}")
    for cid, folder in staged:
        print(f"[TF1CARDS] id={cid} directory={folder}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
