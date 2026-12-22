"""Validates one card.toml and reports CARD_SCHEMA diagnostics with file, line and field. Stdlib only, Python 3.11+.

It joins the schema validator (W04-A) and the diagnostic builder (W04-B). A malformed file or an invalid field never
raises: the caller gets the diagnostics and a `card` of None, so one broken definition cannot stop its neighbours
(spec section 8: quarantine the definition, expose file, line, field and remedy).
"""
import re
import sys
import tomllib
from pathlib import Path

HERE = Path(__file__).parent
for sub in ("schema", "errors"):
    sys.path.insert(0, str(HERE.parent / sub))
import card_schema  # noqa: E402
import diagnostic  # noqa: E402

MAX_CARD_FILE_BYTES = 256 * 1024
_LINE = re.compile(r"line (\d+)")


def _line_of_field(text, field):
    """1-based line of `field = ...` at the top level or inside a table; None when not found."""
    name = re.escape(field.split("[")[0].split(".")[0])
    for n, line in enumerate(text.split("\n"), 1):
        if re.match(rf"\s*{name}\s*=", line):
            return n
    return None


def parse_card_text(text, file="card.toml"):
    """Return (card, diagnostics). `card` is the parsed table when it is valid, else None."""
    definition = "unknown"
    if len(text.encode("utf-8")) > MAX_CARD_FILE_BYTES:
        return None, [diagnostic.make("CARD_SCHEMA", definition=definition, file=file, observed="file larger than limit",
                                      expected=f"at most {MAX_CARD_FILE_BYTES} bytes", fix="Shorten the file")]
    try:
        table = tomllib.loads(text)
    # tomllib may hit Python's integer conversion or nesting limit before reporting a syntax error.
    except (ValueError, RecursionError) as e:
        m = _LINE.search(str(e))
        return None, [diagnostic.make("CARD_SCHEMA", definition=definition, file=file, location=f"line {m.group(1)}" if m else None,
                                      observed=str(e), expected="valid TOML", fix="Correct the syntax at the reported line")]
    if isinstance(table.get("id"), str) and table["id"]:
        definition = table["id"]
    diags = []
    for problem in card_schema.validate(table):
        field, _, what = problem.partition(": ")
        line = _line_of_field(text, field)
        diags.append(diagnostic.make("CARD_SCHEMA", definition=definition, file=file,
                                     location=f"line {line}" if line else None, observed=problem,
                                     expected=what or "a valid value", fix=f"Fix field '{field}'"))
    return (None if diags else table), diagnostic.dedupe(diags)


def parse_card_file(path):
    """Read a file (read-only) and parse it. A missing or undecodable file is a CARD_SCHEMA diagnostic too."""
    path = Path(path)
    try:
        data = path.read_bytes()
        text = data.decode("utf-8")
    except (OSError, UnicodeDecodeError) as e:
        return None, [diagnostic.make("CARD_SCHEMA", definition="unknown", file=path.name, observed=type(e).__name__,
                                      expected="a readable UTF-8 file", fix="Check that card.toml exists and is UTF-8")]
    return parse_card_text(text, path.name)


def main(argv):
    if len(argv) != 2:
        print("usage: parse_card.py card.toml", file=sys.stderr)
        return 2
    card, diags = parse_card_file(argv[1])
    for d in diags:
        print(f"{d['severity']} {d['code']} {d['definition']} {d['file']} {d.get('location', '-')}: {d['observed']}")
    print(f"{len(diags)} diagnostics")
    return 0 if card is not None else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
