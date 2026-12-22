"""Content recovery after a broken install (W04-L). Stdlib only, Python 3.11+.

One call turns a content root into the active catalog while keeping the promise "a damaged neighbor cannot remove a valid card":
  1. scan the root (scan.discover): valid entries, rejected folders with their diagnostics, claimed ids;
  2. quarantine id collisions (collisions.resolve_collisions) and exclude cards with missing or cyclic requirements
     (collisions.check_dependencies), both without relying on scan order; quarantined and excluded cards stay in the catalog body
     under their own lists so the inspector can show them;
  3. RETAIN: a folder that is rejected now but held a card in the previous catalog keeps that card with its previous entry,
     flagged `retained`, and gets one warning. A half-copied install therefore does not erase the card the player had;
  4. publish the new body atomically (atomic.publish); the active catalog is replaced only after read-back and validation.
Nothing is published, and the active catalog is left exactly as it was, when the root cannot be read, when the walk hit a limit
(`truncated`), when the root holds no card folder at all while the active catalog has cards (unless `allow_empty` is set: an
unmounted or emptied directory must not wipe the catalog), or when the publish itself fails or is interrupted.
The report lists every diagnostic redacted and de-duplicated (dedupe.redact.publish), so the warnings are visible and
private state never reaches the message. The result does not depend on the order the file system lists folders.

report = {"status", "published", "active_source", "counts", "diagnostics", "notes"}
status: OK | NO_ROOT | TRUNCATED | EMPTY_ROOT_KEPT | PUBLISH_FAILED
"""
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
for sub in ("scan", "collisions", "atomic", "dedupe", "errors", "paths"):
    sys.path.insert(0, str(HERE.parent / sub))
import atomic  # noqa: E402
import card_paths  # noqa: E402
import collisions  # noqa: E402
import diagnostic  # noqa: E402
import redact  # noqa: E402
import scan  # noqa: E402

BODY_VERSION = 1


def _schema_diag(definition, file, observed, fix):
    return diagnostic.make("CARD_SCHEMA", definition=definition, file=file, observed=observed,
                           expected="a card folder that follows the package rules", fix=fix)


def _validator(body):
    problems = []
    if body.get("version") != BODY_VERSION:
        problems.append("unknown body version")
    seen = {}
    for section in ("cards", "excluded", "quarantined"):
        for item in body.get(section, []):
            key = card_paths.fold(item["id"] if section == "quarantined" else item["entry"]["id"])
            if section == "cards":
                if key in seen:
                    problems.append(f"two cards claim {key!r}")
                seen[key] = True
    return problems


def _report(status, published, store, counts, diags, notes):
    body, source = atomic.load(store)
    return {"status": status, "published": published, "active_source": source, "counts": counts,
            "diagnostics": redact.publish(diags), "notes": notes}


def _blank_counts():
    return {"cards": 0, "retained": 0, "excluded": 0, "quarantined": 0, "rejected": 0}


def recover(root, store, originals=(), requires=None, allow_empty=False, fault=None):
    root = Path(root)
    previous, _ = atomic.load(store)
    previous_cards = (previous or {}).get("cards", [])
    notes = []
    if not root.is_dir():
        d = _schema_diag("unknown", str(root.name) or ".", "the content root cannot be read as a directory",
                         "Mount or restore the content directory; the previous catalog stays active")
        return _report("NO_ROOT", False, store, _blank_counts(), [d], notes)
    res = scan.discover(root)
    notes.extend(f"{folder}: {text}" for folder, text in res["warnings"])
    notes.extend(f"{path}: {why}" for path, why in res["ignored"])
    if res["truncated"]:
        d = _schema_diag("unknown", ".", f"the scan stopped early: {res['truncated']}",
                         "Reduce the content root; the previous catalog stays active")
        return _report("TRUNCATED", False, store, _blank_counts(), [d], notes)
    seen_any = bool(res["cards"] or res["rejected"])
    if not seen_any and previous_cards and not allow_empty:
        d = _schema_diag("unknown", ".", "the content root holds no card folder but the active catalog has cards",
                         "Check that the content directory is mounted; pass allow_empty to really remove every card")
        return _report("EMPTY_ROOT_KEPT", False, store, _blank_counts(), [d], notes)

    diags = [d for _folder, ds in res["rejected"] for d in ds]
    kept, quarantined, cdiags = collisions.resolve_collisions(res["cards"], originals)
    diags.extend(cdiags)
    requires = requires or {}
    excluded_ids, ddiags = collisions.check_dependencies([k["entry"]["id"] for k in kept], requires, originals)
    diags.extend(ddiags)
    excluded_set = set(excluded_ids)
    live = [k for k in kept if k["entry"]["id"] not in excluded_set]
    held = [k for k in kept if k["entry"]["id"] in excluded_set]

    taken = {card_paths.fold(k["entry"]["id"]) for k in kept} | {card_paths.fold(q["entry"]["id"]) for q in quarantined}
    rejected_folders = {folder for folder, _ in res["rejected"]}
    retained = []
    for old in sorted(previous_cards, key=lambda c: c["folder"]):
        if old["folder"] not in rejected_folders:
            continue
        key = card_paths.fold(old["entry"]["id"])
        if key in taken:
            diags.append(_schema_diag(old["entry"]["id"], old["folder"],
                                      "the previous version of this card cannot be kept: another definition took its id",
                                      "Rename one of the definitions"))
            continue
        taken.add(key)
        retained.append({"folder": old["folder"], "entry": old["entry"], "retained": True})
        diags.append(_schema_diag(old["entry"]["id"], old["folder"],
                                  "the folder is damaged; the previous version of the card is kept",
                                  "Repair or reinstall the folder"))

    order = lambda c: (card_paths.fold(c["entry"]["id"]), c["entry"]["id"], c["folder"])  # noqa: E731
    body = {"version": BODY_VERSION,
            "cards": sorted([{"folder": k["folder"], "entry": k["entry"]} for k in live] + retained, key=order),
            "excluded": sorted([{"folder": k["folder"], "entry": k["entry"]} for k in held], key=order),
            "quarantined": sorted([{"id": q["entry"]["id"], "folder": q["folder"]} for q in quarantined],
                                  key=lambda q: (card_paths.fold(q["id"]), q["id"], q["folder"])),
            "rejected": sorted(rejected_folders)}
    counts = {"cards": len(body["cards"]), "retained": len(retained), "excluded": len(body["excluded"]),
              "quarantined": len(body["quarantined"]), "rejected": len(body["rejected"])}
    try:
        atomic.publish(store, body, validator=_validator, fault=fault)
    except atomic.PublishError as error:
        diags.append(_schema_diag("unknown", ".", f"the new catalog was not published: {error}",
                                  "Retry; the previous catalog stays active"))
        return _report("PUBLISH_FAILED", False, store, counts, diags, notes)
    return _report("OK", True, store, counts, diags, notes)


def main(argv):
    if len(argv) != 3:
        print("usage: recovery.py ROOT STORE", file=sys.stderr)
        return 2
    r = recover(argv[1], argv[2])
    print(f"{r['status']}: {r['counts']}")
    for d in r["diagnostics"]:
        print(f"  {d['severity']} {d['code']} {d['file']}: {d['observed']}")
    return 0 if r["status"] == "OK" else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
