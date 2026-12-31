#!/usr/bin/env python3
"""The card numbers a patch may use in the real game (platform/pc/card_ids.h).

usage: free_card_ids.py            check: no number of the table is mentioned by the game's code (exit 1 when one is)
       free_card_ids.py --create   write the table; refuses when it exists

The game's cards have the numbers 4007..6957, with holes. A card of a patch takes a hole, so every loop, deck and picture table of the
game already covers it. After the holes come the numbers above 6957, up to 8190: only the port has loops that reach them
(host_cards_end), and only when a card has one. Numbers below 4000 are not cards for the game (card_index_from_id). A hole is only safe when no rule tests that number, so the table holds the numbers that appear nowhere in src/
and include/. Which of them are holes is known only with the disc: platform/pc/cards.c looks at the game's own table at run time.

The order of the table is part of the save format: a deck stores the number. Never sort, insert or remove; when a new decompiled file
mentions a number, the check fails and that entry becomes 0 (skipped, its neighbours keep their place). Stdlib only.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TABLE = ROOT / "platform" / "pc" / "card_ids.h"
FIRST, LAST = 4007, 6957
LAST_ABOVE = 8190                 # a number has 13 bits in a duel, and 8191 stands for "none" in the table of the rituals
HEAD = """/* Card numbers for the cards of a patch: never mentioned by the game's code. Made by tools/free_card_ids.py, which explains why the
   order must never change. 0 = withdrawn. */
static const unsigned short card_ids[] = {
"""


def mentioned():
    """Every number in the card range written in the code, and the ranges of the tests of the form (x - FIRST) < COUNT."""
    found = set()
    for path in [*(ROOT / "src").rglob("*.c"), *(ROOT / "include").glob("*.h")]:
        text = re.sub(r"/\*.*?\*/|//[^\n]*", "", path.read_text(encoding="utf-8", errors="replace"), flags=re.S)
        found.update(int(n, 0) for n in re.findall(r"\b(0[xX][0-9A-Fa-f]+|[1-9]\d*)[uUlL]*\b", text))
        for first, count in re.findall(r"-\s*(0[xX][0-9A-Fa-f]+|\d+)[uU]?\)?\s*<\s*(\d+)", text):
            found.update(range(int(first, 0), int(first, 0) + int(count)))
    return {n for n in found if FIRST <= n <= LAST or n in (LAST + 1, LAST + 2)}       # above, numbers like 8000 are life points and places on the screen; the rules name two


def table():
    return [int(n) for n in re.findall(r"\b\d+\b", TABLE.read_text(encoding="utf-8").split("{", 1)[1])]


def main(argv):
    used = mentioned()
    if argv[1:] == ["--create"]:
        if TABLE.exists():
            print("the table exists: its order is part of the save format")
            return 1
        ids = [n for n in range(FIRST, LAST_ABOVE + 1) if n not in used]
        rows = ["    " + " ".join(f"{n}," for n in ids[i:i + 16]) for i in range(0, len(ids), 16)]
        TABLE.write_text(HEAD + "\n".join(rows) + "\n};\n", encoding="utf-8")
        print(f"{len(ids)} numbers")
        return 0
    ids = [n for n in table() if n]
    bad = sorted(set(ids) & used)
    if bad or len(set(ids)) != len(ids) or any(not FIRST <= n <= LAST_ABOVE for n in ids):
        print("PROBLEM: write 0 in place of " + ", ".join(map(str, bad)) if bad else "PROBLEM: damaged table")
        return 1
    print(f"ok: {len(ids)} numbers, none mentioned by the game's code")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
