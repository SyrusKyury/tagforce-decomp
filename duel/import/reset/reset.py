"""Reset of an edited imported card and reimport without losing unrelated edits (W13-J). Stdlib only, Python 3.11+.

The importer keeps, OUTSIDE the cards directory (so discovery never sees it), a store with:
  index.json            per card folder: the external id and the SHA-256 of the generated card.toml (its "original");
  originals/<folder>/   the generated card.toml bytes, the source of a reset;
  backups/<folder>/N/   a verified copy of the whole folder taken before anything is changed (N = 0001, 0002 ...).
The game must work with the index lost (the cards directory is the truth for play); the index only enables reset and merge.

status       pristine / edited / missing / untracked for every card folder, from the recorded hash.
plan_reset   the preview: which files are restored, removed (everything the player added) and which fields of card.toml change.
reset        backs the folder up (and verifies the copy), restores the original card.toml and removes the extra files; the backup
             holds every edit. A store whose original does not match its recorded hash refuses to reset.
reimport     takes the newly generated card.toml of each card and applies it per card:
               not seen before          added;
               pristine                 replaced when the new text differs;
               edited                   three-way merge per top-level field (base = recorded original, ours = the folder, theirs =
                                        the new text): a field only one side changed takes that change, a field both changed
                                        differently keeps the player's value and is listed as a conflict; the folder is backed up first;
               missing folder           NOT recreated (a deliberate removal); reported, `reset` brings it back;
               untracked or unreadable  never touched, reported.
             Files other than card.toml (scripts, artwork, clips) are never touched by a reimport.
Nothing is overwritten silently: every change to an edited folder has a backup first.
"""
import hashlib
import json
import os
import shutil
import sys
import tomllib
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str((HERE / "../normal").resolve()))
import normal  # noqa: E402

INDEX = "index.json"
VERSION = 1
MISSING = object()


class ResetError(Exception):
    """The request was refused; the cards directory was not changed by it."""


def sha(data):
    return hashlib.sha256(data).hexdigest()


# ---- card.toml writing for any schema table ----

def dump_toml(table):
    """Text for a card table: scalars and string lists first, then [[array of tables]]; nothing else is accepted."""
    head, tail = [], []
    for key, value in table.items():
        if isinstance(value, list) and value and all(isinstance(v, dict) for v in value):
            for row in value:
                tail.append(f"\n[[{key}]]")
                tail.extend(f"{k} = {normal.toml_value(v)}" for k, v in row.items())
        else:
            head.append(f"{key} = {normal.toml_value(value)}")
    return "\n".join(head + tail) + "\n"


def merge3(base, ours, theirs):
    """Per top-level field three-way merge. Returns (merged table, sorted conflict field names)."""
    keys = list(ours) + [k for k in theirs if k not in ours] + [k for k in base if k not in ours and k not in theirs]
    merged, conflicts = {}, []
    for k in keys:
        b, o, t = base.get(k, MISSING), ours.get(k, MISSING), theirs.get(k, MISSING)
        if o == t:
            val = o
        elif o == b:
            val = t
        elif t == b:
            val = o
        else:
            val = o
            conflicts.append(k)
        if val is not MISSING:
            merged[k] = val
    return merged, sorted(conflicts)


# ---- the store ----

def _load_index(store):
    p = Path(store) / INDEX
    if not p.exists():
        return {"version": VERSION, "cards": {}}
    try:
        data = json.loads(p.read_text(encoding="utf-8"))
    except (OSError, ValueError) as error:
        raise ResetError(f"index.json cannot be read: {error}") from error
    if not isinstance(data, dict) or data.get("version") != VERSION or not isinstance(data.get("cards"), dict):
        raise ResetError("index.json has an unknown layout")
    return data


def _save_index(store, index):
    store = Path(store)
    store.mkdir(parents=True, exist_ok=True)
    text = json.dumps(index, sort_keys=True, separators=(",", ":")) + "\n"
    tmp = store / f".{INDEX}.tmp"
    tmp.write_text(text, encoding="utf-8", newline="\n")
    os.replace(tmp, store / INDEX)


def _atomic_write(path, data):
    path = Path(path)
    tmp = path.parent / f".reset-tmp-{os.getpid()}-{path.name}"
    try:
        tmp.write_bytes(data)
        os.replace(tmp, path)
    except BaseException:
        try:
            tmp.unlink()
        except OSError:
            pass
        raise


def _record(store, index, folder, external_id, text):
    data = text.encode("utf-8")
    d = Path(store) / "originals" / folder
    d.mkdir(parents=True, exist_ok=True)
    _atomic_write(d / "card.toml", data)
    index["cards"][folder] = {"external_id": external_id, "sha256": sha(data)}


def record_originals(store, cards_root, folders, external_ids):
    """Record the generated card.toml of folders that were just WRITTEN by the importer and still hold exactly those bytes.
    `folders` maps folder name to text, `external_ids` folder name to external id. Returns the sorted names recorded."""
    index = _load_index(store)
    done = []
    for name in sorted(folders):
        current = Path(cards_root) / name / "card.toml"
        if current.is_file() and current.read_bytes() == folders[name].encode("utf-8"):
            _record(store, index, name, external_ids[name], folders[name])
            done.append(name)
    _save_index(store, index)
    return done


def status(store, cards_root):
    index = _load_index(store)
    out = {}
    root = Path(cards_root)
    for name, entry in sorted(index["cards"].items()):
        card = root / name / "card.toml"
        if not card.is_file():
            out[name] = "missing"
        else:
            out[name] = "pristine" if sha(card.read_bytes()) == entry["sha256"] else "edited"
    for p in sorted(root.iterdir()) if root.is_dir() else []:
        if p.is_dir() and p.name not in out and (p / "card.toml").is_file():
            out[p.name] = "untracked"
    return dict(sorted(out.items()))


def _folder_files(folder):
    folder = Path(folder)
    return sorted(p for p in folder.rglob("*") if p.is_file() and not p.is_symlink())


def backup(store, cards_root, folder):
    """A verified copy of the whole folder. Returns the backup directory."""
    src = Path(cards_root) / folder
    if not src.is_dir():
        raise ResetError(f"{folder}: no such card folder")
    base = Path(store) / "backups" / folder
    base.mkdir(parents=True, exist_ok=True)
    n = 1 + max([int(p.name) for p in base.iterdir() if p.name.isdigit()] or [0])
    dest = base / f"{n:04d}"
    shutil.copytree(src, dest, symlinks=False)
    for p in _folder_files(src):
        rel = p.relative_to(src)
        if not (dest / rel).is_file() or (dest / rel).read_bytes() != p.read_bytes():
            shutil.rmtree(dest, ignore_errors=True)
            raise ResetError(f"{folder}: backup of {rel.as_posix()} does not match")
    return dest


def _original(store, index, folder):
    entry = index["cards"].get(folder)
    if entry is None:
        raise ResetError(f"{folder}: no recorded original (not imported, or the index was lost)")
    p = Path(store) / "originals" / folder / "card.toml"
    if not p.is_file() or sha(p.read_bytes()) != entry["sha256"]:
        raise ResetError(f"{folder}: the stored original is missing or damaged")
    return p.read_bytes()


def plan_reset(store, cards_root, folder):
    """The preview of a reset: [{"file", "action", "fields"?}] with action restore, remove or keep."""
    index = _load_index(store)
    original = _original(store, index, folder)
    src = Path(cards_root) / folder
    plan = []
    if not src.is_dir():
        return [{"file": "card.toml", "action": "restore", "fields": []}]
    for p in _folder_files(src):
        rel = p.relative_to(src).as_posix()
        if rel == "card.toml":
            if p.read_bytes() == original:
                plan.append({"file": rel, "action": "keep", "fields": []})
            else:
                try:
                    ours = tomllib.loads(p.read_text(encoding="utf-8"))
                except (ValueError, UnicodeDecodeError):
                    ours = {}
                theirs = tomllib.loads(original.decode("utf-8"))
                fields = sorted(k for k in set(ours) | set(theirs) if ours.get(k, MISSING) != theirs.get(k, MISSING))
                plan.append({"file": rel, "action": "restore", "fields": fields})
        else:
            plan.append({"file": rel, "action": "remove", "fields": []})
    if not (src / "card.toml").is_file():
        plan.append({"file": "card.toml", "action": "restore", "fields": []})
    return sorted(plan, key=lambda e: e["file"])


def reset(store, cards_root, folder, fault=None):
    """Restore the original. Returns {"backup": path or None, "plan": the plan applied}."""
    index = _load_index(store)
    original = _original(store, index, folder)
    plan = plan_reset(store, cards_root, folder)
    src = Path(cards_root) / folder
    dest = None
    if src.is_dir() and any(e["action"] != "keep" for e in plan):
        dest = backup(store, cards_root, folder)
    if fault:
        fault("backed_up")
    src.mkdir(parents=True, exist_ok=True)
    _atomic_write(src / "card.toml", original)
    if fault:
        fault("restored")
    for e in plan:
        if e["action"] == "remove":
            (src / e["file"]).unlink()
    for p in sorted(src.rglob("*"), reverse=True):      # directories the player made and that are now empty
        if p.is_dir():
            try:
                p.rmdir()
            except OSError:
                pass
    return {"backup": dest, "plan": plan}


def reimport(store, cards_root, new_folders, external_ids):
    """Apply newly generated card.toml texts. Returns {folder: {"result": ..., "conflicts": [fields]}}."""
    index = _load_index(store)
    report = {}
    root = Path(cards_root)
    for name in sorted(new_folders):
        text = new_folders[name]
        data = text.encode("utf-8")
        card = root / name / "card.toml"
        entry = index["cards"].get(name)
        if entry is None:
            if card.exists():
                report[name] = {"result": "untracked", "conflicts": []}
                continue
            card.parent.mkdir(parents=True, exist_ok=True)
            _atomic_write(card, data)
            _record(store, index, name, external_ids[name], text)
            report[name] = {"result": "added", "conflicts": []}
            continue
        if not card.is_file():
            report[name] = {"result": "missing", "conflicts": []}
            continue
        current = card.read_bytes()
        if sha(current) == entry["sha256"]:
            if data == current:
                report[name] = {"result": "unchanged", "conflicts": []}
            else:
                _atomic_write(card, data)
                _record(store, index, name, external_ids[name], text)
                report[name] = {"result": "updated", "conflicts": []}
            continue
        try:
            ours = tomllib.loads(current.decode("utf-8"))
            base = tomllib.loads(_original(store, index, name).decode("utf-8"))
            theirs = tomllib.loads(text)
        except (ValueError, UnicodeDecodeError, ResetError):
            report[name] = {"result": "unreadable", "conflicts": []}
            continue
        if sha(data) == entry["sha256"]:
            report[name] = {"result": "kept-edited", "conflicts": []}      # nothing new upstream
            continue
        merged, conflicts = merge3(base, ours, theirs)
        merged_text = dump_toml(merged)
        backup(store, cards_root, name)
        _atomic_write(card, merged_text.encode("utf-8"))
        _record(store, index, name, external_ids[name], text)
        report[name] = {"result": "conflict" if conflicts else "merged", "conflicts": conflicts}
    _save_index(store, index)
    return report
