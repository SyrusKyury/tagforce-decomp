# Handoff W12-K

- **Work ID and status:** W12-K, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#270.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W12-K`, starting SHA `3cb57344`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/bridge/solo/duel_solo.{h,c}, test_duel_solo.c, CSVs
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** solo_play runs a whole two-player duel with a synthetic rules subset through the real layers (zones, legal list, baseline AI, duel_submit, journal, recorded RNG, duel_damage); same SoloConfig gives identical journal, legal-action digest, RNG cursor and result (T01 shape); the AI generators never move the duel cursor (19 draws per deck, all shuffle)
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 run_tests.py: 9 tests PASS, mapping (18,18); 30 seeds: every duel ended on life points in 6 to 29 turns
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: invalid arguments, max_turns 0 and above limit, empty deck loss path present but not reached by the tested seeds, turn-limit result
- **Tests not run and reasons:** sanitizers; Tag Duel is W12-L; U-W12K-1: rules are a synthetic subset, not TF1 (no tribute, set, spells, traps, chains, position change); no comparison with any original capture; the deck-out branch is implemented but no test seed reaches it; journal kinds 30-36 are local codes not mapped to the trace kinds table; not wired into wasm
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W12-L Tag Duel
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
