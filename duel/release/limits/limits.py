#!/usr/bin/env python3
"""Published list of supported formats, limits and known gaps (W14-I). Stdlib only, Python 3.11+.

usage: limits.py [--write]     prints the generated LIMITS.md; with --write stores it next to this file.
The limits are read from the source files that enforce them, so the page cannot drift: test_limits.py regenerates it and compares
with the committed LIMITS.md, and fails when a listed constant disappears from its file. Formats and gaps are curated lists; every
gap names the unknown id that records it, and the test checks that the id exists in a handoff report. Nothing here is a claim about
the original game: limits are engineering bounds of this engine.
"""
import re
import sys
from pathlib import Path

REPO = next(p for p in Path(__file__).resolve().parents if (p / "docs" / "duel-engine").is_dir())
HERE = Path(__file__).resolve().parent

# (area, file relative to the repository, constant, meaning)
LIMITS = [
    ("Card folder", "duel/content/parse/parse_card.py", "MAX_CARD_FILE_BYTES", "bytes of card.toml"),
    ("Card folder", "duel/content/paths/card_paths.py", "MAX_FILE_BYTES", "bytes of one file"),
    ("Card folder", "duel/content/paths/card_paths.py", "MAX_FOLDER_BYTES", "bytes of one card folder"),
    ("Card folder", "duel/content/paths/card_paths.py", "MAX_ENTRIES", "entries in one card folder"),
    ("Card folder", "duel/content/paths/card_paths.py", "MAX_PATH_BYTES", "UTF-8 bytes of a relative path"),
    ("Card folder", "duel/content/paths/card_paths.py", "MAX_COMPONENT_BYTES", "UTF-8 bytes of one path component"),
    ("Card folder", "duel/content/paths/card_paths.py", "MAX_DEPTH", "levels below the card folder"),
    ("Content root", "duel/content/scan/scan.py", "MAX_DIRECTORIES", "directories walked"),
    ("Content root", "duel/content/scan/scan.py", "MAX_CARD_FOLDERS", "card folders"),
    ("Content root", "duel/content/scan/scan.py", "MAX_DEPTH", "directory levels below the root"),
    ("Packs", "duel/content/pack/pack_schema.py", "MAX_SLOTS", "slots in a pack"),
    ("Packs", "duel/content/pack/pack_schema.py", "MAX_PRICE", "price"),
    ("Packs", "duel/content/pack/pack_schema.py", "MAX_WEIGHT", "weight of a slot entry"),
    ("Artwork", "duel/import/art/art.py", "MAX_ART_BYTES", "bytes of one artwork file"),
    ("Artwork", "duel/import/art/art.py", "MAX_DIMENSION", "pixels per side"),
    ("Import", "duel/import/ids/stable_ids.py", "MAX_EXTERNAL", "largest external numeric id"),
    ("Scripts", "duel/lua/malicious/lua_malicious.h", "MALG_MAX_STRING", "bytes produced by string.rep"),
    ("Scripts", "duel/lua/malicious/lua_malicious.h", "MALG_MAX_MOVE", "elements moved by table.move"),
    ("Scripts", "duel/lua/malicious/lua_malicious.h", "MALG_MAX_PATTERN", "bytes of a string pattern"),
    ("Scripts", "duel/lua/malicious/lua_malicious.h", "MALG_MAX_SUBJECT", "bytes matched against a pattern"),
    ("Scripts", "duel/lua/malicious/lua_malicious.h", "MALG_MAX_QUANTIFIERS", "quantifiers in a pattern"),
    ("Scripts", "duel/lua/effects/lua_effects.h", "LCARD_INSTRUCTIONS", "instructions of one script call"),
    ("Scripts", "duel/lua/effects/lua_effects.h", "LCARD_FILE_MAX", "bytes of one script file"),
    ("Cards", "duel/core/board/duel_board.h", "CARD_EFFECTS_MAX", "effects of one card"),
    ("Cards", "duel/core/board/duel_board.h", "CARD_AURAS_MAX", "continuous effects of one card"),
    ("Cards", "duel/content/compile/compile_catalog.py", "MAX_ARCHETYPES", "different archetypes in one catalog"),
    ("Cards", "duel/catalog/duel_catalog.h", "CATALOG_CARDS_MAX", "cards in one catalog"),
    ("Duel state", "duel/core/state/ids/duel_ids.h", "IDS_MAX_INSTANCES", "card instances in a duel"),
    ("Duel state", "duel/core/state/teams/duel_teams.h", "TEAMS_MAX_PLAYERS", "players in a duel"),
    ("Duel state", "duel/core/rules/chain-model/duel_chain.h", "CHAIN_MAX_LINKS", "links in one chain"),
    ("Duel state", "duel/core/rules/targets/duel_targets.h", "TARGETS_MAX", "targets of one effect"),
    ("Duel state", "duel/core/status/model/duel_status.h", "STATUS_MAX", "status entries"),
    ("Duel state", "duel/core/status/recompute/duel_recompute.h", "STATUS_VALUE_MAX", "magnitude of a status value"),
    ("Duel state", "duel/core/rules/windows/duel_windows.h", "TRIG_MAX_PENDING", "pending triggers"),
    ("Checkpoint", "duel/core/execution/checkpoint-write/duel_checkpoint.h", "CKPT_ENCODED_MAX", "bytes of an encoded checkpoint"),
    ("Media", "duel/media/animated/media_animated.h", "MANIM_FRAME_SCAN", "frames inspected in an animation"),
    ("Media", "duel/media/protocol/media_proto.h", "MPROTO_SLOTS", "request slots of the media worker"),
]

FORMATS = [
    ("Card definition", "card.toml (TOML subset of the content package specification), UTF-8", "validated by the schema"),
    ("Card script", "Lua 5.4 in a restricted sandbox with an instruction, memory and recursion budget", "run in a fresh sandbox"),
    ("Card catalog", "TFCC version 1, compiled from card folders by duel/content/compile", "a refused card is listed and kept out"),
    ("Artwork", "PNG and JPEG (structure walked: signature, header, data, end marker; bounds checked)", "decoded only by the media worker"),
    ("Animated artwork", "GIF, APNG and animated WebP are probed structurally (frames, duration); not decoded", "optional, skipped on failure"),
    ("Summon and attack clips", "files named summon.* and attack.* discovered next to the card; video extensions flagged", "optional, never change the duel"),
    ("Import source", "cardinfo database supplied by the user, US edition, normal, effect, spell and trap records", "no game data in the repository"),
    ("Checkpoint", "canonical encoding written atomically with a verified previous copy", "restore refuses inconsistent state"),
    ("Duel record", "journal of events with a state hash; the same seed gives the same transcript on Linux, Windows and macOS", "see the acceptance report"),
]

GAPS = [
    ("U-W12K-1", "The solo and Tag drivers play synthetic cards only. Cards of a catalog are played through duel/bridge/session, which no host calls yet."),
    ("U-W12L-1", "Tag Duel sharing rules at a partner rotation are not verified against the original (Q01 open)."),
    ("U-W11H-1", "The media presenter is not interleaved with duel advancement; media is not wired into the wasm build."),
    ("U-W13G-1", "Original monster effects are migrated as opaque original code; running each one is not shown."),
    ("U-W13H-1", "Spell and trap behavior is not bound or verified by the migration."),
    ("U-W13F-1", "Rarity, password and genre of imported cards are dropped."),
    ("U-W13I-1", "Two artwork files in a card folder reject the whole card, which differs from contract C04."),
    ("U-W09J-1", "No real capture of the original game exists: histories are engine-generated regression evidence, not fidelity."),
    ("U-W05E-1", "On Windows the checkpoint replace is remove-then-rename, not atomic."),
    ("U-W11D-1", "Media budgets are test values, not recommended settings."),
]

NOT_RUN = ["Sanitizers (not available on the development host)", "A second compiler on Linux",
           "macOS in the same run as the cross-platform comparison when no hosted runner was assigned",
           "Game data of any kind: every suite uses synthetic fixtures", "An independent review of any part"]


def value_of(file, name):
    text = (REPO / file).read_text(encoding="utf-8")
    m = re.search(rf"^(?:#define\s+{name}\s+|{name}\s*=\s*)(.+?)\s*(?:#.*|/\*.*)?$", text, re.M)
    if not m:
        raise KeyError(f"{name} not found in {file}")
    raw = m.group(1).strip().rstrip("uU")
    try:
        return str(eval(raw.replace("_", ""), {"__builtins__": {}}, {}))      # literals and * ** only; the sources are ours
    except Exception:
        return raw


def render():
    out = ["# Supported formats, measured limits and known gaps", "",
           "Generated by `duel/release/limits/limits.py`; do not edit by hand. The limits are the constants the code enforces, read",
           "from the listed files. They are engineering bounds of this engine, not properties of the original game.", "",
           "## Supported formats", "", "| Item | Format | Note |", "|---|---|---|"]
    out += [f"| {a} | {b} | {c} |" for a, b, c in FORMATS]
    out += ["", "## Limits", "", "| Area | Limit | Value | Source |", "|---|---|---|---|"]
    for area, file, name, meaning in LIMITS:
        out.append(f"| {area} | {meaning} | {value_of(file, name)} | `{file}` `{name}` |")
    out += ["", "## Known gaps", "", "Each gap is recorded as an unknown in a handoff report under `docs/duel-engine/reports/`.", "",
            "| Unknown | Gap |", "|---|---|"]
    out += [f"| {u} | {t} |" for u, t in GAPS]
    out += ["", "## Not run", ""] + [f"- {n}" for n in NOT_RUN] + [""]
    return "\n".join(out)


def main(argv):
    text = render()
    if "--write" in argv:
        (HERE / "LIMITS.md").write_text(text, encoding="utf-8", newline="\n")
    else:
        sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
