#!/usr/bin/env python3
"""Rebuild the original layout of the knowledge archive from MAP.csv. usage: restore.py OUTPUT_DIRECTORY

Every file is checked against its SHA-256. A repository file that changed since the import is taken from the git history.
Exit 0 when every file except the excluded ones was rebuilt. Stdlib and git only.
"""
import csv
import hashlib
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parent.parent


def git(*args):
    """Run a read-only git command in the repository and return its output, or None when it fails."""
    done = subprocess.run(["git", *args], cwd=REPO, capture_output=True)
    return None if done.returncode else done.stdout


def matches(data, digest):
    return data is not None and hashlib.sha256(data).hexdigest() == digest


def from_history(path, digest):
    """Find the version of a repository file that has this digest."""
    for commit in (git("log", "--format=%H", "--", path) or b"").decode().split():
        data = git("show", f"{commit}:{path}")
        if matches(data, digest):
            return data
    return None


def content(row):
    """Return the bytes of one archive file, or None."""
    where, location, digest = row["where"], row["location"], row["sha256"]
    if where == "empty":
        return b""
    if where == "history":
        data = git("show", location.removeprefix("git show "))
        return data if matches(data, digest) else None
    path = REPO / location
    data = path.read_bytes() if path.is_file() else None
    return data if matches(data, digest) else from_history(location, digest)


def main():
    if len(sys.argv) != 2:
        print(__doc__, file=sys.stderr)
        return 2
    out = Path(sys.argv[1]).resolve()
    if out.exists() and any(out.iterdir()):
        print(f"{out} is not empty", file=sys.stderr)
        return 2
    written = excluded = missing = 0
    with open(HERE / "MAP.csv", encoding="utf-8", newline="") as table:
        for row in csv.DictReader(table):
            if row["where"] == "excluded":
                excluded += 1
                continue
            data = content(row)
            target = (out / row["archive_path"]).resolve()
            if data is None or out not in target.parents:
                missing += 1
                print(f"cannot rebuild {row['archive_path']}", file=sys.stderr)
                continue
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
            written += 1
    print(f"{written} files rebuilt, {excluded} excluded, {missing} missing")
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
