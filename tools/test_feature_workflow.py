"""Offline regression tests for feature planning and issue automation."""
import copy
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
        self.calls = []

    def pages(self, path):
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

    def merge(self, task, user):
        self.sync({"pull_request": {"merged": True, "head": {"ref": f"feature/{task}"},
                                   "user": {"login": user},
                                   "body": f"Feature task: {task}\nTask issue: #{self.task(task)['number']}"}})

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
        body = f"Feature task: {A}\nTask issue: #{self.task(A)['number']}"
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
        with self.assertRaises(f.PlanError):
            self.merge(A, "bob")
        self.assertNotIn("feature-task-accepted", f.labels(self.task(A)))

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


if __name__ == "__main__":
    unittest.main()
