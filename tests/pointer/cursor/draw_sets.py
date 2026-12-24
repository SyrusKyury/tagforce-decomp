#!/usr/bin/env python3
"""Draws the pointer images of platform/web/ui/cursors/ (docs/features/F335/FEATURE.md, section 4.7). Needs Pillow.

usage: draw_sets.py [--sheet FILE.png]      writes every set; --sheet also writes an overview on light and dark

They are original drawings made of plain shapes, under the license of the project. Each set has five 64 x 64 images, one for each state.
To add a set by hand: a folder with normal, clickable, refused, dragging and busy (.png), and an entry in sets.json."""
import argparse
import json
import math
from pathlib import Path

from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parents[3] / "platform/web/ui/cursors"
STATES = ("normal", "clickable", "refused", "dragging", "busy")
S = 8                      # drawn this many times larger, then scaled down
N = 64
DARK, LIGHT = (18, 20, 28, 255), (250, 251, 255, 255)
RED, BLUE, GREY = (214, 48, 49, 255), (43, 125, 233, 255), (150, 156, 170, 255)


def scaled(points):
    return [(x * S, y * S) for x, y in points]


def shape(d, points, fill, edge, width, halo=None, wide=3.2):
    """A polygon with an edge, and around it a halo in the opposite tone: one of the two is always readable."""
    p = scaled(points)
    for color, w in ((halo, width + wide), (edge, width)):
        if color:
            d.line([*p, p[0], p[1]], fill=color, width=round(2 * w * S), joint="curve")
            for x, y in p:
                r = w * S
                d.ellipse((x - r, y - r, x + r, y + r), fill=color)
    d.polygon(p, fill=fill)


def disc(d, x, y, r, fill):
    d.ellipse([v * S for v in (x - r, y - r, x + r, y + r)], fill=fill)


def line(d, points, fill, width):
    d.line(scaled(points), fill=fill, width=round(width * S), joint="curve")
    for x, y in points:
        disc(d, x, y, width / 2, fill)


def badge(d, state, x=47, y=47):
    """The small mark of a state, the same in every set and close to the one the page adds to the player's own image."""
    if state == "refused":
        disc(d, x, y, 14, LIGHT)
        disc(d, x, y, 12, RED)
        line(d, [(x - 5, y - 5), (x + 5, y + 5)], LIGHT, 3.6)
        line(d, [(x - 5, y + 5), (x + 5, y - 5)], LIGHT, 3.6)
    elif state == "dragging":
        disc(d, x, y, 14, LIGHT)
        disc(d, x, y, 12, BLUE)
        for ax, ay in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            line(d, [(x, y), (x + 7 * ax, y + 7 * ay)], LIGHT, 2.4)
            d.polygon(scaled([(x + 10 * ax, y + 10 * ay), (x + 6 * ax - 3.6 * ay, y + 6 * ay - 3.6 * ax), (x + 6 * ax + 3.6 * ay, y + 6 * ay + 3.6 * ax)]), fill=LIGHT)
    elif state == "busy":
        disc(d, x, y, 14, LIGHT)
        disc(d, x, y, 12, (70, 76, 92, 255))
        for i in (-1, 0, 1):
            disc(d, x + i * 6.4, y, 2.4, LIGHT)


ARROW = [(5, 4), (5, 42), (14.5, 33.5), (20.5, 47.5), (28, 44.3), (22, 30.6), (34.5, 30.6)]


def arrow(d, state, fill, active, edge, halo):
    shape(d, ARROW, active if state == "clickable" else fill, edge, 1.6, halo, 1.4)


def hand(d, state):
    fill = {"clickable": (255, 214, 120, 255), "busy": (224, 226, 233, 255)}.get(state, LIGHT)
    fingers = [((18, 8), (18, 34), 7)]
    curled = [((26.5, 24), (26.5, 34), 7), ((34.5, 26), (34.5, 35), 7), ((42, 29), (42, 36), 6.4)]
    if state == "dragging":
        fingers = [((18, 22), (18, 34), 7)]
    palm = [(15.5, 32), (45, 33), (44, 45), (39, 53), (24, 53), (15, 44)]
    thumb = ((10, 32), (17, 42), 6.4)
    for extra, color in ((3.4, (255, 255, 255, 200)), (2.2, DARK)):
        for a, b, w in (*fingers, *curled, thumb):
            line(d, [a, b], color, w + 2 * extra)
        p = scaled(palm)
        d.line([*p, p[0], p[1]], fill=color, width=round(2 * extra * S), joint="curve")
    for a, b, w in (*fingers, *curled, thumb):
        line(d, [a, b], fill, w)
    d.polygon(scaled(palm), fill=fill)
    for x in (22.4, 30.6, 38.4):
        line(d, [(x, 33), (x, 38)], DARK, 1.3)
    shape(d, [(23, 53), (40, 53), (40, 58), (23, 58)], (52, 96, 168, 255), DARK, 1.6)


def ring(d, state):
    color = {"clickable": (22, 176, 122, 255), "refused": RED, "busy": GREY}.get(state, (34, 128, 226, 255))
    c, r = 28, 19 if state != "clickable" else 16
    for w, col in ((9, DARK), (6.4, LIGHT), (3.6, color)):
        box = [v * S for v in (c - r - w / 2, c - r - w / 2, c + r + w / 2, c + r + w / 2)]
        d.ellipse(box, outline=col, width=round(w * S))
        for a in range(4):
            x, y = math.cos(a * math.pi / 2), math.sin(a * math.pi / 2)
            line(d, [(c + x * (r + 1), c + y * (r + 1)), (c + x * (r + 5), c + y * (r + 5))], col, w)
    disc(d, c, c, 4.2, DARK)
    disc(d, c, c, 3.1, LIGHT)
    disc(d, c, c, 1.9, color)


def blade(d, state):
    steel, shade = ((255, 226, 130, 255), (222, 168, 48, 255)) if state == "clickable" else ((236, 240, 248, 255), (164, 176, 198, 255))
    along = lambda t, s: (5 + t * 0.7071 - s * 0.7071, 5 + t * 0.7071 + s * 0.7071)      # noqa: E731
    outline = [along(0, 0), along(9, -5), along(38, -5), along(38, 5), along(9, 5)]
    guard = [along(38, -13), along(43, -13), along(43, 13), along(38, 13)]
    grip = [along(43, -3), along(56, -3), along(56, 3), along(43, 3)]
    for part in (outline, guard, grip):
        shape(d, part, LIGHT, DARK, 1.5, LIGHT, 1.2)
    for part in (outline, guard, grip):
        shape(d, part, LIGHT, DARK, 1.5)
    d.polygon(scaled(outline), fill=steel)
    d.polygon(scaled([along(0, 0), along(9, 5), along(38, 5), along(38, 0)]), fill=shade)
    d.polygon(scaled(guard), fill=(196, 140, 40, 255))
    d.polygon(scaled(grip), fill=(120, 58, 44, 255))
    disc(d, *along(59, 0), 4.6, DARK)
    disc(d, *along(59, 0), 3.2, (196, 140, 40, 255))


def crystal(d, state):
    a, b, c = ((255, 190, 236, 255), (244, 114, 208, 255), (190, 52, 150, 255)) if state == "clickable" else ((190, 246, 255, 255), (74, 196, 232, 255), (28, 112, 176, 255))
    tip, left, right, low, mid = (5, 4), (9, 36), (36, 9), (40, 40), (24, 24)
    shape(d, [tip, right, low, left], b, DARK, 1.7, LIGHT, 1.4)
    d.polygon(scaled([tip, right, mid]), fill=a)
    d.polygon(scaled([tip, left, mid]), fill=b)
    d.polygon(scaled([left, low, mid]), fill=c)
    d.polygon(scaled([right, low, mid]), fill=tuple((p + q) // 2 for p, q in zip(b, c)))
    line(d, [tip, mid], LIGHT, 1.1)
    line(d, [(12, 9), (22, 11)], LIGHT, 2)


SETS = {
    "classic": ("Classic", (5, 4), lambda d, s: arrow(d, s, LIGHT, (120, 196, 255, 255), DARK, LIGHT)),
    "night": ("Night", (5, 4), lambda d, s: arrow(d, s, (30, 32, 44, 255), (255, 176, 46, 255), LIGHT, DARK)),
    "glove": ("Glove", (18, 5), hand),
    "target": ("Target", (28, 28), ring),
    "blade": ("Blade", (5, 5), blade),
    "crystal": ("Crystal", (5, 4), crystal),
}


def draw(name, state):
    image = Image.new("RGBA", (N * S, N * S), (0, 0, 0, 0))
    d = ImageDraw.Draw(image)
    SETS[name][2](d, state)
    badge(d, state)
    return image.resize((N, N), Image.LANCZOS)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--sheet")
    a = parser.parse_args()
    sheet = Image.new("RGBA", (len(STATES) * 2 * 72 + 8, len(SETS) * 72 + 8), (255, 255, 255, 255))
    ImageDraw.Draw(sheet).rectangle((len(STATES) * 72 + 4, 0, sheet.width, sheet.height), fill=(12, 14, 20, 255))
    for row, name in enumerate(SETS):
        (OUT / name).mkdir(parents=True, exist_ok=True)
        for column, state in enumerate(STATES):
            image = draw(name, state)
            image.save(OUT / name / f"{state}.png", optimize=True)
            for half in range(2):
                sheet.alpha_composite(image, (8 + (column + half * len(STATES)) * 72, 8 + row * 72))
    index = [{"id": k, "name": v[0], "hot": list(v[1])} for k, v in SETS.items()]
    (OUT / "sets.json").write_text("[\n" + ",\n".join("  " + json.dumps(e) for e in index) + "\n]\n", encoding="utf-8")
    if a.sheet:
        sheet.save(a.sheet)
    print(f"{len(SETS)} sets of {len(STATES)} images")


if __name__ == "__main__":
    main()
