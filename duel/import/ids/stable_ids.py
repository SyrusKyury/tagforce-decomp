"""Stable ids for original cards (W13-D). Stdlib only, Python 3.11+.

An original card is identified by its external id in the database, nothing else: not its name (which differs per language
and can be fixed in a patch), not its position in the table, not the order of the import. The definition id is
`original.<external id>`, matching the card schema grammar. The numeric DefinitionId of the engine (W03-A) is derived from
the SORTED external ids, so the same set of cards always gets the same numbers, and a card keeps its number when others
are added only if the set is extended at the end of the sort order; a persistent save must store the string id.
"""
import re

PREFIX = "original."
ID = re.compile(r"original[.](0|[1-9][0-9]*)")
MAX_EXTERNAL = 2**32 - 2          # the engine's DefinitionId is a nonzero u32


def definition_id(external_id):
    """`original.<n>` for an external card id."""
    if not isinstance(external_id, int) or isinstance(external_id, bool) or not 0 <= external_id <= MAX_EXTERNAL:
        raise ValueError(f"external id {external_id!r} is not an integer in 0..{MAX_EXTERNAL}")
    return f"{PREFIX}{external_id}"


def external_id(definition):
    """The external id of an original definition id; ValueError for anything else (including leading zeros)."""
    if not isinstance(definition, str) or not ID.fullmatch(definition):
        raise ValueError(f"{definition!r} is not an original definition id")
    return int(definition[len(PREFIX):])


def is_original(definition):
    return isinstance(definition, str) and ID.fullmatch(definition) is not None


def assign_numbers(definitions):
    """{definition id: nonzero u32}, numbered from 1 in ascending external id. Duplicates and non-originals are errors."""
    ids = list(definitions)
    if len(set(ids)) != len(ids):
        raise ValueError("duplicate definition ids")
    ordered = sorted(ids, key=external_id)
    return {d: n for n, d in enumerate(ordered, start=1)}


def find_collisions(cards):
    """Definition ids used by more than one card table, sorted. A stable id must name exactly one record."""
    seen, dup = set(), set()
    for c in cards:
        cid = c["id"]
        (dup if cid in seen else seen).add(cid)
    return sorted(dup, key=lambda d: (not is_original(d), external_id(d) if is_original(d) else 0, d))
