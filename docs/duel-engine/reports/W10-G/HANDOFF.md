# Handoff W10-G

- **Work ID and status:** W10-G, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#146.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W10-G`, starting SHA `75181a85`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/ai/hidden/{ai_hidden.h,ai_hidden.c,test_ai_hidden.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** ai_ask_instance and ai_ask_token answer only about what the observation lists; a hidden card, an invented id, zero and a damaged observation all give the same AIQ_DENIED with zeroed fields; probing 2000 ids finds exactly the 3 visible cards; a token answers with its place and the visible instance only (0 when hidden)
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/ai/hidden/run_tests.py: 5 tests pass
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: hidden vs absent vs zero vs max id identical, own deck denied, unknown tokens, null and damaged observation
- **Tests not run and reasons:** sanitizers, wasm, static analysis; no timing measurement (the loops are linear in the observation size and independent of hidden content by construction, not measured); not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W10-H: permutation test over many setups using ai_observe plus this probe
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
