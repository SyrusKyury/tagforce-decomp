"""Reference canonical serializer for duel trace values (VALUES.md), stdlib only."""
import json
import unicodedata

U32_MAX = 2**32 - 1


class CanonicalError(ValueError):
    """The value cannot be written in canonical form."""


def _check_string(s, where):
    if unicodedata.normalize("NFC", s) != s:
        raise CanonicalError(f"{where}: string is not NFC")
    for ch in s:
        if 0xD800 <= ord(ch) <= 0xDFFF:
            raise CanonicalError(f"{where}: unpaired Unicode surrogate")
        if ord(ch) < 0x20 or ord(ch) == 0x7F:
            raise CanonicalError(f"{where}: control character U+{ord(ch):04X}")


def _encode(value, where):
    if value is None:
        raise CanonicalError(f"{where}: null is not allowed, omit the key")
    if isinstance(value, bool):
        raise CanonicalError(f"{where}: booleans are not allowed, use 0 or 1")
    if isinstance(value, float):
        raise CanonicalError(f"{where}: floating point is not allowed")
    if isinstance(value, int):
        if value < 0:
            raise CanonicalError(f"{where}: negative integer")
        if value > U32_MAX:
            raise CanonicalError(f"{where}: integer above u32, write it as decimal text")
        return str(value)
    if isinstance(value, str):
        _check_string(value, where)
        return json.dumps(value, ensure_ascii=False)
    if isinstance(value, (list, tuple)):
        return "[" + ",".join(_encode(v, f"{where}[{i}]") for i, v in enumerate(value)) + "]"
    if isinstance(value, dict):
        parts = []
        for key in value:
            if not isinstance(key, str):
                raise CanonicalError(f"{where}: key {key!r} is not text")
            _check_string(key, where)
        for key in sorted(value):
            parts.append(json.dumps(key, ensure_ascii=False) + ":" + _encode(value[key], f"{where}.{key}"))
        return "{" + ",".join(parts) + "}"
    raise CanonicalError(f"{where}: unsupported type {type(value).__name__}")


def dumps(value):
    """Canonical text of one value, without a line end."""
    return _encode(value, "$")


def sorted_set(items):
    """A set field: ascending and without duplicates."""
    return sorted(set(items))


def _no_duplicates(pairs):
    seen = {}
    for k, v in pairs:
        if k in seen:
            raise CanonicalError(f"duplicate key {k!r}")
        seen[k] = v
    return seen


def loads(text):
    """Parse one line and refuse duplicate keys; the caller then checks the text with is_canonical."""
    return json.loads(text, object_pairs_hook=_no_duplicates, parse_float=_reject_float, parse_constant=_reject_float)


def _reject_float(text):
    raise CanonicalError(f"floating point is not allowed ({text})")


def is_canonical(line):
    """True when the line is exactly its own canonical form."""
    try:
        return dumps(loads(line)) == line
    except (ValueError, RecursionError):
        return False
