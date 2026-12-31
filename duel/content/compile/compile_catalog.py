#!/usr/bin/env python3
"""Compiles a folder of card folders into one catalog file for the engine. Stdlib only, Python 3.11+.

usage: compile_catalog.py CARDS_ROOT OUTPUT.tfcards

The folders are found and checked by scan, the schema and the collision rule; what they refuse is listed and left out, and the
valid cards still compile. Scripts are copied as text: only the engine runs them (duel/catalog reads the file, duel/lua/effects
judges the scripts, and `duel/catalog/check/check_cards.py` does all of it at once for an author).

The same cards always give the same bytes, whatever their folders are called and whatever order the file system lists them in.
A definition number is the position of the card in the order of ids, starting from 1: it is valid for one catalog only, and decks and
saves refer to ids and to the identity of the catalog.

Format (version 1), integers little endian: "TFCC", u32 version, u32 cards, u32 archetypes, u32 body length; the names of the
archetypes; the cards; SHA-256 of everything before it. A text is a u32 length and its UTF-8 bytes. A card is: id, name,
description; u8 kind, subtype, race, attribute, level, abilities, flags, 0; i32 atk, i32 def (-1 = unknown); u32 archetype bits;
u32 files; per file its name and its text. The codes of race and attribute are those of duel/import/map/map_card.py.
"""
import hashlib
import struct
import sys
import tomllib
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent / sub) for sub in ("scan", "collisions", "paths")]
sys.path[:0] = [str(HERE.parent.parent / "import" / sub) for sub in ("map", "reader")]
import card_paths  # noqa: E402
import collisions  # noqa: E402
import map_card  # noqa: E402
import scan  # noqa: E402

VERSION = 1
KIND = {"monster": 1, "spell": 2, "trap": 3}
SUBTYPE = {"normal": 0, "continuous": 1, "equip": 2, "field": 3, "quick-play": 4, "ritual": 5, "counter": 6}
RACE = {name: code for code, name in map_card.RACE.items()}
ATTRIBUTE = {name: code for code, name in map_card.ATTRIBUTE.items()}
ABILITY = {"effect": 1, "fusion": 2, "ritual": 4}
UNSUPPORTED_ABILITY = set()             # spirit, toon, union and gemini: the original game plays them (game_cards.js), this engine as Effect Monsters
FLAG_NO_ORDINARY, FLAG_RESTRICTED, FLAG_EXCLUSIVE = 1, 2, 4
MAX_ARCHETYPES = 32          # one bit each in CardFacts.archetypes
MAX_SCRIPTS = 12
MAX_SCRIPT_BYTES = 65536


def text(value):
    data = value.encode("utf-8") if isinstance(value, str) else value
    return struct.pack("<I", len(data)) + data


def scripts_of(folder):
    """[(file name, bytes)] in name order: effects and summons. The AI hints are not part of the rules."""
    out = []
    for path in sorted(folder.iterdir(), key=lambda p: p.name):
        role = card_paths.classify(path.name)
        if role and role[0] in ("effect-script", "summon-script") and path.is_file() and not path.is_symlink():
            out.append((path.name, path.read_bytes().replace(b"\r\n", b"\n")))
    return out


def problem_of(card, scripts):
    """Why the engine cannot play a card that the schema accepts, or None."""
    bad = sorted(UNSUPPORTED_ABILITY & set(card.get("abilities", [])))
    if bad:
        return f"the ability {bad[0]!r} is not supported yet"
    if len(scripts) > MAX_SCRIPTS:
        return f"more than {MAX_SCRIPTS} scripts"
    for name, data in scripts:
        if len(data) > MAX_SCRIPT_BYTES:
            return f"{name}: larger than {MAX_SCRIPT_BYTES} bytes"
        try:
            data.decode("utf-8")
        except UnicodeDecodeError:
            return f"{name}: not valid UTF-8"
    return None


def flags_of(card):
    summon = card.get("summon", {})
    flags = 0 if summon.get("normal", True) else FLAG_NO_ORDINARY
    return flags | {"restricted": FLAG_RESTRICTED, "exclusive": FLAG_EXCLUSIVE}.get(summon.get("special"), 0)


def stat(value):
    return -1 if value == "?" or value is None else value


def encode_card(card, scripts, archetypes):
    bits = 0
    for name in card.get("archetypes", []):
        bits |= 1 << archetypes.index(name)
    abilities = sum(bit for name, bit in ABILITY.items() if name in card.get("abilities", []))
    monster = card["type"] == "monster"
    out = text(card["id"]) + text(card["name"]) + text(card.get("description", ""))
    out += struct.pack("<8B", KIND[card["type"]], SUBTYPE[card.get("subtype", "normal")], RACE[card["race"]] if monster else 0,
                       ATTRIBUTE[card["attribute"]] if monster else 0, card.get("level", 0), abilities, flags_of(card), 0)
    out += struct.pack("<iiII", stat(card["atk"]) if monster else 0, stat(card["def"]) if monster else 0, bits, len(scripts))
    return out + b"".join(text(name) + text(data) for name, data in scripts)


def encode(cards):
    """`cards`: [(card table, scripts)]. Raises ValueError when they need more archetypes than there are bits."""
    archetypes = sorted({a for card, _ in cards for a in card.get("archetypes", [])})
    if len(archetypes) > MAX_ARCHETYPES:
        raise ValueError(f"{len(archetypes)} archetypes, the engine knows {MAX_ARCHETYPES}")
    ordered = sorted(cards, key=lambda c: c[0]["id"])
    body = b"".join(text(a) for a in archetypes) + b"".join(encode_card(c, s, archetypes) for c, s in ordered)
    head = b"TFCC" + struct.pack("<IIII", VERSION, len(ordered), len(archetypes), len(body))
    return head + body + hashlib.sha256(head + body).digest()


def compile_folder(root):
    """Returns (bytes or None, number of cards, [(folder, reason)])."""
    root = Path(root)
    found = scan.discover(root)
    refused = [(folder, d["observed"]) for folder, diags in found["rejected"] for d in diags]
    kept, _quarantined, diags = collisions.resolve_collisions(found["cards"])
    refused += [(d["file"], d["observed"]) for d in diags]
    if found["truncated"]:
        refused.append((".", found["truncated"]))
    cards = []
    for item in kept:
        folder = root / item["folder"]
        card = tomllib.loads((folder / "card.toml").read_text(encoding="utf-8"))
        scripts = scripts_of(folder)
        why = problem_of(card, scripts)
        if why:
            refused.append((item["folder"], why))
        else:
            cards.append((card, scripts))
    if not cards:
        return None, 0, sorted(refused)
    return encode(cards), len(cards), sorted(refused)


def main(argv):
    if len(argv) != 3:
        print("usage: compile_catalog.py CARDS_ROOT OUTPUT.tfcards", file=sys.stderr)
        return 2
    try:
        data, count, refused = compile_folder(argv[1])
    except ValueError as e:
        print(f"error: {e}", file=sys.stderr)
        return 1
    for folder, why in refused:
        print(f"refused {folder}: {why}")
    if data is None:
        print("no valid card", file=sys.stderr)
        return 1
    Path(argv[2]).write_bytes(data)
    print(f"{count} cards, {len(refused)} problems, {len(data)} bytes")
    return 1 if refused else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
