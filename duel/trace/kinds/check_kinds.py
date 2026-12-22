"""Checks the per-kind field rules of kinds.json on top of the envelope checker (W02-A). Stdlib only."""
import json
import sys
from pathlib import Path

HERE = Path(__file__).parent
sys.path.insert(0, str(HERE.parent / "envelope"))
import check_envelope  # noqa: E402

CATALOG = json.loads((HERE / "kinds.json").read_text(encoding="utf-8"))


def catalog_problems(catalog=CATALOG):
    """The catalog itself must agree with the envelope schema: every named field must exist and the kind
    list must be the schema's kind list."""
    schema = json.loads(check_envelope.SCHEMA.read_text(encoding="utf-8"))
    rec = schema["$defs"]["record"]
    fields = set(rec["properties"])
    out = []
    if set(catalog["kinds"]) != set(rec["properties"]["kind"]["enum"]):
        out.append("kind list differs from the envelope schema")
    for name, spec in catalog["kinds"].items():
        for group in ("required", "optional", "forbidden"):
            for f in spec[group]:
                if f not in fields:
                    out.append(f"{name}.{group}: unknown field {f!r}")
        overlap = set(spec["required"]) & set(spec["forbidden"])
        if overlap:
            out.append(f"{name}: {sorted(overlap)} both required and forbidden")
        allowed = fields - {"kind", "seq", "revision", "state_hash"} - set(spec["forbidden"])
        stray = allowed - set(spec["required"]) - set(spec["optional"])
        if stray:
            out.append(f"{name}: {sorted(stray)} neither listed nor forbidden")
    return out


def check_records(text, catalog=CATALOG):
    """Return per-line problems against the catalog (the envelope shape is checked separately)."""
    out = []
    for n, line in enumerate(text.split("\n"), 1):
        try:
            obj = json.loads(line)
        except (ValueError, RecursionError):
            continue
        if not isinstance(obj, dict):
            continue
        kind = obj.get("kind")
        if not isinstance(kind, str):
            out.append(f"line {n}: kind must be text")
            continue
        spec = catalog["kinds"].get(kind)
        if spec is None:
            continue
        for f in spec["required"]:
            if f not in obj:
                out.append(f"line {n}: {obj['kind']} needs {f!r}")
        for f in spec["forbidden"]:
            if f in obj:
                out.append(f"line {n}: {obj['kind']} must not have {f!r}")
    return out


def main(argv):
    if len(argv) != 2:
        print("usage: check_kinds.py TRACE.jsonl", file=sys.stderr)
        return 2
    text = Path(argv[1]).read_text(encoding="utf-8")
    problems = catalog_problems() + check_envelope.check_trace(text)[0] + check_records(text)
    for p in problems:
        print(p)
    print(f"{len(problems)} problems")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
