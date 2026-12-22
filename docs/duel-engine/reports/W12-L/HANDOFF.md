# Handoff W12-L

- **Work ID and status:** W12-L, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#272.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W12-L`, starting SHA `4230cc6e`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/bridge/tag/duel_tag.{h,c}, test_duel_tag.c, CSVs
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** tag_play runs a four-player, two-team duel through zones, legal list, baseline AI, duel_submit, journal, recorded RNG and duel_damage; the participant alternates inside each team (rotation event every turn from turn 3); hands stay private (no foreign hand choice in any decision); team life points; every decision's five roles validated by teams_roles_validate; replay twice identical (T19 shape)
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 run_tests.py: 10 tests PASS, mapping (23,23); 20 seeds finish with rotations, team results, partner attacks
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: invalid arguments, turn limit, role validation counted (0 errors), foreign hand choices counted (0), rotation event contents, chooser of each decision event
- **Tests not run and reasons:** sanitizers; U-W12L-1 (Q01 open): TF1 sharing rules at a partner rotation are NOT verified: A1 life points per team, A2 deck-out loses for the team, fields per player but usable by the team are engineering stand-ins; Tag promotion stays blocked on evidence; no comparison with an original capture; deck-out branch not reached by tested seeds; local journal kinds 40-47 not mapped to trace kinds; not wired into wasm
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W13-F normal-monster family import
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
