"""Source provenance of an imported definition (W13-C). Stdlib only, Python 3.11+.

Provenance says where a definition came from WITHOUT carrying game data: no name, text or stats, only the database, the
language, the record position, the external id and the version of the mapping rules. It is what lets a reimport (W13-J)
find the same record again and lets an auditor see that an `original.*` definition was derived, not authored.
"""
import re
import warnings

SOURCE_KIND = "original-card-db"
MAPPING_VERSION = 1
DEFINITION = re.compile(r"original[.][0-9]+")
LANGUAGE = re.compile(r"[A-Z]")
FIELDS = ("definition", "external_id", "language", "mapping_version", "record_index", "source")


def make(definition, external_id, record_index, language="E", mapping_version=MAPPING_VERSION):
    """Provenance of one definition. The definition must match its external id."""
    if not isinstance(definition, str) or not DEFINITION.fullmatch(definition):
        raise ValueError(f"definition {definition!r} is not an original id")
    if definition != f"original.{external_id}":
        raise ValueError(f"definition {definition!r} does not match external id {external_id!r}")
    return {"definition": definition, "external_id": external_id, "language": language,
            "mapping_version": mapping_version, "record_index": record_index, "source": SOURCE_KIND}


def validate(entry):
    """Problems of a provenance entry; empty means valid. Unknown fields are errors."""
    out = []
    if not isinstance(entry, dict):
        return ["entry: expected a table"]
    for k in entry:
        if k not in FIELDS:
            out.append(f"{k}: unknown field")
    for k in FIELDS:
        if k not in entry:
            out.append(f"{k}: missing")
    if out:
        return out
    ints = ("external_id", "mapping_version", "record_index")
    for k in ints:
        v = entry[k]
        if not isinstance(v, int) or isinstance(v, bool) or v < 0:
            out.append(f"{k}: expected a non-negative integer")
    if entry["source"] != SOURCE_KIND:
        out.append(f"source: expected {SOURCE_KIND!r}")
    if not isinstance(entry["language"], str) or not LANGUAGE.fullmatch(entry["language"]):
        out.append("language: expected one uppercase letter")
    if not out and entry["definition"] != f"original.{entry['external_id']}":
        out.append("definition: does not match external_id")
    return out


def for_cards(cards, records, language="E", *, id_to_index=None):
    """Build provenance using the same db.id_to_index as map_database.

    Callers with only a record list can resolve unique rows. Warn and omit
    missing or ambiguous sources instead of guessing from record order.
    """
    sources = {}
    for rec in records:
        if rec.index == 0 or not rec.active:
            continue
        if id_to_index is not None and id_to_index.get(rec.card_id) != rec.index:
            continue
        definition = f"original.{rec.card_id}"
        sources[definition] = None if definition in sources else rec

    out = []
    for card in cards:
        definition = card["id"]
        rec = sources.get(definition)
        if rec is None:
            warnings.warn(f"{definition}: no unique source row for provenance", stacklevel=2)
            continue
        out.append(make(definition, rec.card_id, rec.index, language))
    return sorted(out, key=lambda e: e["external_id"])


def carries_game_data(entry, forbidden):
    """True when any value of the entry equals one of the `forbidden` texts (names, descriptions). A safety check."""
    return any(isinstance(v, str) and v in forbidden for v in entry.values())
