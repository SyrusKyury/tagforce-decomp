"""Maps raw card records (W13-A) to card.toml tables (W04-A schema). Stdlib only, Python 3.11+.

Value tables follow docs/duel-engine/CARD-DATABASE.md (the semantic vocabulary agreed for W13-B). Everything the schema
cannot express is reported with its reason and never replaced by a guess: a token, a dynamic attribute or race, an
unmapped race code, a level outside 1..12 or an unusable spell/trap icon leaves the record out of `cards` and puts it in
`skipped`. The id is provisional (`original.<external id>`); stable ids are W13-D.

Scale: ATK and DEF are stored as value / 10 in 9 bits; 511 is the unknown stat and becomes the text "?". Every other
raw value becomes raw * 10 (0..5100), which the schema accepts.
"""
import sys
from dataclasses import dataclass, field
from pathlib import Path

HERE = Path(__file__).parent
for sub in ("../reader", "../../content/schema"):
    sys.path.insert(0, str((HERE / sub).resolve()))
import card_db_reader  # noqa: E402
import card_schema  # noqa: E402

KIND_ABILITIES = {0: ["normal"], 1: ["effect"], 2: ["fusion"], 3: ["fusion", "effect"], 4: ["ritual"],
                  5: ["ritual", "effect"], 6: ["toon"], 7: ["spirit"], 8: ["union"]}
KIND_SPELL, KIND_TRAP, KIND_TOKEN = 13, 14, 9
ATTRIBUTE = {1: "light", 2: "dark", 3: "water", 4: "fire", 5: "earth", 6: "wind", 7: "divine"}
RACE = {1: "dragon", 2: "zombie", 3: "fiend", 4: "pyro", 5: "sea-serpent", 6: "rock", 7: "machine", 8: "fish",
        9: "dinosaur", 10: "insect", 11: "beast", 12: "beast-warrior", 13: "plant", 14: "aqua", 15: "warrior",
        16: "winged-beast", 17: "fairy", 18: "spellcaster", 19: "thunder", 20: "reptile", 21: "divine-beast"}
SPELL_ICON = {0: "normal", 2: "field", 3: "equip", 4: "continuous", 5: "quick-play", 6: "ritual"}
TRAP_ICON = {0: "normal", 1: "counter", 4: "continuous"}
UNKNOWN_STAT_RAW = card_db_reader.UNKNOWN_STAT


@dataclass
class MapResult:
    cards: list = field(default_factory=list)      # card tables ready for card.toml
    skipped: list = field(default_factory=list)    # (row index, external id, reason)
    invalid_links: int = 0


def stat_value(raw):
    """Raw 9-bit stat to schema value: 511 -> "?", otherwise raw * 10."""
    return "?" if raw == UNKNOWN_STAT_RAW else raw * 10


def map_record(rec):
    """Return (card table, None) or (None, reason) for one raw record."""
    if not rec.active:
        return None, "inactive row (presence flag clear)"
    card = {"id": f"original.{rec.card_id}", "name": rec.name}
    if rec.description:
        card["description"] = rec.description
    if rec.kind == KIND_SPELL or rec.kind == KIND_TRAP:
        is_spell = rec.kind == KIND_SPELL
        table = SPELL_ICON if is_spell else TRAP_ICON
        if rec.icon not in table:
            return None, f"{'spell' if is_spell else 'trap'} icon {rec.icon} has no schema subtype"
        card["type"] = "spell" if is_spell else "trap"
        card["subtype"] = table[rec.icon]
        return card, None
    if rec.kind == KIND_TOKEN:
        return None, "token: dynamic card, needs separate treatment"
    if rec.kind not in KIND_ABILITIES:
        return None, f"kind {rec.kind} is not a known card category"
    if rec.attribute not in ATTRIBUTE:
        return None, f"attribute {rec.attribute} has no schema value (0 is dynamic)"
    if rec.type_ not in RACE:
        return None, f"race code {rec.type_} has no schema value"
    if not 1 <= rec.level <= 12:
        return None, f"level {rec.level} is outside 1..12"
    card.update({"type": "monster", "race": RACE[rec.type_], "attribute": ATTRIBUTE[rec.attribute], "level": rec.level,
                 "atk": stat_value(rec.atk_raw), "def": stat_value(rec.def_raw), "abilities": list(KIND_ABILITIES[rec.kind])})
    return card, None


def map_database(db):
    """Map active rows only through the reader's verified external-ID index.

    Use the original table index even when a caller has reordered the records.
    Inactive rows keep their own skip reason, including the reserved row zero.
    """
    out = MapResult()
    for rec in db.records:
        if rec.active and (rec.index == 0 or db.id_to_index.get(rec.card_id) != rec.index):
            out.invalid_links += 1
            out.skipped.append((rec.index, rec.card_id, "CARD_IntID: no verified link to this row"))
            continue
        card, why = map_record(rec)
        if card is not None:
            problems = card_schema.validate(card)
            if problems:
                card, why = None, "schema: " + "; ".join(problems)
        if card is None:
            out.skipped.append((rec.index, rec.card_id, why))
        else:
            out.cards.append(card)
    return out


def main(argv):
    """Exit 0 for a clean read, 1 for inconsistent data, 2 for usage or read failure."""
    if len(argv) != 2:
        print("usage: map_card.py cardinfo_e.ehp", file=sys.stderr)
        return 2
    try:
        db = card_db_reader.read_file(argv[1])
    except (OSError, card_db_reader.PackError) as error:
        print(f"cannot read card database: {error}", file=sys.stderr)
        return 2
    res = map_database(db)
    print(f"{len(res.cards)} cards mapped, {len(res.skipped)} skipped, {len(db.problems)} reader problems")
    for problem in db.problems[:20]:
        print(problem, file=sys.stderr)
    reasons = {}
    for _, _, why in res.skipped:
        reasons[why] = reasons.get(why, 0) + 1
    for why, n in sorted(reasons.items(), key=lambda kv: -kv[1])[:15]:
        print(f"  {n:5d}  {why}")
    # Unsupported families such as Tokens are normal skips in a clean pack.
    return 1 if db.problems or res.invalid_links else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
