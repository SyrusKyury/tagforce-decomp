"""Builds the comparison report of REPORT.md from two traces. Stdlib only."""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent.parent / "diff"))
sys.path.insert(0, str(Path(__file__).parent.parent / "values"))
import canonical  # noqa: E402
import first_difference as fd  # noqa: E402

PUBLIC_FIELDS = ("kind", "seq", "revision", "rng_cursor", "event", "cause")
MASK = "<masked>"


def _decision_prefix(expected_text, through_seq):
    out = []
    for line in (ln for ln in expected_text.split("\n") if ln):
        rec = json.loads(line)
        if rec.get("kind") != "decision" or rec.get("seq", 0) > through_seq:
            continue
        out.append({k: rec[k] for k in ("seq", "actor", "decision", "choices") if k in rec})
    return out


def _is_public(path):
    return path.split(".")[0].split("[")[0] in PUBLIC_FIELDS


def build_report(expected_text, actual_text):
    """Return the report dict, or None when the traces have no difference."""
    d = fd.first_difference(expected_text, actual_text)
    if d is None:
        return None
    difference = {"line": d.line, "seq": d.seq, "path": d.path, "expected": d.expected, "actual": d.actual, "reason": d.reason}
    public = {k: difference[k] for k in ("line", "seq", "path", "reason")}
    shown = _is_public(d.path) and d.reason == "field"
    public["expected"] = d.expected if shown else MASK
    public["actual"] = d.actual if shown else MASK
    return {"version": 1, "difference": difference,
            "prefix": {"decisions": _decision_prefix(expected_text, d.seq) if d.line > 1 else [], "through_seq": d.seq},
            "public": public}


def render(report):
    """Canonical text of a report, so two runs produce identical bytes."""
    return canonical.dumps(report)


def main(argv):
    if len(argv) != 3:
        print("usage: report.py EXPECTED.jsonl ACTUAL.jsonl", file=sys.stderr)
        return 2
    r = build_report(Path(argv[1]).read_text(encoding="utf-8"), Path(argv[2]).read_text(encoding="utf-8"))
    if r is None:
        print("no difference")
        return 0
    print(render(r))
    return 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
