# Handoff cdp-free-port

- **Work ID and status:** cdp-free-port, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#333.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/cdp-free-port`, starting SHA `eb61af1a`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/release/browser-solo/cdp_check.py, test_cdp_check.py.
- **Requirement IDs, test IDs and decision records:** follow-up of browser-upload; no decision record.
- **Evidence with revision, symbol, fixture and confidence:** observed: the CI job chromium failed twice on unrelated PRs: "OSError: Directory not empty" at the cleanup of the profile (fixed in #313) and "NOT RUN: Chromium did not open its debugging port" (run of PR #332, passed on rerun). The port was 9300 + pid % 500, which can be taken or reused on a busy runner. Inferred: the second failure is a port clash or a slow start; the cause is not proven.
- **Behavioral change or preserved invariant:** The debugging port is chosen by the system (bind to port 0) instead of derived from the process id. Nothing else changes.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** unittest test_cdp_check: OK (new: free_port); cdp_check.py with Chromium from the Playwright cache and emcc 7.0.5: all browser checks passed. Linux.
- **Expected and observed results, first divergence and reproduction steps:** The flake is intermittent; whether it is gone is only seen over several CI runs.
- **Tests not run and reasons:** repeated CI runs; the start of Chromium on a slow runner is still a 20 s wait.
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** If the check fails again with the same message, raise the wait for the port in cdp_check.py.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
