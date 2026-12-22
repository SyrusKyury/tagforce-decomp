#!/usr/bin/env python3
"""One-time branch hygiene: delete only frozen, independently proven merged refs."""
import argparse
import csv
import json
import os
from pathlib import Path
import subprocess
import urllib.request
import unittest

MANIFEST = Path(__file__).with_name("candidates.tsv")


def git(*args):
    """Run Git with argument boundaries intact."""
    return subprocess.check_output(["git", *args], text=True)


def remote_heads():
    """Return exact current remote ref OIDs."""
    return {ref: sha for sha, ref in (line.split() for line in git("ls-remote", "--heads", "origin").splitlines())}


def ancestor(sha):
    """Only proven ancestors of the freshly fetched main qualify."""
    return subprocess.run(["git", "merge-base", "--is-ancestor", sha, "origin/main"],
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0


def api(path):
    """Read PR metadata with the job's scoped token."""
    url = f"https://api.github.com/repos/{os.environ['GITHUB_REPOSITORY']}/{path}"
    request = urllib.request.Request(url, headers={"Accept": "application/vnd.github+json",
                                    "Authorization": "Bearer " + os.environ["GITHUB_TOKEN"]})
    with urllib.request.urlopen(request, timeout=30) as response:
        return json.load(response)


def open_refs(repo):
    """Protect every open PR head from this repository, regardless of author."""
    refs = set()
    for page in range(1, 1001):
        batch = api(f"pulls?state=open&per_page=100&page={page}")
        for pull in batch:
            head = pull["head"]
            if (head.get("repo") or {}).get("full_name") == repo:
                refs.add("refs/heads/" + head["ref"])
        if len(batch) < 100:
            return refs
    raise RuntimeError("Too many open PRs to verify safely")


def merged_pr_matches(pr, repo, ref, sha, is_ancestor):
    """Squash/rebase PRs qualify only with exact head and merged commit in main."""
    head, base = pr["head"], pr["base"]
    return (pr["merged"] is True and base["ref"] == "main" and
            (base.get("repo") or {}).get("full_name") == repo and
            (head.get("repo") or {}).get("full_name") == repo and
            "refs/heads/" + head["ref"] == ref and head["sha"] == sha and
            bool(pr.get("merge_commit_sha")) and is_ancestor(pr["merge_commit_sha"]))


def select(candidates, remote, protected, is_ancestor, check_pr):
    """Return a deletion lease only if the remote still equals the reviewed SHA."""
    selected, skipped = [], []
    for row in candidates:
        sha, ref, number = row["sha"], row["ref"], int(row["merged_pr"])
        if (not ref.startswith("refs/heads/") or ref == "refs/heads/main" or
                remote.get(ref) != sha or ref in protected):
            skipped.append(ref)
        elif is_ancestor(sha) or (number and check_pr(number, ref, sha)):
            selected.append((sha, ref))
        else:
            skipped.append(ref)
    return selected, skipped


def run(apply):
    """Fail closed on API errors; use a lease even after rechecking the remote."""
    repo = os.environ["GITHUB_REPOSITORY"]
    git("fetch", "origin", "main:refs/remotes/origin/main")
    with MANIFEST.open(newline="") as stream:
        candidates = list(csv.DictReader(stream, delimiter="\t"))
    remote = remote_heads()
    # Our own administration branch can only be removed after a normal merge.
    # Its SHA cannot be embedded in the commit that creates it.
    own_ref = "refs/heads/maintenance/branch-cleanup-once"
    if own_ref in remote:
        candidates.append({"ref": own_ref, "sha": remote[own_ref], "merged_pr": "0"})
    selected, skipped = select(candidates, remote, open_refs(repo), ancestor,
                               lambda n, ref, sha: merged_pr_matches(api(f"pulls/{n}"), repo, ref, sha, ancestor))
    print(f"Eligible: {len(selected)}. Skipped (already absent, changed, open or unproven): {len(skipped)}")
    for ref in skipped:
        print("SKIP", ref)
    if not apply or not selected:
        return
    leases = [f"--force-with-lease={ref}:{sha}" for sha, ref in selected]
    # GitHub branch protection remains authoritative. No bypass or force-update of main.
    result = subprocess.run(["git", "push", "--porcelain", *leases, "origin",
                             *[":" + ref for _, ref in selected]])
    remaining = remote_heads()
    deleted = [ref for _, ref in selected if ref not in remaining]
    print(f"Verified deleted: {len(deleted)} of {len(selected)}")
    if result.returncode or len(deleted) != len(selected):
        raise SystemExit("Some refs were not deleted; inspect the push output")


class CleanupTests(unittest.TestCase):
    def test_select_guards(self):
        names = ["main", "merged", "changed", "open", "unknown", "squash", "absent"]
        candidates = [{"ref": f"refs/heads/{n}", "sha": "a", "merged_pr": str(7 if n == "squash" else 0)}
                      for n in names]
        remote = {r["ref"]: r["sha"] for r in candidates[:-1]}
        remote["refs/heads/changed"] = "b"
        # Squash needs explicit proof, whereas ancestry can cover the first case.
        candidates[5]["sha"] = "c"
        remote["refs/heads/squash"] = "c"
        candidates[4]["sha"] = "d"
        remote["refs/heads/unknown"] = "d"
        selected, skipped = select(candidates, remote, {"refs/heads/open"}, lambda sha: sha == "a",
                                   lambda n, ref, sha: n == 7 and sha == "c")
        self.assertEqual(selected, [("a", "refs/heads/merged"), ("c", "refs/heads/squash")])
        self.assertEqual(len(skipped), 5)

    def test_pr_proof(self):
        repo = "owner/repo"
        pr = {"merged": True, "head": {"ref": "done", "sha": "a", "repo": {"full_name": repo}},
              "base": {"ref": "main", "repo": {"full_name": repo}}, "merge_commit_sha": "b"}
        self.assertTrue(merged_pr_matches(pr, repo, "refs/heads/done", "a", lambda sha: sha == "b"))
        self.assertFalse(merged_pr_matches(pr, repo, "refs/heads/done", "c", lambda sha: True))
        self.assertFalse(merged_pr_matches(pr, repo, "refs/heads/done", "a", lambda sha: False))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--apply", action="store_true")
    parser.add_argument("--selftest", action="store_true")
    args = parser.parse_args()
    if args.selftest:
        unittest.main(argv=[__file__])
    else:
        run(args.apply)
