#!/usr/bin/env python3
"""Every suite that needs no disc, side by side, the quick ones first. For before a pull request; the checks on GitHub stay as they are.

usage: check_all.py [--quick] [--sets N] [--seed N] [--jobs N] [--logs DIR]

1. quick (about 2 minutes): the game takes every file of random cards, the scenarios of the duel engine, the writer of effects, the guards.
2. the rest: every other suite, and whole duels with random cards. --quick leaves it out.
A failure in 1 stops it at once; 2 goes on to the end. It shows the end of the log of each failure. The random cards are other ones for every commit; the first seed is in the output, and
--seed repeats a run. Exit 0: all passed. 1: something failed. 2: a tool is missing, so not everything can run."""
import argparse
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DUEL = ROOT / "tests/game-duel"
sys.path[:0] = [str(DUEL), str(ROOT / "tools")]
PY, CARDS, DUELS = sys.executable, 60, 10
stopping, running, lock = threading.Event(), set(), threading.Lock()


class Failed(Exception):
    pass


def run(*args, env=None, timeout=1500):
    """The output of a program, both streams. It is killed, with all it has started, when another suite has failed."""
    if stopping.is_set():
        raise Failed("stopped")
    p = subprocess.Popen([str(a) for a in args], cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace",
                         env={**os.environ, "GAME_CARDS_REQUIRED": "1", **(env or {})}, start_new_session=True)
    with lock:
        running.add(p)
    try:
        out = p.communicate(timeout=timeout)[0]
    except subprocess.TimeoutExpired:
        os.killpg(p.pid, signal.SIGKILL)
        raise Failed(f"no end after {timeout} s: {args}")
    finally:
        with lock:
            running.discard(p)
    if p.returncode:
        raise Failed(out)
    return out


def tests(folder):
    return lambda: run(PY, "-m", "unittest", "discover", "-s", folder)


def random_file(tmp, seed, *how):
    path = tmp / f"cards-{seed}{'-lua' if how else ''}.bin"
    run("node", DUEL / "random_cards.js", path, seed, CARDS, *how)
    return path


def taken(tmp, seed):
    """One duel: enough to know that the game has not refused the file, and with it every card."""
    path = random_file(tmp, seed)
    run(tmp / "random", path, CARDS, 0, 1)
    for f in (path, Path(f"{path}.json")):
        f.unlink()


def whole_duels(tmp, seed, lua):
    """The same duels in the i386 program, in the wasm module of the page and, for some, with the Lua of the effects."""
    path = random_file(tmp, seed)
    native = run(tmp / "random", path, CARDS, 0, DUELS)
    if native.count(" duel ") != DUELS or "no card added" in native:
        raise Failed(f"seed {seed}\n{native}")
    wasm = run("node", DUEL / "lab_trace.js", tmp / "lab.wasm", path, CARDS, 0, DUELS)
    traces = [re.findall(r"^(\w+) duel (\d+):.*?(\d+) events, trace (\d+)", text, re.M) for text in (native, wasm)]
    traces = [[t[:2] if t[0] == "ENDLESS" else t for t in found] for found in traces]
    if traces[0] != traces[1]:
        raise Failed(f"seed {seed}: the page plays other duels\n{native}\n{wasm}")
    if lua and run(tmp / "random", random_file(tmp, seed, "lua"), CARDS, 0, DUELS) != native:
        raise Failed(f"seed {seed}: the Lua plays other duels\n{native}")
    for f in tmp.glob(f"cards-{seed}[.-]*"):
        f.unlink()


def batch(jobs, workers, logs, times, to_the_end=False):
    """jobs: (name, function), the longest first. The first failure stops the others, unless they go on to the end."""
    failures = []
    with ThreadPoolExecutor(workers) as pool:
        def one(name, work):
            start = time.time()
            out = work()
            if logs and out:
                (logs / f"{name.replace('/', '_')}.txt").write_text(out, encoding="utf-8")
            times.append((time.time() - start, name))
        futures = {pool.submit(one, *job): job[0] for job in jobs}
        for f in as_completed(futures):
            if f.exception() is None:
                continue
            e = f.exception()
            failures.append(f"FAIL {futures[f]}\n" + "\n".join((str(e) or repr(e)).strip().splitlines()[-25 if to_the_end else -40:]))
            if not to_the_end:
                stopping.set()
                with lock:
                    for p in running:
                        try:
                            os.killpg(p.pid, signal.SIGKILL)
                        except ProcessLookupError:
                            pass
                for other in futures:
                    other.cancel()
                break
    if failures:
        raise Failed("\n\n".join(failures[:8]) + (f"\n... and {len(failures) - 8} more" if len(failures) > 8 else ""))


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("--quick", action="store_true")
    a.add_argument("--sets", type=int, default=60)
    a.add_argument("--seed", type=int)
    a.add_argument("--jobs", type=int, default=(os.cpu_count() or 2) + 1)
    a.add_argument("--logs", type=Path)
    o = a.parse_args()
    missing = [t for t in ("node", "gcc", "ld", "clang", "wasm-ld") if not shutil.which(t)]
    if missing:
        print("missing:", ", ".join(missing))
        return 2
    import build
    import lab_build
    if o.logs:
        o.logs.mkdir(parents=True, exist_ok=True)
    seed = o.seed or int(subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout[:7] or "1", 16) % 900000 + 101
    start, times = time.time(), []

    def made(name, work):
        def do():
            if work() is None:
                raise Failed(f"{name}: not built")
        return do
    with tempfile.TemporaryDirectory() as folder:
        tmp = Path(folder)
        try:
            batch([("build the duels", made("duels", lambda: build.build(tmp / "random", "random_duel.c"))),
                   ("build the page's module", made("module", lambda: lab_build.build(tmp / "lab.wasm")))], o.jobs, o.logs, times)
            quick = [("duel/content/patch-js", tests("duel/content/patch-js")), ("scenarios", lambda: run(PY, DUEL / "test_game_duel.py")),
                     ("port guard", lambda: run(PY, "tools/port_guard.py")), ("port sizes", lambda: run(PY, "tools/port_sizes.py")), ("feature plans", lambda: run(PY, "tools/feature_workflow.py", "validate"))]
            quick += [(f"cards of seed {n}", lambda n=n: taken(tmp, n)) for n in range(seed, seed + o.sets)]
            batch(quick, o.jobs, o.logs, times)
            print(f"quick: ok, {time.time() - start:.0f} s, first seed {seed}", flush=True)
            if not o.quick:
                rest = [("tests/game-cards", tests("tests/game-cards")), ("tests/game-cards/foils", tests("tests/game-cards/foils")), ("editor", lambda: run(PY, "duel/release/browser-solo/cards_check.py", "--native")),
                        ("tests/game-packs", tests("tests/game-packs")), ("tests/game-recipes", tests("tests/game-recipes")), ("tests/game-banlists", tests("tests/game-banlists")), ("banlists page", lambda: run(PY, "tests/game-banlists/page_check.py")), ("tests/game-characters", tests("tests/game-characters")), ("tests/game-events", tests("tests/game-events")), ("tests/deck-builder", tests("tests/deck-builder")), ("recipes page", lambda: run(PY, "tests/game-recipes/page_check.py")), ("tests/pointer", lambda: run(PY, "tests/pointer/run.py", "--all")), ("page", lambda: run(PY, "tests/game-cards/page_check.py")),
                        ("other duel engines", lambda: run("node", DUEL / "lab_phases.js", tmp / "lab.wasm"))]
                rest += [(str(p.relative_to(ROOT)), lambda p=p: run(PY, p)) for p in sorted(DUEL.glob("test_*.py")) if p.name not in ("test_game_duel.py", "test_random_duels.py")]
                rest += [(str(p.relative_to(ROOT)), tests(p)) for p in sorted({p.parent for p in (ROOT / "tests/game-clips").rglob("test_*.py")})]
                own = {p.parent for p in (ROOT / "duel").rglob("run_tests.py")}
                folders = {p.parent for p in (ROOT / "duel").rglob("test_*.py")} - own - {ROOT / "duel/content/patch-js"}
                rest += [(str(p.relative_to(ROOT)), lambda p=p: run(PY, p / "run_tests.py")) for p in sorted(own)]
                rest += [(str(p.relative_to(ROOT)), tests(p)) for p in sorted(folders)]
                rest += [(f"duels of seed {n}", lambda n=n, k=k: whole_duels(tmp, n, k % 4 == 0)) for k, n in enumerate(range(seed, seed + o.sets))]
                batch(rest, o.jobs, o.logs, times, to_the_end=True)
        except Failed as e:
            print(e)
            print(f"stopped after {time.time() - start:.0f} s; seed {seed}")
            return 1
    print(f"all {len(times)} checks passed, {time.time() - start:.0f} s. Longest: " + ", ".join(f"{n} {t:.0f} s" for t, n in sorted(times, reverse=True)[:5]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
