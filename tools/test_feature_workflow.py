"""Offline regression tests for feature planning and issue automation."""
import base64
import contextlib
import copy
import io
import unittest

import feature_workflow as f

FEATURE = "F123"
A = "F123-W01-A"
B = "F123-W02-A"
CSV = ("id,title,depends_on,paths,acceptance,tests\n"
       f"{A},Contract,,module/include/,R01,Fixture\n"
       f"{B},Implementation,{A},module/src/ module/tests/,R02,Unit and integration tests\n")


def issue(number, title, body="", ls=(), user="github-actions[bot]", assigned=()):
    return {"number": number, "title": title, "body": body, "state": "open",
            "labels": [{"name": label} for label in ls], "user": {"login": user},
            "assignees": [{"login": name} for name in assigned]}


class FakeGitHub:
    """Minimal in-memory implementation of the exact API surface used by reconciliation."""

    def __init__(self):
        self.issues = [issue(123, "Feature: Example", ls=("feature-request",), user="proposer")]
        self.labels = []
        self.pulls = []
        self.files = {}               # merge commit -> WORKPACKAGES.csv
        self.calls = []

    def pages(self, path):
        if path.startswith("/pulls?"):
            return iter(copy.deepcopy(self.pulls))
        return iter(copy.deepcopy(self.labels if path == "/labels" else self.issues))

    def call(self, method, path, body=None):
        self.calls.append((method, path, copy.deepcopy(body)))
        if method == "POST" and path == "/labels":
            self.labels.append(body)
            return body
        if method == "POST" and path == "/issues":
            created = issue(max(i["number"] for i in self.issues) + 1, body["title"], body["body"], body["labels"], assigned=body.get("assignees", ()))
            self.issues.append(created)
            return copy.deepcopy(created)
        if path.startswith("/contents/"):
            commit = path.partition("?ref=")[2]
            if commit not in self.files:
                raise f.PlanError(f"GitHub GET {path}: HTTP 404")
            return {"content": base64.encodebytes(self.files[commit].encode()).decode()}
        number = int(path.split("/")[2])
        selected = next(i for i in self.issues if i["number"] == number)
        if method == "GET":
            return copy.deepcopy(selected)
        if path.endswith("/assignees"):
            users = f.assignees(selected)
            users = users | set(body["assignees"]) if method == "POST" else users - set(body["assignees"])
            selected["assignees"] = [{"login": u} for u in sorted(users)]
        elif method == "PATCH":
            selected.update(body)
            if "labels" in body:
                selected["labels"] = [{"name": label} for label in body["labels"]]
        elif path.endswith("/comments"):
            return {}
        else:
            raise AssertionError((method, path, body))
        return copy.deepcopy(selected)


class PlanTests(unittest.TestCase):
    def test_graph_and_path_matching(self):
        plan = f.parse_plan(FEATURE, CSV)
        self.assertEqual(plan[B].dependencies, (A,))
        self.assertTrue(f.within("module/src/a.c", "module/src/"))
        self.assertFalse(f.within("module/src-other/a.c", "module/src/"))
        self.assertFalse(f.within("module/src/a.c.bak", "module/src/a.c"))

    def test_invalid_plans(self):
        bad = [CSV.replace(f"{A},Contract,,", f"{A},Contract,{B},"),
               CSV.replace(f"Implementation,{A},", "Implementation,F123-W99-A,"),
               CSV.replace("module/include/", "../elsewhere/"),
               CSV.replace("module/include/", "/tmp/a"),
               CSV.replace("module/include/", "module/*"),
               CSV + f"{A},Duplicate,,module/x,criterion,test\n",
               CSV.replace("R01,Fixture", "R01"),
               CSV.replace("R01,Fixture", ",Fixture")]
        for text in bad:
            with self.subTest(text=text), self.assertRaises(f.PlanError):
                f.parse_plan(FEATURE, text)

    def test_task_scope_uses_approved_paths_and_handoff(self):
        plans = {FEATURE: f.parse_plan(FEATURE, CSV)}
        branch = f"feature/{B}"
        body = f"Feature task: {B}\nTask issue: #124\n"
        report = f"docs/features/{FEATURE}/reports/{B}.md"
        f.check_scope(branch, body, ["module/src/a.c", report], plans)
        for paths in (["module/src/a.c"], ["module/src2/a.c", report]):
            with self.assertRaises(f.PlanError):
                f.check_scope(branch, body, paths, plans)
        with self.assertRaises(f.PlanError):
            f.check_scope(branch, body.replace(B, A), [report], plans)

    def test_design_scope(self):
        f.check_scope("design/F123", "Feature request: #123",
                      ["docs/features/F123/FEATURE.md"], {})
        with self.assertRaises(f.PlanError):
            f.check_scope("design/F123", "Feature request: #123", ["module/src/a.c"], {})


    def test_revision_impact_and_cosmetic_changes(self):
        old = f.parse_plan(FEATURE, CSV)
        cosmetic = f.parse_plan(FEATURE, CSV.replace("Contract,,", "Renamed,,"))
        self.assertEqual(f.revision_impact(old, cosmetic)["unchanged"], [A, B])
        revised = f.parse_plan(FEATURE, CSV.replace("R01,Fixture", "R01 amended,Fixture"))
        self.assertEqual(f.revision_impact(old, revised), {
            "new": [], "changed": [A], "dependent": [B], "unchanged": []})
        new = f.parse_plan(FEATURE, CSV + "F123-W03-A,Other,,module/other,Requirement,Tests\n")
        self.assertEqual(f.revision_impact(old, new)["new"], ["F123-W03-A"])
        self.assertEqual(f.revision_impact(old, new)["unchanged"], [A, B])
        # A new dependency added to an existing integration task invalidates only
        # that task and its consumers, not the independent accepted upstream.
        extended = f.parse_plan(FEATURE, CSV.replace(f"Implementation,{A},", f"Implementation,{A} F123-W03-A,")
                                + "F123-W03-A,Other,,module/other,Requirement,Tests\n")
        self.assertEqual(f.revision_impact(old, extended)["changed"], [B])
        self.assertEqual(f.revision_impact(old, extended)["unchanged"], [A])

    def test_explicit_revision_and_removal(self):
        lines = CSV.splitlines()
        text = lines[0] + ",revision\n" + lines[1] + ",2\n" + lines[2] + ",1\n"
        old = f.parse_plan(FEATURE, CSV)
        revised = f.parse_plan(FEATURE, text)
        self.assertEqual(f.revision_impact(old, revised)["dependent"], [B])
        with self.assertRaises(f.PlanError):
            f.revision_impact(revised, old)
        with self.assertRaises(f.PlanError):
            f.parse_plan(FEATURE, text.replace(",2\n", ",0\n"))
        with self.assertRaises(f.PlanError):
            f.revision_impact(old, {A: old[A]})

    def test_transitive_impact_and_unrelated_branches(self):
        old = f.parse_plan(FEATURE, CSV +
            f"F123-W03-A,Third,{B},module/third,Third criterion,Tests\n" +
            "F123-W04-A,Independent,,module/independent,Other criterion,Tests\n")
        updated_csv = CSV.replace("R01,Fixture", "Updated,Fixture")
        new = f.parse_plan(FEATURE, updated_csv +
            f"F123-W03-A,Third,{B},module/third,Third criterion,Tests\n" +
            "F123-W04-A,Independent,,module/independent,Other criterion,Tests\n")
        impact = f.revision_impact(old, new)
        self.assertEqual(impact["dependent"], [B, "F123-W03-A"])
        self.assertEqual(impact["unchanged"], ["F123-W04-A"])

    def test_revision_bump_prevents_contract_reuse_after_revert(self):
        old = f.parse_plan(FEATURE, CSV)
        changed = f.parse_plan(FEATURE, CSV.replace("R01,Fixture", "Updated,Fixture"))
        impact = f.revision_impact(old, changed)
        with self.assertRaisesRegex(f.PlanError, A):
            f.require_revision_bumps(old, changed, impact)
        lines = CSV.replace("R01,Fixture", "Updated,Fixture").splitlines()
        amended = f.parse_plan(FEATURE, lines[0] + ",revision\n" + lines[1] + ",2\n" + lines[2] + ",1\n")
        f.require_revision_bumps(old, amended, f.revision_impact(old, amended))
        reverted = f.parse_plan(FEATURE, CSV.splitlines()[0] + ",revision\n" + CSV.splitlines()[1] + ",3\n" + CSV.splitlines()[2] + ",1\n")
        f.require_revision_bumps(amended, reverted, f.revision_impact(amended, reverted))
        self.assertNotEqual(f.contract_fingerprints(old)[B], f.contract_fingerprints(reverted)[B])

    def test_fingerprint_order_and_acknowledgement(self):
        plan = f.parse_plan(FEATURE, CSV)
        fingerprint = f.contract_fingerprints(plan)[A]
        self.assertEqual(f.contract_fingerprints(dict(reversed(list(plan.items()))))[A], fingerprint)
        f.require_contract("Task contract: " + fingerprint, fingerprint)
        for body in ("", "Task contract: " + "0" * 64, "Task contract: " + fingerprint + "\nTask contract: " + fingerprint):
            with self.assertRaises(f.PlanError):
                f.require_contract(body, fingerprint)


class LifecycleTests(unittest.TestCase):
    def setUp(self):
        self.api = FakeGitHub()
        self.plans = {FEATURE: f.parse_plan(FEATURE, CSV)}

    def sync(self, event=None, plans=None):
        f.reconcile(self.api, self.plans if plans is None else plans, event or {})

    def approve(self):
        self.api.issues[0]["labels"].append({"name": "feature-approved"})

    def task(self, task):
        return f.find_marked(self.api.issues, f.task_marker(task))

    def comment(self, task, user, command):
        self.sync({"issue": {"number": self.task(task)["number"]},
                   "comment": {"body": command, "user": {"login": user}}})

    def pull(self, task, user, contract=None, plan=CSV, merged=True):
        """A closed PR as the list of pull requests shows it, not yet seen by the workflow."""
        number = 1000 + len(self.api.pulls)
        contract = contract or f.issue_contract(self.task(task))
        self.api.files[f"sha{number}"] = plan
        self.api.pulls.insert(0, {
            "number": number, "head": {"ref": f"feature/{task}"}, "user": {"login": user},
            "merged_at": f"2026-12-23T00:00:{number - 1000:02d}Z" if merged else None, "merge_commit_sha": f"sha{number}",
            "body": f"Feature task: {task}\nTask issue: #{self.task(task)['number']}\nTask contract: {contract}"})
        return self.api.pulls[0]

    def merge(self, task, user, contract=None, plan=CSV):
        """Merges a PR and runs the workflow. Returns its warnings."""
        self.pull(task, user, contract, plan)
        return self.output()

    def output(self):
        with contextlib.redirect_stdout(io.StringIO()) as out:
            self.sync()
        return out.getvalue()

    def test_complete_lifecycle_idempotent_and_dependencies(self):
        self.sync()
        self.assertEqual(len(self.api.issues), 1)
        self.approve()
        self.sync(plans={})
        self.assertEqual(len(self.api.issues), 2)
        self.assertIn("feature-design", f.labels(self.api.issues[0]))
        self.sync(plans={})
        self.assertEqual(len(self.api.issues), 2)
        self.sync()
        self.assertEqual(len(self.api.issues), 4)
        self.assertEqual(self.api.issues[1]["state"], "closed")
        self.assertIn("feature-task-ready", f.labels(self.task(A)))
        self.assertIn("feature-task-blocked", f.labels(self.task(B)))
        self.comment(B, "alice", "/claim")
        self.assertFalse(f.assignees(self.task(B)))
        self.comment(A, "alice", "/claim")
        self.comment(A, "bob", "/claim")
        self.assertEqual(f.assignees(self.task(A)), {"alice"})
        self.comment(A, "bob", "/release")
        self.assertEqual(f.assignees(self.task(A)), {"alice"})
        self.comment(A, "alice", "/release")
        self.assertFalse(f.assignees(self.task(A)))
        self.comment(A, "alice", "/claim")
        self.merge(A, "alice")
        self.assertEqual(self.task(A)["state"], "closed")
        self.assertIn("feature-task-ready", f.labels(self.task(B)))
        self.comment(B, "bob", "/claim")
        self.merge(B, "bob")
        self.assertIn("feature-review", f.labels(self.api.issues[0]))
        self.assertEqual(self.api.issues[0]["state"], "open")
        self.api.issues[0]["labels"].append({"name": "feature-accepted"})
        self.sync()
        self.assertEqual(self.api.issues[0]["state"], "closed")
        count = len(self.api.calls)
        self.sync()
        self.assertEqual(len(self.api.calls), count)

    def test_live_pr_guard_requires_approval_and_assignment(self):
        self.approve()
        self.sync()
        body = f"Feature task: {A}\nTask issue: #{self.task(A)['number']}\nTask contract: {f.issue_contract(self.task(A))}"
        with self.assertRaises(f.PlanError):
            f.check_authority(self.api, f"feature/{A}", body, "alice", self.plans)
        self.comment(A, "alice", "/claim")
        f.check_authority(self.api, f"feature/{A}", body, "alice", self.plans)
        with self.assertRaises(f.PlanError):
            f.check_authority(self.api, f"feature/{A}", body, "bob", self.plans)
        self.api.issues[0]["labels"] = [{"name": "feature-request"}]
        with self.assertRaises(f.PlanError):
            f.check_authority(self.api, f"feature/{A}", body, "alice", self.plans)

    def test_design_opt_in_assigns_proposer(self):
        self.approve()
        self.api.issues[0]["body"] = "### Can you lead the engineering design?\nYes, including with an LLM"
        self.sync(plans={})
        self.assertEqual(f.assignees(self.api.issues[1]), {"proposer"})
        f.check_authority(self.api, "design/F123", "Feature request: #123", "proposer", {})

    def test_wrong_author_and_premature_acceptance(self):
        self.approve()
        self.sync()
        self.api.issues[0]["labels"].append({"name": "feature-accepted"})
        self.sync()
        self.assertNotIn("feature-accepted", f.labels(self.api.issues[0]))
        self.comment(A, "alice", "/claim")
        self.assertIn("author not assigned", self.merge(A, "bob"))
        self.assertNotIn("feature-task-accepted", f.labels(self.task(A)))
        # and it does not stand in the way of the right one
        self.merge(A, "alice")
        self.assertIn("feature-task-accepted", f.labels(self.task(A)))

    def test_missed_runs_are_made_good(self):
        self.approve()
        self.sync()
        self.comment(A, "alice", "/claim")
        self.pull(A, "alice", merged=False)
        self.assertEqual(self.output(), "")
        self.assertNotIn("feature-task-accepted", f.labels(self.task(A)))
        # two merges before any run: B was assigned by hand, and its PR comes first in the list
        self.pull(A, "alice")
        self.task(B)["assignees"] = [{"login": "bob"}]
        self.pull(B, "bob")
        self.assertEqual(self.output(), "")
        for task in (A, B):
            self.assertIn("feature-task-accepted", f.labels(self.task(task)))
            self.assertEqual(self.task(task)["state"], "closed")
        self.assertIn("feature-review", f.labels(self.api.issues[0]))

    def test_merge_before_dependency_is_not_accepted(self):
        self.approve()
        self.sync()
        self.task(B)["assignees"] = [{"login": "bob"}]
        self.assertIn("before dependencies", self.merge(B, "bob"))
        self.assertNotIn("feature-task-accepted", f.labels(self.task(B)))

    def test_released_task_is_not_accepted_again(self):
        self.approve()
        self.sync()
        self.comment(A, "alice", "/claim")
        self.merge(A, "alice")
        # the maintainer takes the acceptance back: label, state and assignment
        self.task(A).update(state="open", labels=[{"name": "feature-task"}], assignees=[])
        self.assertEqual(self.output(), "")
        self.assertIn("feature-task-ready", f.labels(self.task(A)))

    def test_command_is_the_first_line(self):
        self.approve()
        self.sync()
        for text in ("please /claim", "/claimed", "", "\n", "> /claim\nno"):
            self.comment(A, "alice", text)
            self.assertFalse(f.assignees(self.task(A)), text)
        self.comment(A, "alice", "/claim\r\n\r\n---\r\n_Signature_")
        self.assertEqual(f.assignees(self.task(A)), {"alice"})

    def test_closed_without_acceptance_does_not_unlock(self):
        self.approve()
        self.sync()
        self.task(A)["state"] = "closed"
        self.sync()
        self.assertIn("feature-task-blocked", f.labels(self.task(B)))
        self.assertNotIn("feature-task-accepted", f.labels(self.task(A)))

    def test_no_spoofing_marker(self):
        self.approve()
        self.api.issues.append(issue(124, "Fake", f.task_marker(A), user="outsider"))
        self.sync()
        self.assertNotEqual(self.task(A)["number"], 124)
        self.assertEqual(len(self.api.issues), 4)

    def test_duplicate_markers_fail_explicitly(self):
        self.approve()
        self.sync()
        self.api.issues.append(issue(999, "Duplicate", f.task_marker(A)))
        with self.assertRaises(f.PlanError):
            self.sync()


    def accept_both(self):
        self.approve()
        self.sync()
        self.comment(A, "alice", "/claim")
        self.merge(A, "alice")
        self.comment(B, "bob", "/claim")
        self.merge(B, "bob")

    def test_revision_reopens_affected_tasks_and_rejects_stale_pr(self):
        self.accept_both()
        old_contract = f.issue_contract(self.task(A))
        numbers = [self.task(task)["number"] for task in (A, B)]
        revised = {FEATURE: f.parse_plan(FEATURE, CSV.replace("R01,Fixture", "Updated R01,Fixture"))}
        report = f.impact_report(FEATURE, f.revision_impact(self.plans[FEATURE], revised[FEATURE]),
                                 self.api.issues)
        self.assertIn("accepted — reopen", report)
        self.api.issues[0]["labels"].append({"name": "feature-accepted"})
        self.sync(plans=revised)
        self.plans = revised
        self.assertEqual([self.task(task)["number"] for task in (A, B)], numbers)
        for task in (A, B):
            self.assertEqual(self.task(task)["state"], "open")
            self.assertNotIn("feature-task-accepted", f.labels(self.task(task)))
        self.assertIn("feature-task-claimed", f.labels(self.task(A)))
        self.assertIn("feature-task-blocked", f.labels(self.task(B)))
        self.assertNotIn("feature-accepted", f.labels(self.api.issues[0]))
        self.assertEqual(f.assignees(self.task(A)), {"alice"})
        text = CSV.replace("R01,Fixture", "Updated R01,Fixture")
        self.assertIn("stale", self.merge(A, "alice", old_contract, text))
        # the first PR, edited after its merge to name the new contract, was still built on the old plan
        self.api.pulls[-1]["body"] = self.api.pulls[-1]["body"].replace(old_contract, f.issue_contract(self.task(A)))
        self.assertIn("stale", self.output())
        self.assertNotIn("feature-task-accepted", f.labels(self.task(A)))
        self.merge(A, "alice", plan=text)
        self.merge(B, "bob", plan=text)
        self.assertIn("feature-review", f.labels(self.api.issues[0]))
        count = len(self.api.calls)
        self.sync()
        self.assertEqual(len(self.api.calls), count)

    def test_stale_merge_during_revision_cannot_restore_acceptance(self):
        self.accept_both()
        revised = {FEATURE: f.parse_plan(FEATURE, CSV.replace("R01,Fixture", "Changed,Fixture"))}
        self.pull(B, "bob")
        self.plans = revised
        self.assertIn("stale", self.output())
        self.assertIn("feature-task-blocked", f.labels(self.task(B)))
        self.assertEqual(self.task(B)["state"], "open")
        self.assertIn("feature-implementation", f.labels(self.api.issues[0]))

    def test_additive_revision_preserves_acceptance_and_publishes_new_task(self):
        self.accept_both()
        revised = {FEATURE: f.parse_plan(FEATURE, CSV + f"F123-W03-A,New,{B},module/new,New requirement,Tests\n")}
        self.sync(plans=revised)
        self.assertIn("feature-task-accepted", f.labels(self.task(A)))
        self.assertIn("feature-task-accepted", f.labels(self.task(B)))
        self.assertIn("feature-task-ready", f.labels(self.task("F123-W03-A")))
        self.assertIn("feature-implementation", f.labels(self.api.issues[0]))

    def test_stale_issue_rejected_before_reconciliation(self):
        self.approve()
        self.sync()
        self.comment(A, "alice", "/claim")
        revised = {FEATURE: f.parse_plan(FEATURE, CSV.replace("R01,Fixture", "Changed,Fixture"))}
        token = f.contract_fingerprints(revised[FEATURE])[A]
        body = f"Feature task: {A}\nTask issue: #{self.task(A)['number']}\nTask contract: {token}"
        with self.assertRaisesRegex(f.PlanError, "revised task issue"):
            f.check_authority(self.api, f"feature/{A}", body, "alice", revised)

    def test_cosmetic_revision_keeps_acceptance(self):
        self.accept_both()
        renamed = {FEATURE: f.parse_plan(FEATURE, CSV.replace("Contract,,", "Renamed,,"))}
        self.sync(plans=renamed)
        self.assertEqual(self.task(A)["title"], A + ": Renamed")
        self.assertIn("feature-task-accepted", f.labels(self.task(A)))
        self.assertIn("feature-task-accepted", f.labels(self.task(B)))


if __name__ == "__main__":
    unittest.main()
