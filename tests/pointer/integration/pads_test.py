#!/usr/bin/env python3
"""With the mouse off, or on and resting, the pad does what it did before the feature (R05, R19).

Every screen here is built twice: from the sources of BASE, the last revision without the mouse in the game, and from the sources of now.
Both play the same random buttons, and what the player would notice must be the same in every frame. Then a mouse that moves, clicks and
scrolls at random plays the new version, which must not stop. No disc is needed. Exit code 2: not
run, because this is not Linux on x86, or the clone has no history."""
import io
import json
import shutil
import subprocess
import sys
import tarfile
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import run  # noqa: E402

BASE = "9a186e9dda63d67cf132c32ac2ff9204de2dfa85"      # the merge of the plan (#337)
SCREENS = {             # file in replay/: the suite whose screen it takes
    "campus": "campus", "card_viewer": "cardinfo", "deck": "deck-tools", "deck_swap": "deck-swap", "deck_tutorial": "deck-tutorial", "duel_field": "duel-field",
    "duel_list": "duel-list", "duel_panels": "duel-panels", "duel_prompts": "duel-prompts", "field": "field", "limit_list": "card-lists",
    "recipes": "card-lists", "select_card": "select-card", "shop": "shop", "title": "title",
}


def base_sources(to):
    """src/ of BASE below `to`, or why not."""
    if run.run("git", "cat-file", "-e", BASE).returncode:
        r = run.run("git", "fetch", "--depth=1", "origin", BASE, timeout=300)
        if r.returncode:
            return f"the clone has no {BASE}: {r.stderr.strip()[-200:]}"
    r = subprocess.run(["git", "archive", BASE, "src"], cwd=run.ROOT, capture_output=True, timeout=120)
    if r.returncode:
        return r.stderr.decode(errors="replace")
    with tarfile.open(fileobj=io.BytesIO(r.stdout)) as tar:
        tar.extractall(to, filter="data")
    return None


def play(name, mouse, base, change=None):
    """(problem, lines) of one program. `base`: the folder of the old sources, or None. `change`: (file, text, other text)."""
    suite = json.loads((HERE.parent / SCREENS[name] / "suite.json").read_text(encoding="utf-8"))
    suite["tests"] = [f"../integration/replay/{name}.c", "../integration/replay/rest.c", *(t for t in suite["tests"] if not t.startswith("test_"))]
    suite["flags"] = [*suite.get("flags", []), f"-DREPLAY_MOUSE={mouse}", "-Wno-unused", "-Wno-strict-prototypes", "-Wno-old-style-definition"]
    sources = [run.ROOT / s for s in suite["sources"]]
    # Extreme (docs/features/F482) took the place of the slowest speed: both versions begin at the second place of that row
    suite["flags"].append(f"-DANIMATIONS={1 if base else 2}")
    if base:
        sources = [base / s for s in suite["sources"] if s.startswith("src/")] + [s for s in sources if "platform" in s.parts]
        suite["flags"] = [f for f in suite["flags"] if not f.startswith("-Isrc")]
    with tempfile.TemporaryDirectory() as temporary:
        out = Path(temporary)
        if change:
            text = (run.ROOT / change[0]).read_text(encoding="utf-8")
            if text.count(change[1]) != 1:
                return f"{change[0]} does not have {change[1]!r} once", []
            (out / Path(change[0]).name).write_text(text.replace(change[1], change[2]), encoding="utf-8")
            sources = [out / s.name if s == run.ROOT / change[0] else s for s in sources]
        error = run.build(suite, HERE.parent / SCREENS[name], out, "gnu99", sources)
        code, output = (1, error) if error else run.execute(out / "test")
    lines = output.splitlines()
    return (output[-1500:] if code else None), [x for x in lines if not x.endswith("failed")]


def compare(name, base):
    old, a = play(name, 0, base)
    if old:
        return f"{name}: the old version does not run:\n{old}"
    for mouse, what in ((0, "off"), (1, "resting")):
        problem, b = play(name, mouse, None)
        if problem:
            return f"{name}, mouse {what}:\n{problem}"
        if a != b:
            first = next(i for i, (x, y) in enumerate(zip(a, b)) if x != y)
            return f"{name}: with the mouse {what} the pad does something else, first in frames {first * 50} to {first * 50 + 49} of all runs"
    problem, _ = play(name, 2, None)
    return f"{name}: a mouse that does anything stops it:\n{problem}" if problem else None


# versions that change what the pad does by one frame, as the first ones of the deck screens did: the comparison has to see each of them
WRONG = [
    ("deck_swap", "include/host_pointer_deck.h", "    if (host_pointer()->active && dirs->state == 2)", "    if (dirs->state == 2)"),
    ("deck_tutorial", "src/libdeck_tutorial/dt_sort.c", "    if (host_pointer()->active && dirs->state == 2)", "    if (dirs->state == 2)"),
    ("deck", "include/host_pointer_deck.h", "    if (host_pointer()->active && words != 0 && words->state == 2)", "    if (words != 0 && words->state == 2)"),
]


def main():
    reason = run.missing_tools() or (None if shutil.which("git") else "needs git")
    if reason:
        print(f"  not run: {reason}")
        return 2
    with tempfile.TemporaryDirectory() as temporary:
        base = Path(temporary)
        reason = base_sources(base)
        if reason:
            print(f"  not run: {reason}")
            return 2
        with ThreadPoolExecutor() as pool:
            problems = [p for p in pool.map(lambda n: compare(n, base), SCREENS) if p]
            seen = list(pool.map(lambda w: play(w[0], 0, base) + play(w[0], 0, None, w[1:]), WRONG))
        for (name, path, *_), (p, a, q, b) in zip(WRONG, seen):
            if p or q or a == b:
                problems.append(f"{name}: a version of {path} with another pad was not noticed {p or q or ''}")
    print("\n".join(problems) or f"  {len(SCREENS)} screens: the pad does what it did at {BASE[:7]}, with the mouse off and resting; a random mouse stops none")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
