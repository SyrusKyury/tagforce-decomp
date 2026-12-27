#!/usr/bin/env python3
"""An invented answer of the card database that the deck builder asks (duel/release/browser-solo/card_facts.js): the names of game_cards.json with texts and values
made up from their numbers. No test asks the real one. usage: made_up.py OUT.json"""
import json
import sys
from pathlib import Path

SITE = Path(__file__).resolve().parents[2] / "duel/release/browser-solo"
RACES = "Dragon,Zombie,Fiend,Pyro,Sea Serpent,Rock,Machine,Fish,Dinosaur,Insect,Beast,Beast-Warrior,Plant,Aqua,Warrior,Winged Beast,Fairy,Spellcaster,Thunder,Reptile".split(",")
PASSWORDS = {4007: 89631139, 4837: 24094653, 4008: 15025844}


def password(number):
    return PASSWORDS.get(number, 10000000 + number)


def fusions():
    return {int(line.split()[1]) for line in (SITE / "game_lists.txt").read_text(encoding="utf-8").splitlines() if line.startswith("fusion ")}


def card(n, name, fused):
    c = {"id": password(n), "name": name, "desc": f"What {name} does is made up for the tests: {'draw' if n % 9 == 0 else 'destroy'} a card.\r\n(Number {n})", "misc_info": [{"konami_id": n}],
         "card_images": [{"id": password(n)}, {"id": password(n) + 50000000}]}
    if n == 4837 or (n not in fused and n not in PASSWORDS and n % 5 == 3):
        return c | {"type": "Spell Card", "frameType": "spell", "race": "Normal" if n == 4837 else ("Normal", "Continuous", "Equip", "Field", "Quick-Play", "Ritual")[n % 6]}
    if n not in fused and n not in PASSWORDS and n % 7 == 3:
        return c | {"type": "Trap Card", "frameType": "trap", "race": ("Normal", "Continuous", "Counter")[n % 3]}
    kind, frame = ("Fusion Monster", "fusion") if n in fused else ("Normal Monster", "normal") if n in PASSWORDS else (("Normal Monster", "normal"), ("Effect Monster", "effect"), ("Flip Effect Monster", "effect"),
                                                                                                                  ("Ritual Effect Monster", "ritual"), ("Toon Monster", "effect"), ("Spirit Monster", "effect"))[n % 6]
    c |= {"type": kind, "frameType": frame, "race": RACES[n % 20], "attribute": "LIGHT DARK WATER FIRE EARTH WIND".split()[n % 6], "level": n % 8 + 1, "atk": n * 7 % 31 * 100, "def": n * 3 % 26 * 100}
    if n == 4007:
        c |= {"race": "Dragon", "attribute": "LIGHT", "level": 8, "atk": 3000, "def": 2500}
    if n == 4011:
        c |= {"atk": None}
    return c


def make(out):
    names = {int(k): v for k, v in json.loads((SITE / "game_cards.json").read_text(encoding="utf-8")).items()}
    fused = fusions()
    data = [card(n, name, fused) for n, name in names.items()]
    data += [{"id": 1, "name": "Later card", "type": "Effect Monster", "frameType": "effect", "misc_info": [{"konami_id": 15000}]}, {"id": 2, "name": "No number", "type": "Spell Card", "misc_info": [{}]}, {"id": 3, "name": "Bare"}]
    Path(out).write_text(json.dumps({"data": data}), encoding="utf-8")
    return len(names)


if __name__ == "__main__":
    make(sys.argv[1])
