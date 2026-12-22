"""Checks a duel trace (JSON Lines) against trace-envelope.schema.json, stdlib only.

The checker reads the schema file and applies the subset of JSON Schema that the file uses
(type, const, enum, pattern, minimum, maximum, minLength, maxLength, maxItems, items, required,
additionalProperties, $ref, oneOf). It then adds the two rules a schema cannot state: line 1 is the
header and `seq` runs 1, 2, 3 ... with `cause` pointing to an earlier record.
"""
import json
import re
import sys
from pathlib import Path

SCHEMA = Path(__file__).with_name("trace-envelope.schema.json")


def _resolve(ref, root):
    node = root
    for part in ref.lstrip("#/").split("/"):
        node = node[part]
    return node


def errors_for(value, schema, root, path="$"):
    """Return a list of messages; empty means the value conforms."""
    if "$ref" in schema:
        return errors_for(value, _resolve(schema["$ref"], root), root, path)
    if "oneOf" in schema:
        results = [errors_for(value, s, root, path) for s in schema["oneOf"]]
        ok = sum(1 for r in results if not r)
        if ok == 1:
            return []
        if ok > 1:
            return [f"{path}: matches more than one shape"]
        # report the shape selected by `kind`, which is the useful one
        want = "header" if isinstance(value, dict) and value.get("kind") == "header" else "record"
        return results[0 if want == "header" else 1]
    out = []
    t = schema.get("type")
    if t == "object" and not isinstance(value, dict):
        return [f"{path}: expected object"]
    if t == "array" and not isinstance(value, list):
        return [f"{path}: expected array"]
    if t == "string" and not isinstance(value, str):
        return [f"{path}: expected string"]
    if t == "integer" and (not isinstance(value, int) or isinstance(value, bool)):
        return [f"{path}: expected integer"]
    if "const" in schema and value != schema["const"]:
        out.append(f"{path}: must be {schema['const']!r}")
    if "enum" in schema and value not in schema["enum"]:
        out.append(f"{path}: {value!r} is not one of {schema['enum']}")
    if isinstance(value, str):
        if "pattern" in schema and not re.search(schema["pattern"], value):
            out.append(f"{path}: {value!r} does not match {schema['pattern']}")
        if "minLength" in schema and len(value) < schema["minLength"]:
            out.append(f"{path}: too short")
        if "maxLength" in schema and len(value) > schema["maxLength"]:
            out.append(f"{path}: too long")
    if isinstance(value, int) and not isinstance(value, bool):
        if "minimum" in schema and value < schema["minimum"]:
            out.append(f"{path}: below {schema['minimum']}")
        if "maximum" in schema and value > schema["maximum"]:
            out.append(f"{path}: above {schema['maximum']}")
    if isinstance(value, list):
        if "maxItems" in schema and len(value) > schema["maxItems"]:
            out.append(f"{path}: more than {schema['maxItems']} items")
        for i, item in enumerate(value):
            out += errors_for(item, schema.get("items", {}), root, f"{path}[{i}]")
    if isinstance(value, dict):
        props = schema.get("properties", {})
        for key in schema.get("required", []):
            if key not in value:
                out.append(f"{path}: missing {key!r}")
        for key, item in value.items():
            if key in props:
                out += errors_for(item, props[key], root, f"{path}.{key}")
            elif schema.get("additionalProperties") is False:
                out.append(f"{path}: unknown field {key!r}")
    return out


def check_trace(text):
    """Return (errors, record_count) for a whole trace."""
    root = json.loads(SCHEMA.read_text(encoding="utf-8"))
    errs = []
    lines = text.removesuffix("\n").split("\n") if text else []
    if not lines:
        return ["empty trace"], 0
    expected_seq = 1
    for n, line in enumerate(lines, 1):
        try:
            obj = json.loads(line)
        except json.JSONDecodeError as e:
            errs.append(f"line {n}: not JSON ({e.msg})")
            continue
        except (ValueError, RecursionError):
            errs.append(f"line {n}: JSON exceeds parser limits")
            continue
        errs += [f"line {n}: {m}" for m in errors_for(obj, root, root)]
        if not isinstance(obj, dict):
            continue
        is_header = obj.get("kind") == "header"
        if n == 1 and not is_header:
            errs.append("line 1: the first line must be the header")
        if n > 1 and is_header:
            errs.append(f"line {n}: a second header")
        if n > 1 and not is_header:
            if obj.get("seq") != expected_seq:
                errs.append(f"line {n}: seq {obj.get('seq')!r}, expected {expected_seq}")
            cause = obj.get("cause")
            if isinstance(cause, int) and isinstance(obj.get("seq"), int) and cause >= obj["seq"]:
                errs.append(f"line {n}: cause {cause} is not earlier than seq {obj['seq']}")
            expected_seq += 1
    return errs, len(lines) - 1


def main(argv):
    if len(argv) != 2:
        print("usage: check_envelope.py TRACE.jsonl", file=sys.stderr)
        return 2
    errs, n = check_trace(Path(argv[1]).read_text(encoding="utf-8"))
    for e in errs:
        print(e)
    print(f"{n} records, {len(errs)} errors")
    return 1 if errs else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
