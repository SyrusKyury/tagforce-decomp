"""Path rules for one card folder (CONTENT-PACKAGE-SPECIFICATION.md). Stdlib only, no filesystem access.

The caller lists the folder as (relative path, kind) with kind "file", "dir" or "link"; the rules run on that list and
nothing is opened. A path is judged by its text first (traversal, absolute, backslash, control characters), then by its
name, and duplicates are found after Unicode normalization and case folding, before any file is read.
"""
import re
import unicodedata

MAX_PATH_BYTES = 240          # UTF-8 bytes of a whole relative path
MAX_COMPONENT_BYTES = 100
MAX_DEPTH = 3                 # components below the card folder
MAX_ENTRIES = 64
MAX_FILE_BYTES = 8 * 1024 * 1024
MAX_FOLDER_BYTES = 64 * 1024 * 1024

KEY = r"[a-z][a-z0-9-]*"
FILE_RULES = [
    (re.compile(r"^card\.toml$"), "card"),
    (re.compile(r"^artwork\.[a-z0-9]{1,8}$"), "artwork"),
    (re.compile(r"^summon\.[a-z0-9]{1,8}$"), "summon-clip"),
    (re.compile(r"^attack\.[a-z0-9]{1,8}$"), "attack-clip"),
    (re.compile(rf"^summon-({KEY})\.lua$"), "summon-script"),
    (re.compile(rf"^effect-({KEY})\.lua$"), "effect-script"),
    (re.compile(r"^ai\.lua$"), "ai"),
]


def path_problem(path):
    """Return a reason the path text is unacceptable, or None."""
    if not isinstance(path, str) or not path:
        return "empty path"
    if "\\" in path:
        return "backslash in path"
    if any(ord(c) < 0x20 or ord(c) == 0x7F for c in path):
        return "control character in path"
    if path.startswith("/") or re.match(r"^[A-Za-z]:", path):
        return "absolute path"
    if unicodedata.normalize("NFC", path) != path:
        return "path is not in NFC"
    parts = path.split("/")
    if any(p in ("", ".", "..") for p in parts):
        return "empty, '.' or '..' component"
    if len(parts) > MAX_DEPTH:
        return f"deeper than {MAX_DEPTH} components"
    if len(path.encode("utf-8")) > MAX_PATH_BYTES or any(len(p.encode("utf-8")) > MAX_COMPONENT_BYTES for p in parts):
        return "path or component too long"
    return None


def classify(name):
    """Role of a top-level file name, or None when it is not one of the defined names."""
    for rx, role in FILE_RULES:
        m = rx.match(name)
        if m:
            return role, (m.group(1) if m.groups() else None)
    return None


def fold(path):
    return unicodedata.normalize("NFC", path).casefold()


def check_folder(entries, sizes=None):
    """entries: list of (path, kind). Returns (errors, warnings, roles) where roles maps path to its role.

    Errors reject the folder (traversal, a link, a collision after folding, a missing card.toml, ambiguous script keys,
    limits). Warnings are unknown files and ambiguous media (more than one artwork or clip: none of them is used), which are
    kept out of the definition but do not fail it.
    """
    errors, warnings, roles = [], [], {}
    sizes = sizes or {}
    if len(entries) > MAX_ENTRIES:
        errors.append(f"more than {MAX_ENTRIES} entries")
    seen = {}
    total = 0
    for path, kind in entries:
        why = path_problem(path)
        if why:
            errors.append(f"{path!r}: {why}")
            continue
        if kind == "link":
            errors.append(f"{path}: links are not followed")
            continue
        key = fold(path)
        if key in seen:
            errors.append(f"{path}: collides with {seen[key]} after case folding")
            continue
        seen[key] = path
        if kind == "dir":
            warnings.append(f"{path}: subfolders are not part of a card definition")
            continue
        size = sizes.get(path, 0)
        total += size
        if size > MAX_FILE_BYTES:
            errors.append(f"{path}: {size} bytes is above {MAX_FILE_BYTES}")
        if "/" in path:
            warnings.append(f"{path}: unknown file")
            continue
        role = classify(path)
        if role is None:
            warnings.append(f"{path}: unknown file")
        else:
            roles[path] = role
    if total > MAX_FOLDER_BYTES:
        errors.append(f"folder is {total} bytes, above {MAX_FOLDER_BYTES}")
    if not any(r[0] == "card" for r in roles.values()):
        errors.append("card.toml is missing")
    for kind in ("effect-script", "summon-script"):
        keys = {}
        for p, (role, k) in roles.items():
            if role == kind:
                keys.setdefault(k, []).append(p)
        for k, paths in keys.items():
            if len(paths) > 1:
                errors.append(f"ambiguous {kind} key {k!r}: {sorted(paths)}")
    for role in ("artwork", "summon-clip", "attack-clip"):
        paths = sorted(p for p, r in roles.items() if r[0] == role)
        if len(paths) > 1:   # contract C04: ambiguous media is dropped, the gameplay of the card is kept
            warnings.append(f"more than one {role}: {paths}; none is used")
            for p in paths:
                del roles[p]
    return errors, warnings, roles
