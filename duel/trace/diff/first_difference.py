"""First-difference core for duel traces. Stdlib only.

Given an expected and an actual trace (JSON Lines text), find the first place they differ and say where: the line,
the `seq` of the record, the field, the expected value and the actual value, all rendered in canonical text so a
formatting difference never shows up as a gameplay one. It compares meaning, in this order, and stops at the first
difference:

  1. the header, field by field (fields in sorted order),
  2. each record in turn: a record missing on one side, then its fields in sorted order,
  3. a trace that is longer than the other.
"""
import json
import sys
from dataclasses import dataclass
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent.parent / "values"))
import canonical  # noqa: E402

ABSENT = "<absent>"


@dataclass(frozen=True)
class Difference:
    line: int          # 1-based line of the trace, 1 is the header
    seq: int           # record sequence number, 0 for the header
    path: str          # field path, "" when a whole record is missing
    expected: str
    actual: str
    reason: str        # "field", "missing_record", "extra_record"


def _lines(text):
    return [ln for ln in text.split("\n") if ln != ""]


def _render(value):
    try:
        return canonical.dumps(value)
    except canonical.CanonicalError:
        return json.dumps(value, sort_keys=True)


def _walk(a, b, path):
    """Yield (path, expected, actual) for the first differing leaf, fields in sorted order."""
    if isinstance(a, dict) and isinstance(b, dict):
        for key in sorted(set(a) | set(b)):
            sub = f"{path}.{key}" if path else key
            if key not in a:
                return (sub, ABSENT, _render(b[key]))
            if key not in b:
                return (sub, _render(a[key]), ABSENT)
            found = _walk(a[key], b[key], sub)
            if found:
                return found
        return None
    if isinstance(a, list) and isinstance(b, list):
        for i in range(max(len(a), len(b))):
            sub = f"{path}[{i}]"
            if i >= len(a):
                return (sub, ABSENT, _render(b[i]))
            if i >= len(b):
                return (sub, _render(a[i]), ABSENT)
            found = _walk(a[i], b[i], sub)
            if found:
                return found
        return None
    if a != b or type(a) is not type(b):
        return (path, _render(a), _render(b))
    return None


def first_difference(expected_text, actual_text):
    """Return the first Difference, or None when the two traces carry the same meaning."""
    exp, act = _lines(expected_text), _lines(actual_text)
    for n in range(max(len(exp), len(act))):
        line = n + 1
        if n >= len(exp):
            seq = json.loads(act[n]).get("seq", 0)
            return Difference(line, seq, "", ABSENT, _render(json.loads(act[n])), "extra_record")
        if n >= len(act):
            seq = json.loads(exp[n]).get("seq", 0)
            return Difference(line, seq, "", _render(json.loads(exp[n])), ABSENT, "missing_record")
        a, b = json.loads(exp[n]), json.loads(act[n])
        found = _walk(a, b, "")
        if found:
            seq = a.get("seq", 0) if isinstance(a, dict) else 0
            return Difference(line, seq, found[0], found[1], found[2], "field")
    return None


def describe(diff):
    if diff is None:
        return "no difference"
    if diff.reason == "field":
        return f"line {diff.line} (seq {diff.seq}), field {diff.path}: expected {diff.expected}, got {diff.actual}"
    word = "missing" if diff.reason == "missing_record" else "extra"
    return f"line {diff.line} (seq {diff.seq}): {word} record, expected {diff.expected}, got {diff.actual}"


def main(argv):
    if len(argv) != 3:
        print("usage: first_difference.py EXPECTED.jsonl ACTUAL.jsonl", file=sys.stderr)
        return 2
    d = first_difference(Path(argv[1]).read_text(encoding="utf-8"), Path(argv[2]).read_text(encoding="utf-8"))
    print(describe(d))
    return 1 if d else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
