"""pack.toml schema (version 1) and PACK_REFERENCE checks for card distributions. Stdlib only, Python 3.11+.

A pack can be sold in the shop of the original game (F434): `message` is the clerk's line, `look` the pack of the game whose box it uses,
and `[[game_card]]` puts cards of the game in it, by number. There the weights are the odds of the best card of a pack; the other cards are
Common, so Common cards need no entry in `[[rarity]]`. duel/content/patch-js/card_patch.js has the same rules for the page.

A pack owns its price, its slot count and the weight of every rarity; a card only names the pack and the rarity in its
`[[distribution]]` entries (W04-A). A broken relationship is dropped without dropping the card (spec section 7.2 and 8),
and a pack whose eligible pool is empty cannot sell, so the buyer is never charged.
"""
import re
import sys
import tomllib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent.parent / "errors"))
import diagnostic  # noqa: E402

ID = re.compile(r"[a-z][a-z0-9_-]*[.][a-z0-9][a-z0-9._-]*")
RARITIES = ("common", "rare", "super-rare", "ultra-rare", "ultimate-rare", "secret-rare", "ghost-rare")
MAX_PRICE = 1_000_000
MAX_SLOTS = 20
MAX_WEIGHT = 10_000
MAX_MESSAGE = 120
LOOKS = 48                       # the packs of the game, whose box a pack can use
GAME_CARDS = (4007, 6957)
MAX_GAME_CARDS = 1000


def _int(v):
    return isinstance(v, int) and not isinstance(v, bool)


def validate_pack(pack):
    """Problems of a parsed pack table; empty means valid."""
    out = []
    known = {"schema", "id", "name", "price", "slots", "rarity", "message", "look", "game_card"}
    for k in pack:
        if k not in known:
            out.append(f"{k}: unknown field")
    if "schema" in pack and (not _int(pack["schema"]) or pack["schema"] != 1):
        out.append("schema: unsupported schema version")
    if not (isinstance(pack.get("id"), str) and ID.fullmatch(pack["id"])):
        out.append("id: required, in the form namespace.key")
    if not (isinstance(pack.get("name"), str) and 1 <= len(pack["name"]) <= 64):
        out.append("name: required, 1 to 64 characters")
    price = pack.get("price")
    if not _int(price) or not 0 <= price <= MAX_PRICE:
        out.append(f"price: required integer from 0 to {MAX_PRICE}")
    slots = pack.get("slots")
    if not _int(slots) or not 1 <= slots <= MAX_SLOTS:
        out.append(f"slots: required integer from 1 to {MAX_SLOTS}")
    if "message" in pack and not (isinstance(pack["message"], str) and len(pack["message"]) <= MAX_MESSAGE):
        out.append(f"message: text of at most {MAX_MESSAGE} characters")
    if "look" in pack and not (_int(pack["look"]) and 1 <= pack["look"] <= LOOKS):
        out.append(f"look: integer from 1 to {LOOKS}")
    out.extend(_game_cards(pack.get("game_card", [])))
    rar = pack.get("rarity")
    if not isinstance(rar, list) or not rar:
        out.append("rarity: at least one [[rarity]] table is required")
        return out
    seen = set()
    for i, r in enumerate(rar):
        if not isinstance(r, dict):
            out.append(f"rarity[{i}]: expected a table")
            continue
        for k in r:
            if k not in ("name", "weight"):
                out.append(f"rarity[{i}].{k}: unknown field")
        name = r.get("name")
        if name not in RARITIES:
            out.append(f"rarity[{i}].name: {name!r} is not one of {list(RARITIES)}")
        elif name in seen:
            out.append(f"rarity[{i}].name: {name!r} appears twice")
        else:
            seen.add(name)
        w = r.get("weight")
        if not _int(w) or not 1 <= w <= MAX_WEIGHT:
            out.append(f"rarity[{i}].weight: required integer from 1 to {MAX_WEIGHT}")
    return out


def _game_cards(rows):
    if not isinstance(rows, list) or len(rows) > MAX_GAME_CARDS:
        return [f"game_card: at most {MAX_GAME_CARDS} [[game_card]] tables"]
    out, seen = [], set()
    for i, r in enumerate(rows):
        if not isinstance(r, dict):
            out.append(f"game_card[{i}]: expected a table")
            continue
        for k in r:
            if k not in ("number", "rarity"):
                out.append(f"game_card[{i}].{k}: unknown field")
        n = r.get("number")
        if not _int(n) or not GAME_CARDS[0] <= n <= GAME_CARDS[1]:
            out.append(f"game_card[{i}].number: integer from {GAME_CARDS[0]} to {GAME_CARDS[1]}")
        elif n in seen:
            out.append(f"game_card[{i}].number: {n} appears twice")
        else:
            seen.add(n)
        if not isinstance(r.get("rarity"), str) or r["rarity"] not in RARITIES:
            out.append(f"game_card[{i}].rarity: not one of {list(RARITIES)}")
    return out


def validate_pack_text(text):
    try:
        table = tomllib.loads(text)
    except (ValueError, RecursionError) as e:
        return [f"not valid TOML: {e}"]
    return validate_pack(table)


def index_distributions(cards, packs):
    """cards: {card_id: card table}; packs: {pack_id: valid pack table}.

    Returns (membership, references) where membership maps pack id to a sorted list of (card id, rarity) and `references`
    lists PACK_REFERENCE problems as (card id, pack id, reason). A bad relationship is skipped; the card stays.
    The result does not depend on the order of `cards`.
    """
    membership = {pid: [] for pid in sorted(packs)}
    problems = []
    for cid in sorted(cards):
        rows = cards[cid].get("distribution", [])
        if not isinstance(rows, list):
            problems.append((cid, None, "distribution must be a list of tables"))
            continue
        for row in rows:
            if not isinstance(row, dict):
                problems.append((cid, None, "distribution entry must be a table"))
                continue
            pid, rarity = row.get("pack"), row.get("rarity")
            if not isinstance(pid, str) or pid not in packs:
                problems.append((cid, pid, "unknown pack"))
                continue
            allowed = {r["name"] for r in packs[pid]["rarity"]} | {"common"}
            if not isinstance(rarity, str) or rarity not in allowed:
                problems.append((cid, pid, f"rarity {rarity!r} is not offered by the pack"))
                continue
            membership[pid].append((cid, rarity))
    return membership, problems


def can_sell(pack, membership_for_pack):
    """A pack can sell when every rarity with weight has at least one card; otherwise nobody is charged."""
    have = {r for _, r in membership_for_pack}
    return all(r["name"] in have for r in pack["rarity"])


def reference_diagnostics(problems):
    """Turn index_distributions problems into PACK_REFERENCE diagnostics (a warning: the card stays valid)."""
    return [diagnostic.make("PACK_REFERENCE", definition=cid, file="card.toml", observed=f"pack {pid!r}: {why}",
                            expected="an existing pack that offers the rarity",
                            fix="Correct the pack or rarity in [[distribution]], or remove the entry")
            for cid, pid, why in problems]
