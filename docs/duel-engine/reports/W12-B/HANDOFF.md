# Handoff W12-B

- **Work ID and status:** W12-B, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#97.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W12-B`, starting SHA `10014865`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/bridge/header/{duel_api.h,duel_api_stub.c,test_duel_api.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** Seven session calls from DUEL-C-API.md as an opaque-handle header; plain structs with fixed widths and struct_size first; no bitfields/floats/bool/engine layouts; version check through W12-A negotiation; a stub validating every argument, returning DUEL_NOT_IMPLEMENTED
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. run_tests.py: 7 tests PASS, map (9,11), gcc strict only
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: wrong struct_size, null, reserved bits, bad player count, major mismatch, short buffer, empty handle
- **Tests not run and reasons:** the real engine behind the header (this part is the boundary only), JS/BigInt conversion test, C++ include test, second compiler, sanitizers, clang-format
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W12-C onward fill in the session behind this header
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
