"""Migration of the spell and trap families (W13-H). Stdlib only, Python 3.11+.

Same pipeline as the normal monsters (../normal/normal.py, whose card writer, TOML encoder and folder naming are reused, not copied):
map the local original database, keep the cards whose type is spell or trap, give each a stable id and a provenance entry, write one
card.toml per card. Spells and traps carry a subtype (normal, field, equip, continuous, quick-play, ritual for spells; normal,
counter, continuous for traps); a record whose icon has no schema subtype was skipped by the mapper and appears in the unsupported
report with its reason, never guessed.
What this part does NOT do: bind behavior. The effect of an original spell or trap lives in the original C code and stays opaque there
("opaque original behavior stays in C"); the migrated folder is a catalog definition (deck building, inspector, presentation). Each
migrated card is listed in `behavior` with the value `original-c`, meaning: its behavior is the original C one and no script binding
exists or is claimed; whether a given original effect can be bound and verified is the per-effect work of W12-J, not shown here.
Cards of the other families are deferred by name (monsters already belong to W13-F or to the effect-monster part); writing is
repeatable and never overwrites a folder whose bytes differ (reported as a conflict).
"""
import sys
from dataclasses import dataclass, field
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str((HERE / "../normal").resolve()))
import normal  # noqa: E402

FIELD_ORDER = ("id", "name", "description", "type", "subtype")
SPELL_SUBTYPES = ("normal", "field", "equip", "continuous", "quick-play", "ritual")
TRAP_SUBTYPES = ("normal", "counter", "continuous")


@dataclass
class SpellTrapMigration(normal.Migration):
    behavior: list = field(default_factory=list)      # [{"external_id", "behavior": "original-c", "subtype"}]


def is_spell_or_trap(card):
    return card.get("type") in ("spell", "trap")


def card_toml(card):
    """card.toml text of a spell or trap: only the fields of its kind, in a fixed order (the monster writer refuses `subtype`)."""
    extra = sorted(set(card) - set(FIELD_ORDER))
    if extra:
        raise ValueError(f"unexpected fields {extra}")
    return "\n".join(f"{k} = {normal.toml_value(card[k])}" for k in FIELD_ORDER if k in card) + "\n"


def migrate(db):
    """Map and split a RawDatabase. Pure: nothing is written."""
    mapped = normal.map_card.map_database(db)
    out = SpellTrapMigration()
    picked = []
    for card in mapped.cards:
        if is_spell_or_trap(card):
            allowed = SPELL_SUBTYPES if card["type"] == "spell" else TRAP_SUBTYPES
            if card.get("subtype") not in allowed:
                raise ValueError(f"{card['id']}: subtype {card.get('subtype')!r} is not a {card['type']} subtype")
            picked.append(card)
        else:
            out.deferred.append({"external_id": normal.stable_ids.external_id(card["id"]), "family": normal.family_of(card)})
    picked.sort(key=lambda c: normal.stable_ids.external_id(c["id"]))
    out.deferred.sort(key=lambda d: (d["external_id"], d["family"]))
    out.cards = picked
    for card in picked:
        out.folders[normal.folder_name(card)] = card_toml(card)
        out.behavior.append({"external_id": normal.stable_ids.external_id(card["id"]), "behavior": "original-c",
                             "subtype": card["subtype"]})
    out.provenance = normal.provenance.for_cards(picked, db.records, db.language, id_to_index=db.id_to_index)
    out.unsupported = normal.unsupported.build(mapped.skipped)
    return out


def write(migration, cards_root, report_dir):
    """Folders and provenance/deferred/unsupported reports as normal.write does, plus behavior.json."""
    result = normal.write(migration, cards_root, report_dir)
    text = normal.json.dumps(migration.behavior, sort_keys=True, separators=(",", ":"), ensure_ascii=False) + "\n"
    (Path(report_dir) / "behavior.json").write_text(text, encoding="utf-8", newline="\n")
    return result


def main(argv):
    if len(argv) != 4:
        print("usage: spell_trap.py cardinfo_e.ehp CARDS_DIR REPORT_DIR", file=sys.stderr)
        return 2
    import card_db_reader
    try:
        db = card_db_reader.read_file(argv[1])
    except (OSError, card_db_reader.PackError) as error:
        print(f"cannot read card database: {error}", file=sys.stderr)
        return 2
    m = migrate(db)
    r = write(m, argv[2], argv[3])
    print(f"{len(m.cards)} spells and traps, {len(m.deferred)} deferred to other families, {m.unsupported['total']} unsupported; "
          f"written {len(r['written'])}, unchanged {len(r['unchanged'])}, conflicts {len(r['conflicts'])}")
    return 1 if r["conflicts"] else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
