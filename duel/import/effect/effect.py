"""Migration of the effect-monster family (W13-G). Stdlib only, Python 3.11+.

Same pipeline as the normal monsters (../normal/normal.py, reused for the TOML writer, folder naming and write): map the local
original database and keep the MONSTERS whose abilities include `effect` (effect, fusion + effect, ritual + effect). Their stats and
abilities go into card.toml like any monster. Plain monsters belong to W13-F, spells and traps to W13-H; monsters of the
remaining kinds (fusion, ritual, toon, spirit, union without effect) are deferred by family name.
What this part does NOT do: bind behavior. The effect of an original monster lives in the original C code and stays opaque there
("opaque original behavior stays in C"). The folder holds NO effect-*.lua file: a script is written only by a player or by a later
equivalent replacement that W12-J has qualified. Each migrated card is listed in `behavior` with `original-c` and its abilities, which
means: the behavior is the original C one, no script binding is claimed, and nothing here shows that the engine can run it yet.
A card that is not catalogued as having an effect but a behavior in C (a "normal" with a hidden effect) cannot be told from the
database and is not guessed: it stays a normal monster.
Writing is repeatable and never overwrites a folder whose bytes differ (reported as a conflict).
"""
import sys
from dataclasses import dataclass, field
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str((HERE / "../normal").resolve()))
import normal  # noqa: E402


@dataclass
class EffectMigration(normal.Migration):
    behavior: list = field(default_factory=list)      # [{"external_id", "behavior": "original-c", "abilities"}]


def is_effect_monster(card):
    return card.get("type") == "monster" and "effect" in card.get("abilities", [])


def migrate(db):
    """Map and split a RawDatabase. Pure: nothing is written."""
    mapped = normal.map_card.map_database(db)
    out = EffectMigration()
    picked = []
    for card in mapped.cards:
        if is_effect_monster(card):
            picked.append(card)
        else:
            out.deferred.append({"external_id": normal.stable_ids.external_id(card["id"]), "family": normal.family_of(card)})
    picked.sort(key=lambda c: normal.stable_ids.external_id(c["id"]))
    out.deferred.sort(key=lambda d: (d["external_id"], d["family"]))
    out.cards = picked
    for card in picked:
        out.folders[normal.folder_name(card)] = normal.card_toml(card)
        out.behavior.append({"external_id": normal.stable_ids.external_id(card["id"]), "behavior": "original-c",
                             "abilities": list(card["abilities"])})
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
        print("usage: effect.py cardinfo_e.ehp CARDS_DIR REPORT_DIR", file=sys.stderr)
        return 2
    import card_db_reader
    try:
        db = card_db_reader.read_file(argv[1])
    except (OSError, card_db_reader.PackError) as error:
        print(f"cannot read card database: {error}", file=sys.stderr)
        return 2
    m = migrate(db)
    r = write(m, argv[2], argv[3])
    print(f"{len(m.cards)} effect monsters, {len(m.deferred)} deferred to other families, {m.unsupported['total']} unsupported; "
          f"written {len(r['written'])}, unchanged {len(r['unchanged'])}, conflicts {len(r['conflicts'])}")
    return 1 if r["conflicts"] else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
