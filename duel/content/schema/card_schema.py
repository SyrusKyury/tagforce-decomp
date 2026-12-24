"""Validates one card.toml against card.schema.json (schema version 1). Python 3.11+ (tomllib), stdlib only.

This part checks shape and ranges. The diagnostic catalog with stable codes is W04-B/W04-D; here every
problem is a plain message with the field path.
"""
import re
import sys
import tomllib
from pathlib import Path

SCHEMA = Path(__file__).with_name("card.schema.json")
STAT_MAX = 5100


def load_schema():
    import json
    return json.loads(SCHEMA.read_text(encoding="utf-8"))


def _int(v):
    return isinstance(v, int) and not isinstance(v, bool)


def _scalar(name, v, spec, out):
    t = spec.get("type")
    if t == "string":
        if not isinstance(v, str):
            out.append(f"{name}: expected text")
            return
        if "minLength" in spec and len(v) < spec["minLength"]:
            out.append(f"{name}: empty")
        if "maxLength" in spec and len(v) > spec["maxLength"]:
            out.append(f"{name}: longer than {spec['maxLength']} characters")
        if "pattern" in spec and not re.fullmatch(spec["pattern"], v):
            out.append(f"{name}: {v!r} does not match {spec['pattern']}")
        if "enum" in spec and v not in spec["enum"]:
            out.append(f"{name}: {v!r} is not one of {spec['enum']}")
    elif t == "integer":
        if not _int(v):
            out.append(f"{name}: expected an integer")
            return
        if "const" in spec and v != spec["const"]:
            out.append(f"{name}: unsupported schema version {v}")
        if "minimum" in spec and v < spec["minimum"]:
            out.append(f"{name}: below {spec['minimum']}")
        if "maximum" in spec and v > spec["maximum"]:
            out.append(f"{name}: above {spec['maximum']}")


def _stat(name, v, out):
    if v == "?":
        return
    if not _int(v):
        out.append(f"{name}: expected an integer or \"?\"")
    elif v < 0 or v > STAT_MAX:
        out.append(f"{name}: {v} is outside 0..{STAT_MAX}")
    elif v % 10:
        out.append(f"{name}: {v} is not a multiple of 10 and cannot be stored")


def validate(card, schema=None):
    """Return a list of problems for a parsed card table; empty means valid."""
    schema = schema or load_schema()
    fields = schema["fields"]
    out = []
    for key in card:
        if key not in fields:
            out.append(f"{key}: unknown field")
    for key, spec in fields.items():
        if spec.get("required") and key not in card:
            out.append(f"{key}: required")
    for key, v in card.items():
        spec = fields.get(key)
        if spec is None:
            continue
        if spec.get("stat"):
            _stat(key, v, out)
        elif spec["type"] in ("string", "integer"):
            _scalar(key, v, spec, out)
        elif spec["type"] == "array":
            if not isinstance(v, list):
                out.append(f"{key}: expected a list")
                continue
            if len(v) > spec["maxItems"]:
                out.append(f"{key}: more than {spec['maxItems']} entries")
            if spec.get("unique") and len(set(map(str, v))) != len(v):
                out.append(f"{key}: duplicate entries")
            for i, item in enumerate(v):
                _scalar(f"{key}[{i}]", item, spec["item"], out)
        elif spec["type"] == "table-array":
            _distribution(key, v, spec, out)
        elif spec["type"] == "table":
            _summon(key, v, spec, out)
    kind = card.get("type")
    if kind == "monster":
        for key in schema["monster_only"]:
            if key not in card:
                out.append(f"{key}: required for a monster")
    elif kind in ("spell", "trap"):
        if "subtype" in card and card["subtype"] not in schema["subtypes_by_family"][kind]:
            out.append(f"subtype: not allowed on a {kind}")
        for key in schema["monster_only"] + ["summon", "token"]:
            if key in card:
                out.append(f"{key}: not allowed on a {kind}")
    summon, abilities = card.get("summon"), card.get("abilities")
    if isinstance(summon, dict) and summon.get("special") == "exclusive" and not (isinstance(abilities, list) and "fusion" in abilities):
        out.append('summon.special: "exclusive" is only for a Fusion Monster')
    return out


def _summon(key, v, spec, out):
    if not isinstance(v, dict):
        out.append(f"{key}: expected a table")
        return
    for name, value in v.items():
        fs = spec["fields"].get(name)
        if fs is None:
            out.append(f"{key}.{name}: unknown field")
        elif fs["type"] == "boolean":
            if not isinstance(value, bool):
                out.append(f"{key}.{name}: expected true or false")
        else:
            _scalar(f"{key}.{name}", value, fs, out)
    if isinstance(v.get("set"), bool) and v["set"] != v.get("normal", True):
        out.append(f"{key}.set: must be the same as {key}.normal")


def _distribution(key, v, spec, out):
    if not isinstance(v, list):
        out.append(f"{key}: expected a list of tables")
        return
    if len(v) > spec["maxItems"]:
        out.append(f"{key}: more than {spec['maxItems']} entries")
    seen = set()
    for i, row in enumerate(v):
        if not isinstance(row, dict):
            out.append(f"{key}[{i}]: expected a table")
            continue
        for name in row:
            if name not in spec["fields"]:
                out.append(f"{key}[{i}].{name}: unknown field")
        for name, fs in spec["fields"].items():
            if fs.get("required") and name not in row:
                out.append(f"{key}[{i}].{name}: required")
            elif name in row:
                _scalar(f"{key}[{i}].{name}", row[name], fs, out)
        by = row.get(spec["unique_by"])
        # Invalid pack values were diagnosed above and may not be hashable.
        if not isinstance(by, str):
            continue
        if by in seen:
            out.append(f"{key}[{i}]: second entry for {spec['unique_by']} {by!r}")
        seen.add(by)


def validate_file(path):
    try:
        card = tomllib.loads(Path(path).read_text(encoding="utf-8"))
    except OSError as e:
        return [f"cannot read card.toml: {type(e).__name__}"]
    except (ValueError, RecursionError) as e:
        return [f"not valid TOML: {e}"]
    return validate(card)


def main(argv):
    if len(argv) != 2:
        print("usage: card_schema.py card.toml", file=sys.stderr)
        return 2
    problems = validate_file(argv[1])
    for p in problems:
        print(p)
    print(f"{len(problems)} problems")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
