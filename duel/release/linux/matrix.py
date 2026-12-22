#!/usr/bin/env python3
"""Linux entry of the platform matrix: runs every duel module suite on this host and prints one summary.

usage: matrix.py [--json FILE] [--only SUBSTRING] [--jobs N]
Discovers, under duel/, every directory with a run_tests.py (C17 suites with the function-to-test map) and every directory with
test_*.py files (Python unittest suites), runs each in a temporary working directory (so no test leaves files in the
repository), and reports per suite: status, tests passed, and for C suites the build evidence line and the map counts.
Exit code 0 only when every suite passed. The summary says which compiler and Python ran; it never claims sanitizer or
second-compiler evidence that the C suites did not print themselves.
Stdlib only, Python 3.11+.
"""
import json
import os
import platform
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = next(p for p in HERE.parents if (p / "duel").is_dir() and (p / "docs").is_dir())
DUEL = REPO / "duel"
TIMEOUT = 900


def discover(only=""):
    """[(kind, directory)] sorted by path; kind is "c" or "py"."""
    found = []
    for run in sorted(DUEL.rglob("run_tests.py")):
        found.append(("c", run.parent))
    for d in sorted({p.parent for p in DUEL.rglob("test_*.py")}):
        if (d / "run_tests.py").exists():
            continue
        found.append(("py", d))
    found.sort(key=lambda kd: str(kd[1]))
    return [(k, d) for k, d in found if only in d.relative_to(REPO).as_posix()]


def parse_c(output):
    """(passed, map_counts or None, evidence or None) from a C suite's output."""
    passed = len(re.findall(r"^PASS ", output, re.M))
    m = re.search(r"Verified functions and links:\s*\((\d+),\s*(\d+)\)", output)
    counts = (int(m.group(1)), int(m.group(2))) if m else None
    e = re.search(r"^build:\s*(.+)$", output, re.M)
    return passed, counts, e.group(1).strip() if e else None


def parse_py(output):
    """Tests run according to unittest's "Ran N tests" line, or None."""
    m = re.search(r"Ran (\d+) tests?", output)
    return int(m.group(1)) if m else None


def run_suite(item):
    kind, d = item
    rel = d.relative_to(REPO).as_posix()          # the same names on every host
    with tempfile.TemporaryDirectory() as tmp:
        try:
            if kind == "c":
                cmd = [sys.executable, str(d / "run_tests.py")]
            else:
                cmd = [sys.executable, "-m", "unittest", "discover", "-s", str(d), "-t", str(d)]
            r = subprocess.run(cmd, cwd=tmp, capture_output=True, text=True, timeout=TIMEOUT)
            out = r.stdout + r.stderr
            ok = r.returncode == 0
        except subprocess.TimeoutExpired:
            out, ok = "timeout", False
    rec = {"suite": rel, "kind": kind, "status": "PASS" if ok else "FAIL"}
    if kind == "c":
        passed, counts, evidence = parse_c(out)
        rec.update(tests=passed, map=counts, evidence=evidence)
        if ok and (passed == 0 or counts is None):
            rec["status"] = "FAIL"          # a suite that ran no tests or no map check is not a pass
    else:
        n = parse_py(out)
        rec["tests"] = n
        if ok and not n:
            rec["status"] = "FAIL"
    if rec["status"] == "FAIL":
        rec["tail"] = out[-1500:]
    return rec


def toolchain():
    def ver(cmd):
        try:
            return subprocess.run(cmd, capture_output=True, text=True).stdout.splitlines()[0]
        except (OSError, IndexError):
            return "not found"
    return {"os": platform.platform(), "python": platform.python_version(), "gcc": ver(["gcc", "--version"]),
            "git": subprocess.run(["git", "rev-parse", "--short", "HEAD"], cwd=REPO, capture_output=True, text=True).stdout.strip()}


def summarize(records):
    total = len(records)
    failed = [r for r in records if r["status"] != "PASS"]
    tests = sum(r.get("tests") or 0 for r in records)
    return {"suites": total, "failed": len(failed), "tests": tests}


def main():
    args = sys.argv[1:]
    only = args[args.index("--only") + 1] if "--only" in args else ""
    jobs = int(args[args.index("--jobs") + 1]) if "--jobs" in args else max(1, (os.cpu_count() or 2) // 2)
    suites = discover(only)
    if not suites:
        print("no suites found")
        return 1
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        records = list(pool.map(run_suite, suites))
    for r in records:
        extra = ""
        if r["kind"] == "c":
            extra = f"  map={r['map']}  {r.get('evidence') or ''}"
        print(f"{r['status']:4}  {r['suite']:<58} tests={r.get('tests')}{extra}")
        if r["status"] == "FAIL":
            print(r.get("tail", ""))
    s = summarize(records)
    info = toolchain()
    print(f"\n{s['suites']} suites, {s['tests']} tests, {s['failed']} failed")
    print(f"host: {info['os']} | python {info['python']} | {info['gcc']} | revision {info['git']}")
    if "--json" in args:
        Path(args[args.index("--json") + 1]).write_text(json.dumps({"toolchain": info, "summary": s, "suites": records}, indent=1) + "\n")
    return 0 if s["failed"] == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
