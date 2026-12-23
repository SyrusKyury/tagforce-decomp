#!/usr/bin/env python3
"""Checks that a change leaves the matching build alone: what the original compiler reads of src/ must be the same text as before.

usage: port_guard.py [--base REF]      default origin/main; exit 0 the same, 1 something differs, 2 NOT RUN (no gcc)
       port_guard.py selftest

Code of the port in src/ is inside #ifndef __MWERKS__. This tool preprocesses every C file of src/ that changed, or that includes a header
that changed, as mwccpsp sees it (__MWERKS__ defined), at the base and now, and compares the results without line numbers and spacing.
Equal text gives equal objects, so `make verify` cannot change. It needs no disc and no original compiler. It proves nothing else: a file
that is meant to change for the matching build still needs `make MODULE=<m> verify`."""
import argparse
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FLAGS = ["gcc", "-E", "-P", "-undef", "-nostdinc", "-w", "-x", "c", "-D__MWERKS__=0x3010", "-D__mips__=1", "-D__MIPSEL__=1"]


def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True, check=True).stdout


def seen(tree, name):
    """The words the compiler gets from a file; None when the file is not there."""
    source = tree / name
    if not source.is_file():
        return None
    r = subprocess.run([*FLAGS, "-I", str(tree / "include"), "-I", str(source.parent), str(source)], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(f"{name} cannot be preprocessed:\n{r.stderr[:1500]}")
    return re.findall(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|\w+|[^\w\s]', r.stdout)


def affected(tree, changed):
    """The C files of src/ that are changed or include something that is, directly or through other headers."""
    headers = {p for p in changed if p.endswith((".h", ".inc"))}
    files = {p for p in changed if p.startswith("src/") and p.endswith(".c")}
    if headers:
        includes = {}
        for path in [*(tree / "src").rglob("*.[ch]"), *(tree / "include").rglob("*.h")]:
            includes[str(path.relative_to(tree))] = {Path(n).name for n in re.findall(r'^\s*#\s*include\s*[<"]([^>"]+)', path.read_text(encoding="utf-8", errors="replace"), re.M)}
        names, before = {Path(h).name for h in headers}, None
        while names != before:            # headers that include a changed header count as changed
            before = set(names)
            names |= {Path(p).name for p, used in includes.items() if p.endswith(".h") and used & names}
        files |= {p for p, used in includes.items() if p.endswith(".c") and used & names}
    return sorted(files)


def compare(old, new, changed):
    """The files whose text differs for the original compiler, with the first difference."""
    result = []
    for name in affected(new, changed):
        a, b = seen(old, name), seen(new, name)
        if a is None or b is None:
            result.append(f"{name}: {'new' if a is None else 'removed'} file")
        elif a != b:
            i = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
            result.append(f"{name}: was  {' '.join(a[max(0, i - 6):i + 8])}\n    {' ' * len(name)}now  {' '.join(b[max(0, i - 6):i + 8])}")
    return result


def selftest():
    guarded = "int f(int a)\n{\n#ifndef __MWERKS__\n    host();\n#endif\n    return a;\n}\n"
    with tempfile.TemporaryDirectory() as tmp:
        old, new = Path(tmp) / "old", Path(tmp) / "new"
        for tree in (old, new):
            (tree / "src/m").mkdir(parents=True)
            (tree / "include").mkdir()
            (tree / "include/a.h").write_text('#include "b.h"\n')
            (tree / "include/b.h").write_text("int f(int a);\n")
            (tree / "src/m/x.c").write_text('#include "a.h"\nint f(int a) { return a; }\n')
        x, b = new / "src/m/x.c", new / "include/b.h"
        x.write_text('#include "a.h"\n\n' + guarded)
        assert compare(old, new, ["src/m/x.c"]) == []
        x.write_text('#include "a.h"\n' + guarded.replace("#ifndef", "#ifdef"))
        assert "host" in compare(old, new, ["src/m/x.c"])[0]
        x.write_text('#include "a.h"\nint f(int a) { return a; }\n')
        b.write_text("int f(int b);\n")
        assert len(compare(old, new, ["include/b.h"])) == 1       # through a.h
        b.write_text("int f(int a);\n#ifndef __MWERKS__\nvoid host(void);\n#endif\n")
        assert compare(old, new, ["include/b.h"]) == []
        (new / "src/m/y.c").write_text("int y;\n")
        assert compare(old, new, ["src/m/y.c"]) == ["src/m/y.c: new file"]
    print("selftest ok")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", nargs="?", choices=["selftest"])
    parser.add_argument("--base", default="origin/main")
    a = parser.parse_args()
    if not shutil.which("gcc"):
        print("NOT RUN: needs gcc")
        return 2
    if a.command:
        return selftest()
    base = git("merge-base", a.base, "HEAD").strip()
    changed = [p for p in git("diff", "--name-only", "--no-renames", base).splitlines() if p.startswith(("src/", "include/"))]
    with tempfile.TemporaryDirectory() as tmp:
        archive = subprocess.run(["git", "archive", base, "src", "include"], cwd=ROOT, capture_output=True, check=True).stdout
        subprocess.run(["tar", "-x", "-C", tmp], input=archive, check=True)
        differences = compare(Path(tmp), ROOT, changed)
        count = len(affected(ROOT, changed))
    if differences:
        print("the original compiler reads another text in:\n" + "\n".join(differences))
        return 1
    print(f"{count} files of src/ compared: the original compiler reads the same text as at {base[:7]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
