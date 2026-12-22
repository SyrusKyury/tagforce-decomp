#!/usr/bin/env python3
"""Writes the card table of duel_custom from a content root (stdlib only, Python 3.11+).

usage: export_table.py ROOT            prints the table; a summary of what was left out goes to stderr
A card enters the table when the content scan (duel/content/scan) accepts its folder and its type is "monster". Only its numbers
are used: atk, def and level. A monster whose abilities include "effect" still enters, as a vanilla monster: the engine does not run
card scripts in this driver, and the summary counts how many such cards there are so that nobody mistakes the duel for the real
card. Spells and traps are left out (the driver has none of the custom kind). Cards are sorted by folded id, so the same cards under any
layout give the same table. At most CUSTOM_MAX_CARDS cards are written; the rest are counted as left out.
"""
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent.parent / "content" / "scan"))
import scan  # noqa: E402

MAX_CARDS = 64
MAX_STAT = 1_000_000


def _limit_from_header():
    text = (HERE / "duel_custom.h").read_text(encoding="utf-8")
    return int(re.search(r"#define CUSTOM_MAX_CARDS (\d+)u", text).group(1)), int(re.search(r"#define CUSTOM_MAX_STAT (\d+)", text).group(1))


def export(root):
    """Returns (text, summary). summary: cards, effect_ignored, spells_traps, too_many, out_of_range, rejected_folders."""
    result = scan.discover(root)
    summary = {"cards": 0, "effect_ignored": 0, "spells_traps": 0, "too_many": 0, "out_of_range": 0,
               "rejected_folders": len(result["rejected"])}
    lines = []
    for item in result["cards"]:
        e = item["entry"]
        if e.get("type") != "monster":
            summary["spells_traps"] += 1
            continue
        atk, dfn, level = e.get("atk"), e.get("def"), e.get("level")
        if not all(isinstance(v, int) and not isinstance(v, bool) for v in (atk, dfn, level)) or not (
                0 <= atk <= MAX_STAT and 0 <= dfn <= MAX_STAT and 1 <= level <= 12):
            summary["out_of_range"] += 1
            continue
        if len(lines) >= MAX_CARDS:
            summary["too_many"] += 1
            continue
        if "effect" in e.get("abilities", []):
            summary["effect_ignored"] += 1
        lines.append(f"{atk} {dfn} {level}")
    summary["cards"] = len(lines)
    return "".join(f"{ln}\n" for ln in lines), summary


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    text, summary = export(argv[1])
    sys.stdout.write(text)
    print("table: " + ", ".join(f"{k} {v}" for k, v in summary.items()), file=sys.stderr)
    return 0 if summary["cards"] else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
