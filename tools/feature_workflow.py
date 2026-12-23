#!/usr/bin/env python3
"""Validate feature plans, guard feature PR scopes and reconcile GitHub task issues.

Stdlib only. The mutating reconcile command runs from trusted main and uses
GITHUB_TOKEN. Issue text is data, never executed. No automatic PR merge.
"""
import argparse
import base64
import csv
import hashlib
import io
import json
import os
import re
import subprocess
import sys
import urllib.error
import urllib.request
from dataclasses import dataclass
from pathlib import Path, PurePosixPath

ROOT = Path(__file__).resolve().parents[1]
FEATURES = "docs/features"
FEATURE = re.compile(r"F[1-9][0-9]*")
TASK = re.compile(r"(F[1-9][0-9]*)-W[0-9]{2}-[A-Z]")
FIELDS = ("id", "title", "depends_on", "paths", "acceptance", "tests")
REVISION_FIELDS = (*FIELDS, "revision")
TASK_STATES = ("feature-task-blocked", "feature-task-ready", "feature-task-claimed", "feature-task-accepted")
FEATURE_STATES = ("feature-design", "feature-implementation", "feature-review")
LABELS = {
    "feature-request": "7057ff", "feature-approved": "0e8a16", "feature-design": "1d76db",
    "feature-implementation": "1d76db", "feature-review": "fbca04", "feature-accepted": "0e8a16",
    "feature-task": "5319e7", "feature-task-blocked": "d4c5f9", "feature-task-ready": "0e8a16",
    "feature-task-claimed": "1d76db", "feature-task-accepted": "0e8a16",
    "feature-design-work": "5319e7",
}


class PlanError(ValueError):
    """The proposed engineering plan or PR cannot be used."""


@dataclass(frozen=True)
class WorkPackage:
    id: str
    title: str
    dependencies: tuple
    paths: tuple
    acceptance: str
    tests: str
    revision: int = 1


def valid_path(path):
    """Require a literal repository-relative scope; trailing slash means directory."""
    if not path or "\\" in path or path.startswith("/") or re.search(r"[*?\[\]:]", path):
        return False
    parts = path.rstrip("/").split("/")
    return all(part not in ("", ".", "..") for part in parts)


def within(path, scope):
    """Match one exact file or the descendants of a directory scope."""
    return path.startswith(scope) if scope.endswith("/") else path == scope


def parse_plan(feature, text):
    """Parse one feature's CSV and verify IDs, scopes and dependency graph."""
    if not FEATURE.fullmatch(feature):
        raise PlanError(f"invalid feature ID: {feature}")
    reader = csv.DictReader(io.StringIO(text))
    if tuple(reader.fieldnames or ()) not in (FIELDS, REVISION_FIELDS):
        raise PlanError(f"{feature}: expected CSV columns {', '.join(REVISION_FIELDS)} (revision optional)")
    packages = {}
    for row in reader:
        if None in row or any(row[key] is None or (not row[key] and key != "depends_on") for key in FIELDS):
            raise PlanError(f"{feature}: incomplete work package (line {reader.line_num})")
        task = row["id"].strip()
        match = TASK.fullmatch(task)
        if not match or match[1] != feature or task in packages:
            raise PlanError(f"{feature}: invalid or duplicate task ID {task!r}")
        paths = tuple(row["paths"].split())
        deps = tuple(row["depends_on"].split())
        if not paths or any(not valid_path(p) for p in paths):
            raise PlanError(f"{task}: invalid repository scope")
        if len(set(deps)) != len(deps):
            raise PlanError(f"{task}: duplicate dependency")
        if any(not row[k].strip() for k in ("title", "acceptance", "tests")):
            raise PlanError(f"{task}: title, acceptance and tests are required")
        revision = row.get("revision", "1")
        if not revision or not re.fullmatch(r"[1-9][0-9]{0,8}", revision):
            raise PlanError(f"{task}: revision must be a positive integer (up to 9 digits)")
        packages[task] = WorkPackage(task, row["title"].strip(), deps, paths,
                                     row["acceptance"].strip(), row["tests"].strip(), int(revision))
    if not packages:
        raise PlanError(f"{feature}: empty work plan")
    for task in packages.values():
        for dep in task.dependencies:
            if dep not in packages:
                raise PlanError(f"{task.id}: unknown dependency {dep}")
    # Repeatedly remove nodes whose dependencies are satisfied; cycles cannot disappear.
    done = set()
    while len(done) < len(packages):
        ready = {p.id for p in packages.values() if p.id not in done and set(p.dependencies) <= done}
        if not ready:
            raise PlanError(f"{feature}: cyclic dependencies: {', '.join(sorted(set(packages) - done))}")
        done.update(ready)
    return packages


def contract_fingerprints(packages):
    """Hash each task's executable contract and dependency contracts.

    IDs, revisions, scopes, acceptance and evidence define the contract, not
    the display title, row order or ordering of scope/dependency lists. The
    plan has already been checked for cycles and missing dependencies.
    """
    fingerprints = {}
    while len(fingerprints) < len(packages):
        ready = [task for task in packages.values()
                 if task.id not in fingerprints and set(task.dependencies) <= fingerprints.keys()]
        if not ready:
            raise PlanError("cannot fingerprint invalid dependency graph")
        for task in ready:
            contract = {
                "version": 1, "id": task.id, "revision": task.revision,
                "paths": sorted(set(task.paths)), "acceptance": task.acceptance, "tests": task.tests,
                "dependencies": {dep: fingerprints[dep] for dep in sorted(task.dependencies)},
            }
            encoded = json.dumps(contract, sort_keys=True, separators=(",", ":"), ensure_ascii=False)
            fingerprints[task.id] = hashlib.sha256(encoded.encode("utf-8")).hexdigest()
    return fingerprints


def revision_impact(previous, current):
    """Return new, directly changed and transitively affected existing IDs."""
    removed = previous.keys() - current.keys()
    if removed:
        raise PlanError("keep published IDs for issue history: " + ", ".join(sorted(removed)))
    for task in previous:
        if current[task].revision < previous[task].revision:
            raise PlanError(f"{task}: contract revision cannot decrease")
    old_hashes, new_hashes = contract_fingerprints(previous), contract_fingerprints(current)
    # A direct change can be determined independently of upstream hashes.
    def direct(task):
        return (task.revision, set(task.paths), task.acceptance,
                task.tests, set(task.dependencies))
    changed = {task for task in previous if direct(previous[task]) != direct(current[task])}
    affected = {task for task in previous if old_hashes[task] != new_hashes[task]}
    return {"new": sorted(current.keys() - previous.keys()), "changed": sorted(changed),
            "dependent": sorted(affected - changed), "unchanged": sorted(previous.keys() - affected)}



def require_revision_bumps(previous, current, impact):
    """Prevent reusing old contract IDs after a change followed by a revert."""
    missing = [task for task in impact["changed"] if current[task].revision <= previous[task].revision]
    if missing:
        raise PlanError("increase revision for directly changed contracts: " + ", ".join(missing))

def impact_report(feature, impact, issues=()):
    """Render a read-only proposal; no labels or assignments are modified."""
    lines = [f"### {feature}: revision impact", "",
             "Merging this design approves revalidation of the affected contracts.", "",
             "| Category | Tasks |", "| --- | --- |"]
    for key in ("new", "changed", "dependent", "unchanged"):
        lines.append(f"| {key} | {', '.join(impact[key]) or 'None'} |")
    lines.extend(["", "| Affected existing task | Issue | Current status |", "| --- | --- | --- |"])
    for task in impact["changed"] + impact["dependent"]:
        issue = find_marked(issues, task_marker(task))
        status = ("not published" if issue is None else
                  "accepted — reopen" if "feature-task-accepted" in labels(issue) else
                  "assigned — revalidate" if assignees(issue) else "not accepted")
        lines.append(f"| {task} | {'#' + str(issue['number']) if issue else '—'} | {status} |")
    lines.extend(["", "Increase the revision field for every directly changed contract, including prose-only changes. "
                  "Review affected assignments before merging. Existing code and issue history are retained."])
    return "\n".join(lines)


def report_revision(feature, previous, current, api=None):
    """Write the same deterministic report locally and to the PR check summary."""
    impact = revision_impact(previous, current)
    issues = list(api.pages("/issues?state=all")) if api is not None else []
    report = impact_report(feature, impact, issues)
    print(report)
    if summary := os.environ.get("GITHUB_STEP_SUMMARY"):
        with open(summary, "a", encoding="utf-8") as file:
            file.write(report + "\n")
    return impact


def load_plans(root=ROOT):
    """Load merged feature plans. Templates and unrelated directories are ignored."""
    result = {}
    for directory in sorted((root / FEATURES).iterdir()):
        if not directory.is_dir() or not FEATURE.fullmatch(directory.name):
            continue
        if not (directory / "FEATURE.md").is_file() or not (directory / "WORKPACKAGES.csv").is_file():
            raise PlanError(f"{directory.name}: FEATURE.md and WORKPACKAGES.csv required")
        if not (directory / "FEATURE.md").read_text(encoding="utf-8").strip():
            raise PlanError(f"{directory.name}: empty design")
        result[directory.name] = parse_plan(directory.name, (directory / "WORKPACKAGES.csv").read_text(encoding="utf-8"))
    return result


def git(*args):
    """Read repository metadata without executing commands from contributor input."""
    return subprocess.run(["git", *args], cwd=ROOT, text=True, capture_output=True, check=True).stdout


def task_ref(branch, body):
    """Extract the exact task ID and issue number from a feature PR."""
    match = TASK.fullmatch(branch.removeprefix("feature/")) if branch.startswith("feature/") else None
    ids = re.findall(r"^Feature task: (\S+)\s*$", body or "", re.M)
    numbers = re.findall(r"^Task issue: #([1-9][0-9]*)\s*$", body or "", re.M)
    if not match or ids != [match[0]] or len(numbers) != 1:
        raise PlanError("feature PR requires matching feature/<task-id>, Feature task and Task issue")
    return match[0], int(numbers[0])


def require_contract(body, fingerprint):
    """Reject missing or stale PR contract acknowledgements."""
    refs = [line.strip() for line in (body or "").splitlines() if line.startswith("Task contract:")]
    if refs != [f"Task contract: {fingerprint}"]:
        raise PlanError("Task contract is missing or stale; read the current task issue and revalidate")


def issue_contract(issue):
    """Read the exact contract marker from the bot-created issue header."""
    lines = (issue.get("body") or "").splitlines()
    match = re.fullmatch(r"Task contract: ([0-9a-f]{64})", lines[1]) if len(lines) > 1 else None
    return match[1] if match else None


def check_scope(branch, body, paths, plans):
    """Validate a feature/design PR against the approved base paths."""
    if branch.startswith("design/"):
        feature = branch.removeprefix("design/")
        if not FEATURE.fullmatch(feature) or not all(within(p, f"{FEATURES}/{feature}/") for p in paths):
            raise PlanError("design PR must use design/F<number> and change only that feature directory")
        refs = re.findall(r"^Feature request: #([1-9][0-9]*)\s*$", body or "", re.M)
        if refs != [feature[1:]]:
            raise PlanError("design PR requires a matching Feature request reference")
    elif branch.startswith("feature/"):
        task, _ = task_ref(branch, body)
        feature = TASK.fullmatch(task)[1]
        package = plans.get(feature, {}).get(task)
        if package is None:
            raise PlanError(f"{task}: task not in the approved base plan")
        handoff = f"{FEATURES}/{feature}/reports/{task}.md"
        if handoff not in paths:
            raise PlanError(f"{task}: missing handoff {handoff}")
        for path in paths:
            if re.fullmatch(r"docs/features/F[1-9][0-9]*/(?:FEATURE.md|WORKPACKAGES.csv)", path):
                raise PlanError(f"{task}: approved plans require a design PR")
            if path != handoff and not any(within(path, scope) for scope in package.paths):
                raise PlanError(f"{task}: outside approved scope: {path}")


def guard(base, branch, body, author=None, api=None):
    """Check all design files; for feature branches use the base plan, not PR edits."""
    load_plans()
    paths = git("diff", "--name-only", f"{base}...HEAD").splitlines()
    if not branch.startswith("design/") and any(re.fullmatch(
            r"docs/features/F[1-9][0-9]*/(?:FEATURE.md|WORKPACKAGES.csv)", path) for path in paths):
        raise PlanError("feature plans require design/<feature-id> branches")
    plans = {}
    if branch.startswith("feature/"):
        task, _ = task_ref(branch, body)
        feature = TASK.fullmatch(task)[1]
        try:
            plans[feature] = parse_plan(feature, git("show", f"{base}:{FEATURES}/{feature}/WORKPACKAGES.csv"))
        except subprocess.CalledProcessError as error:
            raise PlanError(f"{feature}: plan absent on base") from error
    check_scope(branch, body, paths, plans)
    if branch.startswith("feature/"):
        require_contract(body, contract_fingerprints(plans[feature])[task])
    if api is not None and branch.startswith(("feature/", "design/")):
        check_authority(api, branch, body, author, plans)
    if branch.startswith("design/"):
        feature = branch.removeprefix("design/")
        current = load_plans().get(feature)
        if current is None:
            raise PlanError(f"{feature}: design PR must contain a complete plan")
        try:
            old = git("show", f"{base}:{FEATURES}/{feature}/WORKPACKAGES.csv")
        except subprocess.CalledProcessError:
            return
        previous = parse_plan(feature, old)
        impact = report_revision(feature, previous, current, api)
        require_revision_bumps(previous, current, impact)


def labels(issue):
    """Normalize GitHub issue label objects to a set of names."""
    return {entry["name"] for entry in issue.get("labels", [])}


def assignees(issue):
    """Return current GitHub assignee logins."""
    return {user["login"] for user in issue.get("assignees", [])}


def task_marker(task):
    """Stable machine marker used to find generated issues."""
    return f"<!-- feature-task:{task} -->"


def design_marker(feature):
    return f"<!-- feature-design:{feature} -->"


def state_for(task, accepted, assigned):
    """Derive a task status from accepted dependencies and ownership."""
    if task.id in accepted:
        return "feature-task-accepted"
    if not set(task.dependencies) <= accepted:
        return "feature-task-blocked"
    return "feature-task-claimed" if assigned else "feature-task-ready"


def task_body(task, feature, request, fingerprint):
    """Build the public issue and a copyable prompt from the reviewed plan."""
    deps = ", ".join(task.dependencies) or "None"
    return (f"{task_marker(task.id)}\nTask contract: {fingerprint}\nFeature request #{request}; plan `{FEATURES}/{feature}/FEATURE.md`.\n\n"
            f"## Dependencies\n{deps}\n\n## Approved paths\n" + "\n".join(f"- `{p}`" for p in task.paths) +
            f"\n\n## Acceptance\n{task.acceptance}\n\n## Tests and evidence\n{task.tests}\n\n"
            "Comment `/claim` when ready, wait for assignment, or `/release` to relinquish your claim.\n\n"
            f"Copyable prompt: Read AGENTS.md and docs/engineering/CONTRIBUTION-FRAMEWORK.md. "
            f"Implement assigned task {task.id} from this issue and the merged plan. "
            f"Stay within scope, test each function and record the handoff. Open branch feature/{task.id} "
            f"with Feature task and Task issue references and the exact Task contract line above.")


class GitHub:
    """Small authenticated GitHub REST client; pagination is bounded per page."""

    def __init__(self):
        repository = os.environ["GITHUB_REPOSITORY"]
        self.base = f"https://api.github.com/repos/{repository}"
        self.token = os.environ["GITHUB_TOKEN"]

    def call(self, method, path, body=None):
        data = json.dumps(body).encode() if body is not None else None
        req = urllib.request.Request(self.base + path, data=data, method=method, headers={
            "Authorization": f"Bearer {self.token}", "Accept": "application/vnd.github+json",
            "Content-Type": "application/json", "User-Agent": "feature-workflow",
        })
        try:
            with urllib.request.urlopen(req, timeout=30) as response:
                raw = response.read()
                return json.loads(raw) if raw else None
        except urllib.error.HTTPError as error:
            raise PlanError(f"GitHub {method} {path}: HTTP {error.code}") from error

    def pages(self, path):
        """Read all pages, including closed issues needed for dependencies."""
        sep = "&" if "?" in path else "?"
        for page in range(1, 1001):
            batch = self.call("GET", f"{path}{sep}per_page=100&page={page}")
            yield from batch
            if len(batch) < 100:
                return
        raise PlanError("GitHub pagination limit reached")


def ensure_labels(api):
    existing = {label["name"] for label in api.pages("/labels")}
    for name, color in LABELS.items():
        if name not in existing:
            api.call("POST", "/labels", {"name": name, "color": color})


def change_labels(api, issue, add=(), remove=()):
    """Preserve unrelated labels; only write when the desired set differs."""
    before = labels(issue)
    after = (before - set(remove)) | set(add)
    if after != before:
        updated = api.call("PATCH", f"/issues/{issue['number']}", {"labels": sorted(after)})
        issue.update(updated)


def set_closed(api, issue):
    if issue["state"] != "closed":
        issue.update(api.call("PATCH", f"/issues/{issue['number']}", {"state": "closed", "state_reason": "completed"}))


def find_marked(issues, marker):
    """Use bot-created exact markers only, never arbitrary contributor text."""
    found = [i for i in issues if i.get("user", {}).get("login") == "github-actions[bot]"
             and (i.get("body") or "").splitlines()[:1] == [marker]]
    if len(found) > 1:
        raise PlanError(f"multiple issues for {marker}; maintainer must reconcile")
    return found[0] if found else None


def check_authority(api, branch, body, author, plans):
    """Check live approval, assignment and dependencies before a feature/design merge."""
    if branch.startswith("design/"):
        feature = branch.removeprefix("design/")
        task = None
    else:
        task, number = task_ref(branch, body)
        feature = TASK.fullmatch(task)[1]
    root = api.call("GET", f"/issues/{feature[1:]}")
    if root["state"] != "open" or "feature-approved" not in labels(root):
        raise PlanError(f"{feature}: request is not approved and open")
    issues = [i for i in api.pages("/issues?state=all") if "pull_request" not in i]
    if task is None:
        design = find_marked(issues, design_marker(feature))
        if design is None or author not in assignees(design):
            raise PlanError(f"{feature}: ask the maintainer to assign the design issue")
        return
    fingerprints = contract_fingerprints(plans[feature])
    require_contract(body, fingerprints[task])
    issue = find_marked(issues, task_marker(task))
    if (issue is None or issue["number"] != number or issue["state"] != "open" or
            author not in assignees(issue) or "feature-task-accepted" in labels(issue)):
        raise PlanError(f"{task}: author must hold the open task assignment")
    if issue_contract(issue) != fingerprints[task]:
        raise PlanError(f"{task}: wait for the revised task issue")
    for dep in plans[feature][task].dependencies:
        previous = find_marked(issues, task_marker(dep))
        if (previous is None or issue_contract(previous) != fingerprints[dep]
                or "feature-task-accepted" not in labels(previous)):
            raise PlanError(f"{task}: dependency {dep} not accepted")


def contract_at_merge(api, feature, task, commit):
    """Fingerprint the task had in the plan of the merge commit; None when it was not planned there.

    The body of a merged PR can still be edited, so it does not prove which contract was implemented.
    """
    try:
        file = api.call("GET", f"/contents/{FEATURES}/{feature}/WORKPACKAGES.csv?ref={commit}")
        plan = parse_plan(feature, base64.b64decode(file["content"]).decode("utf-8"))
    except (PlanError, TypeError, KeyError, ValueError):
        return None
    return contract_fingerprints(plan).get(task)


def accept_merged(api, pr, plans, issues):
    """Accept only a merged, correctly assigned task PR with accepted dependencies."""
    task, number = task_ref(pr["head"]["ref"], pr.get("body"))
    feature = TASK.fullmatch(task)[1]
    package = plans.get(feature, {}).get(task)
    root = next((i for i in issues if i["number"] == int(feature[1:])), None)
    if (package is None or root is None or root["state"] != "open" or "feature-approved" not in labels(root)):
        raise PlanError(f"{task}: no approved open feature")
    issue = find_marked(issues, task_marker(task))
    if issue is None or issue["number"] != number:
        raise PlanError(f"{task}: task issue mismatch")
    fingerprints = contract_fingerprints(plans[feature])
    require_contract(pr.get("body"), fingerprints[task])
    if (issue_contract(issue) != fingerprints[task]
            or contract_at_merge(api, feature, task, pr["merge_commit_sha"]) != fingerprints[task]):
        raise PlanError(f"{task}: merged against a stale task contract")
    if pr["user"]["login"] not in assignees(issue):
        raise PlanError(f"{task}: merged PR author not assigned; maintainer review required")
    accepted = {p for p in package.dependencies if (dep := find_marked(issues, task_marker(p)))
                and issue_contract(dep) == fingerprints[p] and "feature-task-accepted" in labels(dep)}
    if accepted != set(package.dependencies):
        raise PlanError(f"{task}: merged before dependencies accepted")
    change_labels(api, issue, ("feature-task-accepted",), TASK_STATES)
    set_closed(api, issue)


def accept_all_merged(api, plans, issues):
    """Accept the merged PRs of the tasks that are open and assigned.

    Merges are looked up instead of received as events: a missed, delayed or blocked workflow run is
    made good by the next one. A PR that cannot be accepted is a warning, so that it neither hides the
    others nor makes every later run fail.
    """
    waiting = {task.id for packages in plans.values() for task in packages.values()
               if (issue := find_marked(issues, task_marker(task.id))) and issue["state"] == "open"
               and assignees(issue) and "feature-task-accepted" not in labels(issue)}
    if not waiting:
        return
    merged = [pr for pr in api.pages("/pulls?state=closed&base=main")
              if pr.get("merged_at") and pr["head"]["ref"].removeprefix("feature/") in waiting
              and pr["head"]["ref"].startswith("feature/")]
    for pr in sorted(merged, key=lambda pr: pr["merged_at"]):
        try:
            task = pr["head"]["ref"].removeprefix("feature/")
            if "feature-task-accepted" not in labels(find_marked(issues, task_marker(task))):
                accept_merged(api, pr, plans, issues)
        except PlanError as error:
            print(f"::warning::PR #{pr['number']} does not accept its task: {error}")


def handle_comment(api, event, plans, issues):
    """Handle exact /claim or /release commands on generated task issues."""
    comment = event.get("comment", {})
    # Only the first line counts: apps that comment for a person may add a signature below it.
    command = (comment.get("body", "").strip().splitlines() or [""])[0].strip()
    if command not in ("/claim", "/release"):
        return
    issue = next((i for i in issues if i["number"] == event.get("issue", {}).get("number")), None)
    if not issue or issue["state"] != "open":
        return
    first = (issue.get("body") or "").splitlines()[:1]
    match = re.fullmatch(r"<!-- feature-task:(F[1-9][0-9]*-W[0-9]{2}-[A-Z]) -->", first[0] if first else "")
    if not match or find_marked(issues, task_marker(match[1])) is not issue:
        return
    task = match[1]
    feature = TASK.fullmatch(task)[1]
    package = plans.get(feature, {}).get(task)
    root = next((i for i in issues if i["number"] == int(feature[1:])), None)
    if not package or not root or root["state"] != "open" or "feature-approved" not in labels(root):
        return
    fingerprints = contract_fingerprints(plans[feature])
    if issue_contract(issue) != fingerprints[task]:
        return
    user = comment["user"]["login"]
    assigned = assignees(issue)
    ready = all((dep := find_marked(issues, task_marker(p)))
                and issue_contract(dep) == fingerprints[p]
                and "feature-task-accepted" in labels(dep) for p in package.dependencies)
    if command == "/claim" and ready and not assigned and "feature-task-accepted" not in labels(issue):
        issue.update(api.call("POST", f"/issues/{issue['number']}/assignees", {"assignees": [user]}))
        if user not in assignees(issue):
            api.call("POST", f"/issues/{issue['number']}/comments", {
                "body": "GitHub could not assign this contributor. Ask a maintainer to assign the task before starting."})
    elif command == "/release" and user in assigned:
        issue.update(api.call("DELETE", f"/issues/{issue['number']}/assignees", {"assignees": [user]}))


def sync_task_issue(api, issues, task, feature, request, fingerprint):
    """Publish a contract or invalidate its previous acceptance atomically.

    A merged design is the maintainer's authorization. Keep the issue number,
    comments and assignment (the owner may release it). Update body, labels
    and reopening in one API call so retries cannot lose invalidation.
    """
    issue = find_marked(issues, task_marker(task.id))
    body = task_body(task, feature, request, fingerprint)
    title = f"{task.id}: {task.title}"
    if issue is None:
        issue = api.call("POST", "/issues", {"title": title, "body": body, "labels": ["feature-task"]})
        issues.append(issue)
        return issue
    changes = {}
    if issue.get("body") != body:
        changes["body"] = body
    if issue["title"] != title:
        changes["title"] = title
    if issue_contract(issue) != fingerprint:
        # Old or unknown evidence cannot prove the new contract. A title-only
        # edit leaves this fingerprint intact and does not invalidate anything.
        before = labels(issue)
        changes["labels"] = sorted((before - set(TASK_STATES)) | {"feature-task", "feature-task-blocked"})
        if "feature-task-accepted" in before:
            changes["state"] = "open"
    if changes:
        issue.update(api.call("PATCH", f"/issues/{issue['number']}", changes))
    return issue


def reconcile(api, plans, event):
    """Publish approved revisions before accepting tasks or allowing claims."""
    ensure_labels(api)
    issues = [i for i in api.pages("/issues?state=all") if "pull_request" not in i]
    active = []
    for root in list(issues):
        if root["state"] != "open" or "feature-approved" not in labels(root) or not root["title"].startswith("Feature: "):
            continue
        feature = f"F{root['number']}"
        design = find_marked(issues, design_marker(feature))
        if feature not in plans:
            change_labels(api, root, ("feature-request", "feature-design"), (*FEATURE_STATES, "feature-accepted"))
            if not design:
                body = (f"{design_marker(feature)}\nDesign the approved request #{root['number']} using "
                        f"`docs/engineering/CONTRIBUTION-FRAMEWORK.md` and the templates in `docs/features/`. "
                        f"Open design/{feature} with Feature request: #{root['number']}. "
                        "Ask the maintainer to assign a willing design lead. A maintainer reviews and "
                        "merges the complete design before implementation.")
                payload = {"title": f"Design {feature}: {root['title'][9:]}",
                           "body": body, "labels": ["feature-design-work"]}
                if "Yes, including with an LLM" in (root.get("body") or ""):
                    payload["assignees"] = [root["user"]["login"]]
                design = api.call("POST", "/issues", payload)
                issues.append(design)
            continue
        if design:
            set_closed(api, design)
        packages = plans[feature]
        fingerprints = contract_fingerprints(packages)
        task_issues = {task.id: sync_task_issue(api, issues, task, feature, root["number"], fingerprints[task.id])
                       for task in packages.values()}
        active.append((root, packages, task_issues))

    # Accept merges and handle claims only after all contracts reflect trusted main.
    # A refused claim must not prevent the task states from being published.
    error = None
    accept_all_merged(api, plans, issues)
    try:
        handle_comment(api, event, plans, issues)
    except PlanError as exception:
        error = exception
    for root, packages, task_issues in active:
        accepted = {task for task, issue in task_issues.items() if "feature-task-accepted" in labels(issue)}
        for task, issue in task_issues.items():
            state = state_for(packages[task], accepted, assignees(issue))
            if issue["state"] == "closed" and task not in accepted:
                state = "feature-task-blocked"
            change_labels(api, issue, ("feature-task", state), TASK_STATES)
            if task in accepted:
                set_closed(api, issue)
        if accepted == set(packages):
            change_labels(api, root, ("feature-review",), FEATURE_STATES)
            if "feature-accepted" in labels(root):
                set_closed(api, root)
        else:
            change_labels(api, root, ("feature-implementation",), (*FEATURE_STATES, "feature-accepted"))
    if error is not None:
        raise error


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=["validate", "guard", "reconcile", "impact"])
    parser.add_argument("--feature", help="feature ID for impact report")
    parser.add_argument("--base")
    parser.add_argument("--branch")
    parser.add_argument("--body", type=Path)
    parser.add_argument("--author")
    parser.add_argument("--online", action="store_true")
    args = parser.parse_args()
    try:
        if args.command == "validate":
            plans = load_plans()
            print(f"{len(plans)} feature plans, {sum(map(len, plans.values()))} tasks validated")
        elif args.command == "impact":
            if not args.feature or not FEATURE.fullmatch(args.feature) or not args.base:
                raise PlanError("impact requires --feature F<number> and --base <git-ref>")
            current = load_plans().get(args.feature)
            if current is None:
                raise PlanError("feature plan not found")
            previous = parse_plan(args.feature, git("show", f"{args.base}:{FEATURES}/{args.feature}/WORKPACKAGES.csv"))
            report_revision(args.feature, previous, current)
        elif args.command == "guard":
            guard(args.base, args.branch, args.body.read_text(encoding="utf-8"), args.author,
                  GitHub() if args.online else None)
        else:
            event = json.loads(Path(os.environ["GITHUB_EVENT_PATH"]).read_text(encoding="utf-8"))
            reconcile(GitHub(), load_plans(), event)
    except (PlanError, OSError, json.JSONDecodeError) as error:
        print(f"feature workflow: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
