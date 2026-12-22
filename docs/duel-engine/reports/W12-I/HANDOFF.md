# Handoff W12-I

- **Work ID and status:** W12-I, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#241.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W12-I`, starting SHA `e1358593`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/bridge/rebind/{duel_rebind.h,duel_rebind.c,test_duel_rebind.c,deps.txt,run_tests.py,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** A rebind claim made in idle, building or resolving chain state is stored with that state and never changes the active manifest; rebind_start_next applies pending claims once through prov_resolve only when negotiate() agrees; an incompatible start keeps everything pending; rejected claims keep the provider's reason; a claimant id is used once
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 run_tests.py in duel/bridge/rebind: 7 tests PASS, mapping (5,16), gcc strict only
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: requests in all three chain states, apply-once, incompatible agreement then compatible, stale/competing rejections, duplicate claimant, claims after a start wait for the next, bounds, NULL
- **Tests not run and reasons:** sanitizers; the chain is only read for its state (no real chain resolution is run against a binding); compatibility is the API version/capability agreement only, not a catalog or script digest check (U-W12I-1); T02 full scenario (isolated candidate then rebind during a chain, committing provider) needs the rules layer wired
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W12-J: per-effect binding verification uses the manifest produced here
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
