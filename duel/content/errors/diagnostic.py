"""Builds inspector diagnostics from errors.json. Stdlib only.

A diagnostic carries every inspector field of the specification (section 8): severity, stable code, definition, file,
location when known, observed value, expected constraint, recovery and suggested fix. Severity and recovery come from the
catalog so they cannot drift per call site; the call site supplies the rest. Repeats are collapsed by `dedupe`.
"""
import json
from pathlib import Path

CATALOG = json.loads(Path(__file__).with_name("errors.json").read_text(encoding="utf-8"))
HIDDEN_WORDS = ("hand", "deck_order", "facedown", "face_down", "seed")


class DiagnosticError(ValueError):
    """The diagnostic cannot be built as asked."""


def make(code, *, definition, file, observed, expected, fix, location=None):
    if code not in CATALOG["codes"]:
        raise DiagnosticError(f"unknown code {code!r}")
    for name, value in (("definition", definition), ("file", file), ("observed", observed), ("expected", expected), ("fix", fix)):
        if not isinstance(value, str) or not value:
            raise DiagnosticError(f"{name} must be a non-empty text")
    entry = CATALOG["codes"][code]
    d = {"severity": entry["severity"], "code": code, "definition": definition, "file": file,
         "observed": observed, "expected": expected, "recovery": entry["recovery"], "fix": fix}
    if location is not None:
        if not (isinstance(location, str) and location):
            raise DiagnosticError("location must be a non-empty text when given")
        d["location"] = location
    return d


def leaks_private_state(diag):
    """True when an observed value names private duel state; user-visible errors must not carry it."""
    text = " ".join(str(diag.get(k, "")) for k in ("observed", "expected", "fix", "location")).lower()
    return any(w in text for w in HIDDEN_WORDS)


def dedupe(diags):
    """Keep the first of every repeated (code, definition, file, location, observed) and count the repeats."""
    seen, out = {}, []
    for d in diags:
        key = (d["code"], d["definition"], d["file"], d.get("location"), d["observed"])
        if key in seen:
            seen[key]["count"] += 1
        else:
            copy = dict(d, count=1)
            seen[key] = copy
            out.append(copy)
    return out
