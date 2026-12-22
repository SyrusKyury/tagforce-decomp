"""Builds the catalog entry of a card folder from its listing and card.toml, to be compared with the expected entry.

Only the pieces already specified are used: the folder rules (W04-C) and the schema (W04-A). Reading the Lua scripts is
out of scope here; an effect is known by the stem of its file name. Stdlib only, Python 3.11+.
"""
import sys
import tomllib
from pathlib import Path

HERE = Path(__file__).parent
for sub in ("schema", "paths"):
    sys.path.insert(0, str(HERE.parent / sub))
import card_paths  # noqa: E402
import card_schema  # noqa: E402


def list_folder(folder):
    """(relative path, kind) for every entry of a card folder, links reported as links, sorted for determinism."""
    folder = Path(folder)
    out = []
    for p in sorted(folder.rglob("*")):
        kind = "link" if p.is_symlink() else "dir" if p.is_dir() else "file"
        out.append((p.relative_to(folder).as_posix(), kind))
    return out


def catalog_entry(folder):
    """Return (entry, errors). `entry` is None when the folder or the card is invalid."""
    folder = Path(folder)
    entries = list_folder(folder)
    sizes = {p: (folder / p).stat().st_size for p, k in entries if k == "file"}
    errors, _warnings, roles = card_paths.check_folder(entries, sizes)
    if errors:
        return None, errors
    try:
        card = tomllib.loads((folder / "card.toml").read_text(encoding="utf-8"))
    except UnicodeDecodeError:
        return None, ["card.toml contains invalid UTF-8"]
    except (ValueError, RecursionError) as error:
        # tomllib may also hit Python's integer digit or nesting limits.
        return None, [f"Cannot parse card.toml ({type(error).__name__})"]
    problems = card_schema.validate(card)
    if problems:
        return None, problems
    entry = {k: card[k] for k in ("id", "name", "description", "type", "race", "attribute", "level", "atk", "def",
                                  "abilities", "archetypes") if k in card}
    entry["distribution"] = card.get("distribution", [])
    entry["effects"] = sorted(k for r, k in roles.values() if r == "effect-script")
    entry["summons"] = sorted(k for r, k in roles.values() if r == "summon-script")
    entry["has_ai"] = any(r == "ai" for r, _ in roles.values())
    return entry, []
