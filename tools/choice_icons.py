#!/usr/bin/env python3
"""The icons of the card editor's lists that the game has none for: one sheet from the free icons of game-icons.net.

usage: choice_icons.py DIR       DIR: a copy of https://github.com/game-icons/icons
Reads duel/release/browser-solo/choice_icons.json (a choice -> the name of an icon) and writes choice_icons.png beside it: cells of 51 pixels, shown at 17,
12 in a row, in the order of the names. Each is drawn on the brown disc the game has around its own icons of Spells. Needs Playwright.
The icons are under CC BY 3.0: the page names the authors, and this program prints them.
"""
import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent.parent / "duel/release/browser-solo"
CELL, ROW = 51, 12
DISC = ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 17 17" width="51" height="51"><circle cx="8.5" cy="8.5" r="8" fill="#4a1002"/>'
        '<circle cx="8.5" cy="8.5" r="7.3" fill="none" stroke="#f7e3cf" stroke-width=".6"/><svg x="2.3" y="2.3" width="12.4" height="12.4" viewBox="{}"><path fill="#fff3e4" d="{}"/></svg></svg>')


def main(argv):
    if len(argv) != 2 or argv[1].startswith("-"):
        raise SystemExit(__doc__)
    from playwright.sync_api import sync_playwright
    names, authors, cells = sorted(set(json.loads((HERE / "choice_icons.json").read_text(encoding="utf-8")).values())), set(), []
    for name in names:
        files = sorted(Path(argv[1]).glob(f"*/{name}.svg"), key=lambda f: (f.parent.name == "badges", f.parent.name not in ("lorc", "delapouite"), str(f)))
        if not files:
            raise SystemExit(f"no icon {name}")
        authors.add(files[0].parent.name)
        text = files[0].read_text(encoding="utf-8")
        paths = [d for d in re.findall(r'\bd="([^"]+)"', text) if d.replace(" ", "") not in ("M00h512v512H0z", "M0,0h512v512H0z")]
        cells.append(DISC.format(re.search(r'viewBox="([^"]+)"', text)[1], " ".join(paths)))
    rows = -(-len(names) // ROW)
    with sync_playwright() as p:
        page = p.chromium.launch().new_page(viewport={"width": CELL * ROW, "height": CELL * rows})
        page.set_content(f'<style>body{{margin:0;display:grid;grid-template-columns:repeat({ROW},{CELL}px)}}svg{{display:block}}</style>' + "".join(cells))
        page.screenshot(path=str(HERE / "choice_icons.png"), omit_background=True)
    try:
        from PIL import Image
        Image.open(HERE / "choice_icons.png").quantize(64, method=2).save(HERE / "choice_icons.png", optimize=True)      # a third of the size
    except ImportError:
        pass
    print(f"{len(names)} icons by {', '.join(sorted(authors))}")


if __name__ == "__main__":
    main(sys.argv)
