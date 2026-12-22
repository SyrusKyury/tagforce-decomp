"""Staged discovery of card folders (W04-E). Read-only, stdlib only, Python 3.11+.

Stages, each bounded and each independent of the order the file system lists things:
  1. LIST    walk the root, children in a fixed order, find folders that contain card.toml (a card folder is never
             searched further); links are not followed; the walk has hard limits on depth, directories and folders.
  2. CHECK   judge each folder's entries with the path rules (card_paths) before anything is opened.
  3. READ    read card.toml, validate it with the schema and build its catalog entry (fixture_entry).
The identity of a card is the `id` inside card.toml. The name of its directory, the order the directory was created in and
the letter case of the path decide nothing: the same cards under any layout give the same `cards` list. Two folders that
claim one id (after Unicode normalization and case folding) are NOT resolved here: both are reported under `claims` so the
collision rule (W04-F) can reject them without relying on scan order.
"""
import sys
import unicodedata
from pathlib import Path

HERE = Path(__file__).resolve().parent
for sub in ("paths", "schema", "errors", "fixture-card"):
    sys.path.insert(0, str(HERE.parent / sub))
import card_paths  # noqa: E402
import diagnostic  # noqa: E402
import fixture_entry  # noqa: E402

MAX_DEPTH = 4            # directory levels below the root in which a card folder may sit
MAX_DIRECTORIES = 50_000
MAX_CARD_FOLDERS = 10_000


def _order(name):
    """Fixed child order: folded text first, exact text to break ties."""
    return (unicodedata.normalize("NFC", name).casefold(), name)


def list_stage(root):
    """Stage 1. Returns (folders, ignored, truncated): card folder paths relative to root (posix text, sorted),
    (path, reason) pairs for what was skipped, and a reason text when a limit stopped the walk (else None)."""
    root = Path(root)
    folders, ignored = [], []
    truncated = None
    seen_dirs = 0
    stack = [(root, 0)]
    while stack:
        d, depth = stack.pop()
        seen_dirs += 1
        if seen_dirs > MAX_DIRECTORIES:
            truncated = f"more than {MAX_DIRECTORIES} directories"
            break
        try:
            children = sorted(d.iterdir(), key=lambda p: _order(p.name))
        except OSError as e:
            ignored.append((d.relative_to(root).as_posix() or ".", f"cannot list: {type(e).__name__}"))
            continue
        if any(c.name == "card.toml" and c.is_file() and not c.is_symlink() for c in children) and d != root:
            if len(folders) >= MAX_CARD_FOLDERS:
                truncated = f"more than {MAX_CARD_FOLDERS} card folders"
                break
            folders.append(d.relative_to(root).as_posix())
            continue
        subdirs = []
        for c in children:
            rel = c.relative_to(root).as_posix()
            if c.is_symlink():
                ignored.append((rel, "link: not followed"))
            elif c.is_dir():
                if depth + 1 > MAX_DEPTH:
                    ignored.append((rel, f"deeper than {MAX_DEPTH} levels"))
                else:
                    subdirs.append(c)
        for c in reversed(subdirs):
            stack.append((c, depth + 1))
    return sorted(folders, key=_order), sorted(ignored), truncated


def _diag(definition, file, observed):
    return diagnostic.make("CARD_SCHEMA", definition=definition, file=file, observed=observed,
                           expected="a card folder that follows the package rules", fix="Correct the folder or card.toml")


def read_stage(root, relative):
    """Stages 2 and 3 for one folder. Returns (entry, diagnostics, warnings)."""
    folder = Path(root) / relative
    try:
        entries = fixture_entry.list_folder(folder)
        sizes = {p: (folder / p).stat().st_size for p, k in entries if k == "file"}
        errors, warnings, _roles = card_paths.check_folder(entries, sizes)
        if errors:
            return None, [_diag("unknown", relative, e) for e in errors], warnings
        entry, problems = fixture_entry.catalog_entry(folder)
    except OSError as error:
        # A folder can change between discovery and the metadata or file reads.
        reason = f"Cannot read card folder ({type(error).__name__})"
        return None, [_diag("unknown", relative, reason)], []
    if entry is None:
        return None, [_diag("unknown", relative, str(p)) for p in problems], warnings
    return entry, [], warnings


def discover(root):
    """Run all stages. Returns a table with `cards` (valid entries, sorted by folded id), `rejected` ((folder, diagnostics)),
    `warnings` ((folder, text)), `claims` (folded id -> sorted folders, only ids claimed by more than one folder),
    `ignored` and `truncated`."""
    folders, ignored, truncated = list_stage(root)
    cards, rejected, warnings, by_id = [], [], [], {}
    for rel in folders:
        entry, diags, warns = read_stage(root, rel)
        warnings.extend((rel, w) for w in warns)
        if entry is None:
            rejected.append((rel, diags))
            continue
        cards.append((entry, rel))
        by_id.setdefault(card_paths.fold(entry["id"]), []).append(rel)
    cards.sort(key=lambda c: (card_paths.fold(c[0]["id"]), c[0]["id"], _order(c[1])))
    claims = {k: sorted(v, key=_order) for k, v in sorted(by_id.items()) if len(v) > 1}
    return {"cards": [{"folder": rel, "entry": entry} for entry, rel in cards], "rejected": rejected,
            "warnings": warnings, "claims": claims, "ignored": ignored, "truncated": truncated}


def main(argv):
    if len(argv) != 2:
        print("usage: scan.py ROOT", file=sys.stderr)
        return 2
    res = discover(argv[1])
    print(f"{len(res['cards'])} cards, {len(res['rejected'])} rejected, {len(res['claims'])} claimed ids, "
          f"{len(res['ignored'])} ignored" + (f", TRUNCATED: {res['truncated']}" if res["truncated"] else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
