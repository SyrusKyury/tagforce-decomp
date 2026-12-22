#!/usr/bin/env python3
"""Build the progress site data (stdlib only).

  progress_site.py build [--repo OWNER/REPO] [--out DIR]   copy site/ to DIR and write DIR/data.json
  progress_site.py selftest

data.json = the work items of docs/duel-engine/BACKLOG.csv, each with a derived state, plus the claim issues and the
pull requests of the repository (from the GitHub API; GITHUB_TOKEN is used when set). The page (site/index.html) only
reads this file, so it works on GitHub Pages without a server. Without network access the work items are still written.
"""
import argparse
import datetime as dt
import json
import os
import re
import shutil
import sys
import urllib.request
from unittest.mock import patch
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
import taskgraph  # noqa: E402
import feature_workflow  # noqa: E402
sys.path.insert(0, str(ROOT / "duel" / "lua" / "api"))
import lua_api  # noqa: E402
PHASE = "Custom card engine"
LEASE_DAYS = 14
CLAIM_TITLE = re.compile(r"^claim:\s*(\S+)", re.I)
CLAIM_REF = re.compile(r"\b(?:claims|closes|fixes)\s+#(\d+)", re.I)
BRANCH = re.compile(r"^agent/([A-Za-z0-9._-]+)$")
ITEM = re.compile(r"^(W\d\d)(?:-[A-Z])?")


def api(repo, path):
    req = urllib.request.Request(f"https://api.github.com/repos/{repo}/{path}", headers={"Accept": "application/vnd.github+json"})
    if os.environ.get("GITHUB_TOKEN"):
        req.add_header("Authorization", "Bearer " + os.environ["GITHUB_TOKEN"])
    with urllib.request.urlopen(req, timeout=30) as r:
        return json.load(r)


def feature_issues(repo):
    """Fetch every relevant issue, not just the latest page of all issues."""
    by_number = {}
    for label in ("feature-request", "feature-task", "feature-design-work"):
        for page in range(1, 1001):
            batch = api(repo, f"issues?state=all&labels={label}&per_page=100&page={page}")
            for issue in batch:
                if not issue.get("pull_request"):
                    by_number[issue["number"]] = issue
            if len(batch) < 100:
                break
        else:
            raise ValueError(f"Too many issues for {label}")
    return list(by_number.values())


def derive_features(issues, plans):
    """Project approved plans and bot-generated issues without changing their state."""
    features = []
    for root in issues:
        tags = feature_workflow.labels(root)
        if "feature-request" not in tags or not root["title"].startswith("Feature: "):
            continue
        fid = f"F{root['number']}"
        design = feature_workflow.find_marked(issues, feature_workflow.design_marker(fid))
        packages = plans.get(fid, {})
        fingerprints = feature_workflow.contract_fingerprints(packages)
        tasks = []
        for task in packages.values():
            issue = feature_workflow.find_marked(issues, feature_workflow.task_marker(task.id))
            state = "pending publication"
            number, owners = None, []
            if issue:
                number = issue["number"]
                owners = sorted(feature_workflow.assignees(issue))
                labels = feature_workflow.labels(issue)
                if feature_workflow.issue_contract(issue) != fingerprints[task.id]:
                    state = "pending publication"
                elif "feature-task-accepted" in labels:
                    state = "accepted"
                elif issue["state"] == "closed":
                    state = "blocked"
                else:
                    for label, candidate in (("feature-task-blocked", "blocked"),
                                             ("feature-task-claimed", "claimed"),
                                             ("feature-task-ready", "ready")):
                        if label in labels:
                            state = candidate
                            break
            tasks.append({"id": task.id, "title": task.title, "number": number,
                          "state": state, "owners": owners, "requires": list(task.dependencies),
                          "contract": fingerprints[task.id]})
        if root["state"] == "closed":
            state = "accepted" if "feature-accepted" in tags else "closed"
        elif "feature-approved" not in tags:
            state = "proposed"
        elif "feature-review" in tags and tasks and all(t["state"] == "accepted" for t in tasks):
            state = "final review"
        elif fid in plans:
            state = "implementation"
        else:
            state = "design"
        # A stopped feature cannot offer claims, even if a stale task label remains.
        for task in tasks:
            if task["state"] == "ready" and state != "implementation":
                task["state"] = "blocked"
        features.append({"id": fid, "number": root["number"], "title": root["title"][9:],
                         "state": state, "plan": fid in plans,
                         "design": {"number": design["number"], "owners": sorted(feature_workflow.assignees(design))}
                         if design else None, "tasks": tasks})
    return sorted(features, key=lambda x: x["number"], reverse=True)


def age_days(ts, now):
    return (now - dt.datetime.fromisoformat(ts.replace("Z", "+00:00"))).days if ts else None


def derive(rows, subs, issues, pulls, now):
    """Pure: combine the backlog, claim issues and pull requests into what the page shows."""
    by_id = {r["id"]: r for r in rows}
    claims = []
    for i in issues:
        m = CLAIM_TITLE.match(i["title"])
        if i.get("pull_request") or not m:
            continue
        who = [u["login"] for u in i.get("assignees", [])] or [i["user"]["login"]]
        last = age_days(i["updated_at"], now)
        claims.append({"number": i["number"], "scope": m.group(1), "owners": who, "url": i["html_url"], "state": i["state"],
                       "updated": i["updated_at"], "idle_days": last, "stale": i["state"] == "open" and last is not None and last > LEASE_DAYS})
    issue_scope = {c["number"]: c["scope"] for c in claims}
    prs = []
    for p in pulls:
        body = p.get("body") or ""
        ref = BRANCH.match(p["head"]["ref"])
        scope = ref.group(1) if ref else None
        if not scope:
            m = CLAIM_REF.search(body)
            scope = issue_scope.get(int(m.group(1))) if m else None
        state = "merged" if p.get("merged_at") else "closed" if p["state"] == "closed" else "draft" if p.get("draft") else "review"
        prs.append({"number": p["number"], "title": p["title"], "author": p["user"]["login"], "url": p["html_url"], "state": state,
                    "scope": scope, "updated": p["updated_at"], "branch": p["head"]["ref"]})
    st = {r["id"]: r["status"].upper() for r in rows + subs}
    kids = {}
    for x in subs:
        kids.setdefault(x["parent"], []).append(x)

    def node(r):
        """State of one claimable node from its requirements, claims and pull requests."""
        rid = r["id"]
        mine_c = [c for c in claims if c["scope"].upper() == rid and c["state"] == "open"]
        mine_p = [p for p in prs if (p["scope"] or "").upper() == rid and p["state"] in ("draft", "review")]
        waiting = [d for d in r["requires"].split() if st.get(d) != "ACCEPTED"]
        if st[rid] == "ACCEPTED":
            s = "accepted"
        elif any(p["state"] == "review" for p in mine_p):
            s = "in review"
        elif mine_c or mine_p or r["owner"]:
            s = "in progress"
        elif not waiting:
            s = "ready"
        else:
            s = "blocked"
        return {"id": rid, "lane": r.get("lane"), "scope": r["scope"], "acceptance": r["acceptance"], "tests": r["tests"].split(),
                "requires": r["requires"].split(), "state": s, "waiting_on": waiting,
                "claims": [c["number"] for c in mine_c], "prs": [p["number"] for p in mine_p]}

    items = []
    for r in rows:
        it = node(r)
        parts = [node(x) for x in kids.get(r["id"], [])]
        if parts:
            it["parts"] = parts
            if it["state"] != "accepted":
                ps = {x["state"] for x in parts}
                it["state"] = ("in review" if "in review" in ps else "in progress" if ps & {"in progress", "accepted"}
                               else "ready" if "ready" in ps and not it["waiting_on"] else "blocked")
                if it["state"] == "blocked" and "ready" in ps:
                    it["state"] = "ready"
            it["parts_accepted"] = sum(1 for x in parts if x["state"] == "accepted")
        items.append(it)
    units = [p for it in items for p in (it.get("parts") or [it])]
    counts = {}
    for u in units:
        counts[u["state"]] = counts.get(u["state"], 0) + 1
    return {"phase": PHASE, "generated": now.isoformat(timespec="seconds"), "lease_days": LEASE_DAYS, "counts": counts,
            "total": len(units), "items": items, "claims": claims, "pulls": prs}


def build(a):
    now = dt.datetime.now(dt.timezone.utc)
    rows, subs = taskgraph.load()
    issues, pulls, note = [], [], None
    try:
        issues = [i for i in api(a.repo, "issues?state=all&per_page=100&sort=updated") if not i.get("pull_request")]
        pulls = api(a.repo, "pulls?state=all&per_page=100&sort=updated&direction=desc")
    except Exception as e:  # keep the site buildable offline and under rate limits
        note = f"GitHub data unavailable: {e}"
    data = derive(rows, subs, issues, pulls, now)
    data["repo"] = a.repo
    try:
        data["features"] = derive_features(feature_issues(a.repo), feature_workflow.load_plans())
    except Exception as error:
        # Never present a failed fetch as an empty community backlog.
        data["features"] = None
        data["feature_note"] = f"Feature data unavailable: {error}"
    if note:
        data["note"] = note
    out = Path(a.out)
    if out.exists():
        shutil.rmtree(out)
    shutil.copytree(ROOT / "site", out)
    lua_api.main(["", "site", str(out / "lua")])                     # the guide and the reference of the card scripts
    (out / "data.json").write_text(json.dumps(data, indent=1), encoding="utf-8")
    print(f"{out}/data.json: {data['counts']}, {len(data['claims'])} claim(s), {len(data['pulls'])} PR(s)" + (f"; {note}" if note else ""))


def selftest():
    now = dt.datetime(2026, 12, 21, tzinfo=dt.timezone.utc)
    mk = lambda i, r, st="PLANNED", t="T1": dict(id=i, requires=r, scope=i, acceptance="x", tests=t, status=st, owner="", lane="l", parent=i[:3])
    rows = [mk("W01", ""), mk("W02", "W01"), mk("W03", "", "ACCEPTED")]
    subs = [mk("W01-A", ""), mk("W01-B", ""), mk("W02-A", "W01-A")]
    u = {"login": "ana"}
    issues = [{"number": 5, "title": "claim: W01-A", "user": u, "assignees": [], "html_url": "u", "state": "open", "updated_at": "2026-12-01T00:00:00Z"},
              {"number": 6, "title": "unrelated", "user": u, "html_url": "u", "state": "open", "updated_at": "2026-12-20T00:00:00Z"}]
    pulls = [{"number": 9, "title": "t", "user": u, "html_url": "u", "state": "open", "draft": False, "merged_at": None,
              "updated_at": "2026-12-20T00:00:00Z", "head": {"ref": "agent/W01-A"}, "body": "Claims #5"}]
    d = derive(rows, subs, issues, pulls, now)
    states = {i["id"]: i["state"] for i in d["items"]}
    assert states == {"W01": "in review", "W02": "blocked", "W03": "accepted"}, states
    parts = {p["id"]: p["state"] for p in d["items"][0]["parts"]}
    assert parts == {"W01-A": "in review", "W01-B": "ready"}, parts
    assert d["counts"] == {"in review": 1, "ready": 1, "blocked": 1, "accepted": 1}, d["counts"]
    assert d["claims"][0]["stale"] and d["claims"][0]["scope"] == "W01-A" and len(d["claims"]) == 1
    assert d["pulls"][0]["scope"] == "W01-A" and d["pulls"][0]["state"] == "review"
    d2 = derive(rows, subs, [], [], now)
    assert {i["id"]: i["state"] for i in d2["items"]}["W01"] == "ready"
    feature_test()
    print("selftest ok")


def feature_test():
    """Exercise all lifecycle states, trusted markers and pending publication."""
    def issue(number, title, labels, state="open", body="", actor="user", owners=()):
        return {"number": number, "title": title, "labels": [{"name": label} for label in labels],
                "state": state, "body": body, "user": {"login": actor},
                "assignees": [{"login": owner} for owner in owners]}

    plan = {"F10": feature_workflow.parse_plan("F10", "id,title,depends_on,paths,acceptance,tests\n"
            "F10-W01-A,Model,,src/model.c,model,test\n"
            "F10-W01-B,Integration,F10-W01-A,src/main.c,integrate,test\n")}
    roots = [issue(10, "Feature: Example", ["feature-request", "feature-approved", "feature-implementation"]),
             issue(11, "Feature: Idea", ["feature-request"]),
             issue(12, "Feature: Design", ["feature-request", "feature-approved"]),
             issue(13, "Feature: Done", ["feature-request", "feature-accepted"], "closed"),
             issue(14, "Feature: Stopped", ["feature-request"], "closed")]
    a = issue(20, "Model", ["feature-task-ready"], body=feature_workflow.task_marker("F10-W01-A") + "\nTask contract: " +
              feature_workflow.contract_fingerprints(plan["F10"])["F10-W01-A"],
              actor="github-actions[bot]")
    fake = issue(21, "Fake", ["feature-task-ready"], body=feature_workflow.task_marker("F10-W01-B"))
    design = issue(22, "Design", ["feature-design-work"], body=feature_workflow.design_marker("F12"),
                   actor="github-actions[bot]", owners=["ana"])
    results = {f["id"]: f for f in derive_features(roots + [a, fake, design], plan)}
    assert [results[f"F{n}"]["state"] for n in range(10, 15)] == [
        "implementation", "proposed", "design", "accepted", "closed"]
    assert results["F12"]["design"] == {"number": 22, "owners": ["ana"]}
    assert [t["state"] for t in results["F10"]["tasks"]] == ["ready", "pending publication"]
    roots[0]["state"] = "closed"
    assert derive_features([roots[0], a], plan)[0]["tasks"][0]["state"] == "blocked"
    a["state"] = "closed"
    a["labels"] = [{"name": "feature-task-accepted"}]
    assert derive_features([roots[0], a], plan)[0]["tasks"][0]["state"] == "accepted"
    revised = {"F10": feature_workflow.parse_plan("F10", "id,title,depends_on,paths,acceptance,tests\n"
               "F10-W01-A,Model,,src/model.c,new criterion,test\n"
               "F10-W01-B,Integration,F10-W01-A,src/main.c,integrate,test\n")}
    assert derive_features([roots[0], a], revised)[0]["tasks"][0]["state"] == "pending publication"
    assert derive_features([], {}) == []
    # Exactly 100 results require another page; repeated labels do not duplicate issues.
    first_page = [dict(roots[1], number=n) for n in range(100, 200)]
    def mock_api(repo, path):
        if "labels=feature-request" in path:
            return first_page if path.endswith("page=1") else [roots[0]]
        if "labels=feature-task" in path:
            return [a]
        return [roots[0], design]
    with patch(__name__ + ".api", side_effect=mock_api):
        loaded = feature_issues("owner/repo")
    assert len(loaded) == 103 and len({i["number"] for i in loaded}) == 103



if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    b = sub.add_parser("build"); b.add_argument("--repo", default="SyrusKyury/tagforce-decomp"); b.add_argument("--out", default="build/site")
    sub.add_parser("selftest")
    a = ap.parse_args()
    selftest() if a.cmd == "selftest" else build(a)
