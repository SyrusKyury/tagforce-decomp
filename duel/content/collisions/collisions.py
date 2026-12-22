"""CARD_COLLISION and CARD_DEPENDENCY decisions (W04-F). Pure functions, stdlib only, Python 3.11+.

Rules (CONTENT-PACKAGE-SPECIFICATION.md, errors.json):
  Collision   Two definitions claim one id after Unicode normalization and case folding. An imported original (an id in
              `originals`) is preserved and every custom definition that collides with it is quarantined. Customs that collide
              only with each other are ALL quarantined: neither is "first". The result never depends on the order of the input.
  Dependency  A card may require other definitions. A requirement that does not exist, a cycle of requirements, or a
              requirement on an excluded card excludes the card from normal duels, with one diagnostic per card. Excluded
              cards stay visible to the inspector (they are returned, not dropped).
The inputs are plain data: `cards` is a list of {"folder": text, "entry": table with "id"} as the scan stage returns, and
`requires` maps a definition id to the ids it needs. How a card declares a requirement is the job of later parts; this module
only decides what happens once the graph is known.
"""
import sys
import unicodedata
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "errors"))
import diagnostic  # noqa: E402


def fold(text):
    return unicodedata.normalize("NFC", text).casefold()


def _collision(definition, folder, observed):
    return diagnostic.make("CARD_COLLISION", definition=definition, file=folder, observed=observed,
                           expected="one definition per id, ignoring case and normalization",
                           fix="Rename the id of the custom card or remove the duplicate folder")


def _dependency(definition, observed):
    return diagnostic.make("CARD_DEPENDENCY", definition=definition, file="card.toml", observed=observed,
                           expected="every required definition exists, is valid and is not part of a cycle",
                           fix="Add or fix the required definition, or remove the requirement")


def resolve_collisions(cards, originals=()):
    """Return (kept, quarantined, diagnostics). `kept` keeps the input items; `quarantined` is a list of the removed items.
    All three are sorted by (folded id, id, folder), so the order of `cards` does not matter."""
    original_keys = {fold(i) for i in originals}
    groups = {}
    for item in cards:
        groups.setdefault(fold(item["entry"]["id"]), []).append(item)
    kept, quarantined, diags = [], [], []
    for key in sorted(groups):
        items = sorted(groups[key], key=lambda c: (c["entry"]["id"], c["folder"]))
        is_original = key in original_keys
        if len(items) == 1 and not is_original:
            kept.append(items[0])
            continue
        for item in items:
            quarantined.append(item)
            others = sorted(f"{c['folder']}" for c in items if c is not item)
            if is_original:
                observed = f"id {item['entry']['id']!r} is reserved by an imported original"
            else:
                observed = f"id {item['entry']['id']!r} is also claimed by {', '.join(others)}"
            diags.append(_collision(item["entry"]["id"], item["folder"], observed))
    order = lambda c: (fold(c["entry"]["id"]), c["entry"]["id"], c["folder"])  # noqa: E731
    return sorted(kept, key=order), sorted(quarantined, key=order), diagnostic.dedupe(diags)


def _cycles(nodes, edges):
    """Strongly connected components with a cycle (size > 1 or a self loop), as sorted lists, found iteratively and in
    sorted order so the result is deterministic."""
    index, low, on, stack, out = {}, {}, set(), [], []
    counter = 0
    for root in sorted(nodes):
        if root in index:
            continue
        work = [(root, iter(sorted(edges.get(root, ()))))]
        index[root] = low[root] = counter
        counter += 1
        stack.append(root)
        on.add(root)
        while work:
            node, it = work[-1]
            advanced = False
            for nxt in it:
                if nxt not in nodes:
                    continue
                if nxt not in index:
                    index[nxt] = low[nxt] = counter
                    counter += 1
                    stack.append(nxt)
                    on.add(nxt)
                    work.append((nxt, iter(sorted(edges.get(nxt, ())))))
                    advanced = True
                    break
                if nxt in on:
                    low[node] = min(low[node], index[nxt])
            if advanced:
                continue
            work.pop()
            if work:
                parent = work[-1][0]
                low[parent] = min(low[parent], low[node])
            if low[node] == index[node]:
                comp = []
                while True:
                    w = stack.pop()
                    on.discard(w)
                    comp.append(w)
                    if w == node:
                        break
                if len(comp) > 1 or node in edges.get(node, ()):
                    out.append(sorted(comp))
    return sorted(out)


def check_dependencies(valid_ids, requires, originals=()):
    """`valid_ids`: ids of definitions that passed every earlier check; `requires`: {id: [required ids]}.
    Returns (excluded, diagnostics): `excluded` is a sorted list of ids that must stay out of normal duels."""
    present = set(valid_ids) | set(originals)
    excluded, reasons = set(), {}

    def exclude(i, why):
        excluded.add(i)
        reasons.setdefault(i, why)

    nodes = set(valid_ids)
    for i in sorted(nodes):
        for r in sorted(requires.get(i, ())):
            if r not in present:
                exclude(i, f"requires {r!r}, which does not exist")
    edges = {i: [r for r in requires.get(i, ()) if r in nodes] for i in nodes}
    for comp in _cycles(nodes, edges):
        # A strongly connected component is a set, not a traversal.
        reason = "Requirement cycle members: " + ", ".join(comp)
        for i in comp:
            exclude(i, reason)
    changed = True
    while changed:
        changed = False
        for i in sorted(nodes - excluded):
            for r in sorted(requires.get(i, ())):
                if r in excluded:
                    exclude(i, f"requires {r!r}, which is excluded")
                    changed = True
    diags = [_dependency(i, reasons[i]) for i in sorted(excluded)]
    return sorted(excluded), diags
