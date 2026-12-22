"""Migration of the normal-monster family (W13-F). Stdlib only, Python 3.11+.

Brings the NORMAL MONSTERS of a locally read original card database over to card folders:
  1. map every active record (map_card.map_database): the vocabulary and scales of W13-B, skips with a reason;
  2. keep the cards that are monsters whose only ability is `normal`; every other mapped card is DEFERRED to its family (effect
     monsters W13-G, spells and traps W13-H, fusion/ritual/toon/spirit/union families have no part yet) and listed with the family
     name, never dropped and never half-imported; skipped records are listed by the unsupported report (W13-E);
  3. give each card its stable id (original.<external id>, W13-D) and a provenance entry (W13-C) that carries no game data;
  4. write one folder per card with a single card.toml. A normal monster has no behavior, so there is nothing to bind to a
     provider and nothing for the per-effect verification (W12-J) to qualify: the verification dependency holds vacuously.
Writing is safe to repeat: a folder that already holds the same bytes is left alone, a folder that holds different bytes (for
example a card the player edited) is NOT overwritten and is reported as a conflict: reimport with edits is W13-J.
The card text and stats come from the user's own database and go only to the directories the caller names; the repository never
holds them. Provenance and reports are written to a separate directory so that the cards directory contains cards only.
"""
import json
import sys
from dataclasses import dataclass, field
from pathlib import Path

HERE = Path(__file__).resolve().parent
for sub in ("../map", "../reader", "../ids", "../provenance", "../unsupported", "../../content/schema"):
    sys.path.insert(0, str((HERE / sub).resolve()))
import map_card  # noqa: E402
import provenance  # noqa: E402
import stable_ids  # noqa: E402
import unsupported  # noqa: E402

FAMILY_OF_ABILITY = {"effect": "effect-monster", "fusion": "fusion", "ritual": "ritual", "toon": "toon", "spirit": "spirit",
                     "union": "union"}
FIELD_ORDER = ("id", "name", "description", "type", "race", "attribute", "level", "atk", "def", "abilities")


@dataclass
class Migration:
    folders: dict = field(default_factory=dict)       # folder name -> card.toml text
    cards: list = field(default_factory=list)         # migrated card tables, sorted by external id
    provenance: list = field(default_factory=list)
    deferred: list = field(default_factory=list)      # {"external_id", "family"} of mapped cards left to later parts
    unsupported: dict = field(default_factory=dict)   # the W13-E report


def is_normal(card):
    return card.get("type") == "monster" and card.get("abilities") == ["normal"]


def family_of(card):
    """The family a mapped card belongs to; `normal-monster` for the family this part migrates."""
    if card.get("type") in ("spell", "trap"):
        return card["type"]
    if is_normal(card):
        return "normal-monster"
    abilities = card.get("abilities", [])
    for a in abilities:
        if a in FAMILY_OF_ABILITY:
            return FAMILY_OF_ABILITY[a]
    return "other"


def toml_string(text):
    """A TOML basic string: backslash, quote and control characters escaped, everything else as is."""
    out = ['"']
    for ch in text:
        o = ord(ch)
        if ch == "\\":
            out.append("\\\\")
        elif ch == '"':
            out.append('\\"')
        elif o < 0x20 or o == 0x7F:
            out.append(f"\\u{o:04x}")
        else:
            out.append(ch)
    out.append('"')
    return "".join(out)


def toml_value(value):
    if isinstance(value, bool):
        raise ValueError("booleans are not used by the card schema")
    if isinstance(value, int):
        return str(value)
    if isinstance(value, str):
        return toml_string(value)
    if isinstance(value, list) and all(isinstance(v, str) for v in value):
        return "[" + ", ".join(toml_string(v) for v in value) + "]"
    raise ValueError(f"cannot write {value!r}")


def card_toml(card):
    """The text of card.toml for a mapped card: known fields in a fixed order, then nothing else."""
    extra = sorted(set(card) - set(FIELD_ORDER))
    if extra:
        raise ValueError(f"unexpected fields {extra}")
    lines = [f"{k} = {toml_value(card[k])}" for k in FIELD_ORDER if k in card]
    return "\n".join(lines) + "\n"


def folder_name(card):
    return "original-" + str(stable_ids.external_id(card["id"]))


def migrate(db):
    """Map and split a RawDatabase read by card_db_reader. Pure: nothing is written."""
    mapped = map_card.map_database(db)
    out = Migration()
    normals = []
    for card in mapped.cards:
        fam = family_of(card)
        if fam == "normal-monster":
            normals.append(card)
        else:
            out.deferred.append({"external_id": stable_ids.external_id(card["id"]), "family": fam})
    normals.sort(key=lambda c: stable_ids.external_id(c["id"]))
    out.deferred.sort(key=lambda d: (d["external_id"], d["family"]))
    out.cards = normals
    for card in normals:
        out.folders[folder_name(card)] = card_toml(card)
    out.provenance = provenance.for_cards(normals, db.records, db.language, id_to_index=db.id_to_index)
    out.unsupported = unsupported.build(mapped.skipped)
    return out


def write(migration, cards_root, report_dir):
    """Write the folders and the reports. Returns {"written", "unchanged", "conflicts"} as sorted folder-name lists.
    Existing different content is never replaced."""
    cards_root, report_dir = Path(cards_root), Path(report_dir)
    cards_root.mkdir(parents=True, exist_ok=True)
    report_dir.mkdir(parents=True, exist_ok=True)
    result = {"written": [], "unchanged": [], "conflicts": []}
    for name in sorted(migration.folders):
        target = cards_root / name / "card.toml"
        data = migration.folders[name].encode("utf-8")
        if target.exists():
            result["unchanged" if target.read_bytes() == data else "conflicts"].append(name)
            continue
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        result["written"].append(name)
    reports = {"provenance.json": migration.provenance, "deferred.json": migration.deferred,
               "unsupported.json": migration.unsupported}
    for fname, body in reports.items():
        text = json.dumps(body, sort_keys=True, separators=(",", ":"), ensure_ascii=False) + "\n"
        (report_dir / fname).write_text(text, encoding="utf-8", newline="\n")
    return result


def main(argv):
    if len(argv) != 4:
        print("usage: normal.py cardinfo_e.ehp CARDS_DIR REPORT_DIR", file=sys.stderr)
        return 2
    import card_db_reader
    try:
        db = card_db_reader.read_file(argv[1])
    except (OSError, card_db_reader.PackError) as error:
        print(f"cannot read card database: {error}", file=sys.stderr)
        return 2
    m = migrate(db)
    r = write(m, argv[2], argv[3])
    print(f"{len(m.cards)} normal monsters, {len(m.deferred)} deferred to later families, {m.unsupported['total']} unsupported; "
          f"written {len(r['written'])}, unchanged {len(r['unchanged'])}, conflicts {len(r['conflicts'])}")
    return 1 if r["conflicts"] else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
