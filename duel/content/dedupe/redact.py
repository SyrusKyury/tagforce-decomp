"""Redaction and de-duplication of user-visible diagnostics (spec section 8: "Deduplicate repeating warnings. Protect
private state in user-visible errors"). Builds on the diagnostic builder of W04-B. Stdlib only.

Redaction is by pattern on text fields: a key that names private state followed by `=` or `:` and a value loses the value.
It is a safety net on top of call sites that should never put private state in a message, not a replacement for that.
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent.parent / "errors"))
import diagnostic  # noqa: E402

PRIVATE_KEYS = ("hand", "deck_order", "facedown", "face_down", "seed")
TEXT_FIELDS = ("definition", "file", "location", "observed", "expected", "fix")
HIDDEN = "<hidden>"
_VALUE = r"(\[[^\]]*\]|\{[^}]*\}|\"[^\"]*\"|'[^']*'|[^\s,;]+)"
_PATTERN = re.compile(rf"(?i)\b({'|'.join(PRIVATE_KEYS)})(\s*[=:]\s*){_VALUE}")


def redact_text(text):
    """Replace the value of every private key; the key stays so the message still says what was involved."""
    return _PATTERN.sub(lambda m: f"{m.group(1)}{m.group(2)}{HIDDEN}", text)


def redact(diag):
    """A copy of the diagnostic with every text field redacted. The input is not modified."""
    out = dict(diag)
    for f in TEXT_FIELDS:
        if f in out and isinstance(out[f], str):
            out[f] = redact_text(out[f])
    return out


def publish(diags, limit=200):
    """What the inspector shows: redacted, repeats collapsed with a count, at most `limit` distinct entries.

    Redaction runs first so two messages that differ only in a private value collapse into one. If entries are cut,
    the returned list ends with a summary entry saying how many were not shown (never silently dropped)."""
    shown = diagnostic.dedupe([redact(d) for d in diags])
    if len(shown) <= limit:
        return shown
    hidden = len(shown) - limit
    kept = shown[:limit]
    kept.append({"severity": "info", "code": "SUMMARY", "definition": "-", "file": "-", "observed": f"{hidden} more entries not shown",
                 "expected": f"at most {limit} entries", "recovery": "none", "fix": "Fix the listed entries first", "count": hidden})
    return kept
