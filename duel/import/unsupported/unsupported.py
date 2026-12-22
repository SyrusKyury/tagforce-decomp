"""Report of the definitions the importer could not bring over, with the reason (W13-E). Stdlib only, Python 3.11+.

Nothing is dropped silently: every skipped record appears once, with its external id, its position and a reason that
names a stable CATEGORY (so a count by category is meaningful) plus the original wording. The report carries no card
text. It is deterministic: same input, same bytes, whatever the order of the records.
"""
import json
import re

CATEGORIES = (
    ("inactive", re.compile(r"^inactive row")),
    ("token", re.compile(r"^token")),
    ("unknown-kind", re.compile(r"^kind \d+ is not")),
    ("dynamic-or-unmapped-attribute", re.compile(r"^attribute ")),
    ("unmapped-race", re.compile(r"^race code ")),
    ("level-out-of-range", re.compile(r"^level ")),
    ("spell-trap-icon", re.compile(r"^(spell|trap) icon ")),
    ("schema", re.compile(r"^schema: ")),
)
OTHER = "other"


def category(reason):
    """Stable category of a skip reason."""
    for name, pattern in CATEGORIES:
        if pattern.match(reason):
            return name
    return OTHER


def build(skipped):
    """`skipped` is MapResult.skipped: (record index, external id, reason). Returns the report table."""
    entries = []
    for index, external_id, reason in skipped:
        entries.append({"category": category(reason), "external_id": external_id, "reason": reason,
                        "record_index": index})
    entries.sort(key=lambda e: (e["external_id"], e["record_index"], e["reason"]))
    counts = {}
    for e in entries:
        counts[e["category"]] = counts.get(e["category"], 0) + 1
    return {"total": len(entries), "counts": dict(sorted(counts.items())), "entries": entries}


def to_json(report):
    """Canonical text: sorted keys, no extra whitespace, one trailing line feed."""
    return json.dumps(report, sort_keys=True, separators=(",", ":"), ensure_ascii=False) + "\n"


def summary_lines(report):
    """Human readable lines, most frequent category first."""
    rows = sorted(report["counts"].items(), key=lambda kv: (-kv[1], kv[0]))
    return [f"{report['total']} unsupported"] + [f"  {n:5d}  {name}" for name, n in rows]
