"""Malformed content and malicious script exercise (W14-F). Stdlib only, Python 3.11+.

Content side: builds a card root with a few valid cards among many hostile folders (broken and binary TOML, invalid UTF-8, empty
file, huge file, deep nesting, wrong types, huge or odd names, duplicate ids, a link that points outside the root) and runs the
recovery pipeline (W04-L). Script side: runs the sandbox's malicious fixtures (duel/lua/malicious) through its own test runner.
Both report counts; nothing here raises on hostile input, and no valid neighbor is lost.
"""
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(REPO / "duel" / "content" / "recovery"))
import recovery  # noqa: E402  (puts the sibling modules on sys.path)
import atomic  # noqa: E402

FIXTURE = REPO / "duel" / "content" / "fixture-card" / "sky-dragon"
VALID = ["lab.good-one", "lab.good-two", "lab.good-three"]


def make_card(folder, id_):
    folder.mkdir(parents=True)
    text = (FIXTURE / "card.toml").read_text(encoding="utf-8").replace('id = "lab.sky-dragon"', f'id = "{id_}"')
    (folder / "card.toml").write_text(text, encoding="utf-8")
    shutil.copy(FIXTURE / "effect-dragon-power.lua", folder / "effect-dragon-power.lua")


def hostile_cases():
    """(folder name, bytes of card.toml or None for a folder without one) — each must be rejected or ignored, never crash."""
    sky = (FIXTURE / "card.toml").read_text(encoding="utf-8")
    return [
        ("h-unclosed", b"id = ["),
        ("h-binary", bytes(range(256)) * 8),
        ("h-bad-utf8", b"\xff\xfe\xfd id = 'x'"),
        ("h-empty", b""),
        ("h-nul", b"id = 'a\x00b'"),
        ("h-huge", b"# " + b"x" * (3 * 1024 * 1024)),
        ("h-deep-array", b"id = " + b"[" * 5000 + b"]" * 5000),
        ("h-wrong-type", sky.replace('name = "Sky Dragon"', "name = 42").encode()),
        ("h-bidi-id", sky.replace('id = "lab.sky-dragon"', 'id = "lab.\u202egood"').encode()),
        ("h-long-id", sky.replace('id = "lab.sky-dragon"', 'id = "lab.' + "a" * 5000 + '"').encode()),
        ("h-traversal-id", sky.replace('id = "lab.sky-dragon"', 'id = "../../etc/passwd"').encode()),
        ("h-no-card-file", None),
    ]


def build_root(root):
    root = Path(root)
    root.mkdir(parents=True, exist_ok=True)
    for i, id_ in enumerate(VALID):
        make_card(root / f"ok-{i}", id_)
    for name, data in hostile_cases():
        folder = root / name
        folder.mkdir()
        if data is not None:
            (folder / "card.toml").write_bytes(data)
    # two folders that claim one id
    make_card(root / "dup-a", "lab.dup")
    make_card(root / "dup-b", "lab.dup")
    # a folder named with odd characters
    odd = root / "odd name \u00e9 \u202e"
    try:
        make_card(odd, "lab.odd")
    except OSError:
        pass
    # a link that points outside the root (not followed by the scan)
    outside = root.parent / (root.name + "-outside")
    make_card(outside, "lab.outside")
    try:
        os.symlink(outside, root / "link-out", target_is_directory=True)
    except (OSError, NotImplementedError):
        pass
    return root


def run_content(tmp):
    tmp = Path(tmp)
    root = build_root(tmp / "cards")
    store = tmp / "store"
    report = recovery.recover(root, store)
    body, _source = atomic.load(store)
    ids = sorted(c["entry"]["id"] for c in (body or {}).get("cards", []))
    return {"status": report["status"], "published": report["published"], "counts": report["counts"], "ids": ids,
            "diagnostics": len(report["diagnostics"]), "rejected": sorted((body or {}).get("rejected", []))}


def run_scripts():
    """Runs the sandbox's malicious-script suite; returns (passed, output tail)."""
    runner = REPO / "duel" / "lua" / "malicious" / "run_tests.py"
    p = subprocess.run([sys.executable, str(runner)], capture_output=True, text=True, timeout=600)
    lines = [ln for ln in (p.stdout + p.stderr).splitlines() if ln.strip()]
    passes = sum(1 for ln in lines if ln.startswith("PASS "))
    return p.returncode == 0, passes, lines[-3:]


def main(argv):
    with tempfile.TemporaryDirectory() as tmp:
        c = run_content(tmp)
    print(f"content: status {c['status']}, {len(c['ids'])} valid cards kept, {c['counts']['rejected']} rejected, "
          f"{c['diagnostics']} diagnostics")
    ok, passes, tail = run_scripts()
    print(f"scripts: {'ok' if ok else 'FAILED'}, {passes} malicious-script tests passed")
    return 0 if c["status"] == "OK" and ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
