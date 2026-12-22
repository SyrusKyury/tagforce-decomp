#!/usr/bin/env python3
"""Acceptance report generator: turns a matrix run (duel/release/linux/matrix.py --json) into a Markdown report.

usage: report.py --matrix FILE.json [--out FILE.md] [--slice TRANSCRIPT.txt]
Inputs: the matrix JSON (toolchain, revision, per-suite results), docs/duel-engine/SUBTASKS.csv (which part claims which scenario,
its status and its scope directory) and the scenario table of docs/duel-engine/TF1-Duel-Engine-Specification.md (T01..T26).
For every scenario the report states one coverage class, never "passed":
  NO PART        no part lists the scenario
  NOT STARTED    parts list it but none is ACCEPTED
  PARTIAL        some listing parts are ACCEPTED, some are not
  PARTS ACCEPTED every listing part is ACCEPTED and its suite passed in the matrix run
  SUITE FAILED   an accepted listing part has a failing suite
An accepted part whose scope has no suite in the run (a decision record, a document) cannot fail one: it is counted in the class
and named in the Parts column as "no suite" so the gap is visible instead of hidden.
A scenario is an end-to-end observation; its parts being accepted is a necessary condition, not proof. The report says so, lists
the evidence lines the suites printed (so a missing sanitizer or second compiler is visible) and what was not run.
The text is a function of the inputs: no timestamp, no host path. Stdlib only, Python 3.11+.
"""
import csv
import json
import re
import sys
from collections import Counter, OrderedDict
from pathlib import Path

REPO = next(p for p in Path(__file__).resolve().parents if (p / "docs" / "duel-engine").is_dir())
SPEC = REPO / "docs" / "duel-engine" / "TF1-Duel-Engine-Specification.md"
SUBTASKS = REPO / "docs" / "duel-engine" / "SUBTASKS.csv"


def load_scenarios(text):
    """OrderedDict id -> (setup, observation) from the spec's table rows `| T01 | setup | observation |`."""
    out = OrderedDict()
    for line in text.splitlines():
        m = re.match(r"^\|\s*(T\d{2})\s*\|(.*)\|(.*)\|\s*$", line)
        if m:
            out[m.group(1)] = (m.group(2).strip(), m.group(3).strip())
    return out


def load_parts(path):
    with open(path, newline="", encoding="utf-8") as fh:
        return list(csv.DictReader(fh))


def suite_status(matrix, scope):
    """'PASS', 'FAIL' or None when no suite ran for the scope directory."""
    for s in matrix["suites"]:
        if s["suite"] == scope:
            return s["status"]
    return None


def classify(scenario, parts, matrix):
    """(class, [part ids], [ids of accepted parts with no suite in the run]) for one scenario."""
    mine = [p for p in parts if scenario in p["tests"].split()]
    ids = [p["id"] for p in mine]
    if not mine:
        return "NO PART", ids, []
    accepted = [p for p in mine if p["status"] == "ACCEPTED"]
    if not accepted:
        return "NOT STARTED", ids, []
    nosuite = [p["id"] for p in accepted if suite_status(matrix, p["scope"]) is None]
    if any(suite_status(matrix, p["scope"]) == "FAIL" for p in accepted):
        return "SUITE FAILED", ids, nosuite
    if len(accepted) == len(mine):
        return "PARTS ACCEPTED", ids, nosuite
    return "PARTIAL", ids, nosuite


def slice_hash(transcript):
    m = re.search(r"^state_hash ([0-9a-f]{64})$", transcript, re.M)
    return m.group(1) if m else None


def render(matrix, parts, scenarios, transcript=None):
    tc = matrix["toolchain"]
    summary = matrix["summary"]
    lines = ["# Acceptance report", ""]
    lines += [f"- Revision: `{tc['git']}`", f"- Host: {tc['os']}", f"- Python: {tc['python']}", f"- C compiler: {tc['gcc']}",
              f"- Suites run: {summary['suites']}, tests: {summary['tests']}, failed: {summary['failed']}"]
    counts = Counter(p["status"] for p in parts)
    lines.append("- Parts: " + ", ".join(f"{k} {v}" for k, v in sorted(counts.items())) + f" (total {len(parts)})")
    if transcript is not None:
        h = slice_hash(transcript)
        lines.append(f"- Card-engine slice state hash: `{h}`" if h else "- Card-engine slice: no state hash in the transcript")
    lines += ["", "## Evidence the suites printed", ""]
    ev = Counter(s.get("evidence") for s in matrix["suites"] if s["kind"] == "c")
    for text, n in sorted(ev.items(), key=lambda kv: str(kv[0])):
        lines.append(f"- {n} C suites: {text or 'no build line'}")
    py = sum(1 for s in matrix["suites"] if s["kind"] == "py")
    lines.append(f"- {py} Python suites: unittest only")
    lines += ["", "## Scenarios", "",
              "A class below says which parts exist and passed their suites. It does not say the end-to-end scenario passed.", "",
              "| Scenario | Class | Parts | Observation required |", "|---|---|---|---|"]
    classes = Counter()
    for sid, (_setup, obs) in scenarios.items():
        cls, ids, nosuite = classify(sid, parts, matrix)
        classes[cls] += 1
        shown = ", ".join(ids[:6]) + (f" (+{len(ids) - 6})" if len(ids) > 6 else "")
        if nosuite:
            shown += f" [no suite: {len(nosuite)}]"
        lines.append(f"| {sid} | {cls} | {shown or '-'} | {obs.replace('|', '/')} |")
    lines += ["", "Scenario classes: " + ", ".join(f"{k} {v}" for k, v in sorted(classes.items())), ""]
    failed = [s for s in matrix["suites"] if s["status"] != "PASS"]
    lines += ["## Failing suites", ""]
    lines += [f"- {s['suite']}" for s in failed] or ["- none"]
    lines += ["", "## Not run", "",
              "- Sanitizers and a second compiler, unless the evidence lines above say otherwise.",
              "- Windows and macOS hosts (scenario T24 needs all three platforms).",
              "- Game data of any kind: every suite uses synthetic fixtures; integrated game support is reported separately.",
              "- An independent review of any part.", ""]
    return "\n".join(lines)


def main():
    args = sys.argv[1:]
    if "--matrix" not in args:
        print(__doc__)
        return 2
    matrix = json.loads(Path(args[args.index("--matrix") + 1]).read_text())
    transcript = Path(args[args.index("--slice") + 1]).read_text() if "--slice" in args else None
    text = render(matrix, load_parts(SUBTASKS), load_scenarios(SPEC.read_text(encoding="utf-8")), transcript)
    if "--out" in args:
        Path(args[args.index("--out") + 1]).write_text(text, encoding="utf-8")
    else:
        sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
