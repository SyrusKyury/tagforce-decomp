# Handoff W03-C

- **Work ID and status:** W03-C, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#57.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W03-C`, starting SHA `dcee57c2`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** added `duel/core/state/zones/` (C17 header and source, tests, inventory, function-test map, runner, deps) and this handoff.
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** an instance is in exactly one zone or none; a move either completes or restores the card at its exact previous position (the legacy take-then-put loses a card when the put is refused); a full audit function checks the invariant.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. `cd duel/core/state/zones && python3 run_tests.py` → 14 tests PASS, 'Verified functions and links: (16, 29)'; gcc 15.2 strict flags; verify_spec and verify_design pass.
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: occupied and out-of-range slots, full pile, already placed, unknown and zero instances, bad zones, refused move restores the table byte for byte, move inside one zone, corrupted tables detected, 5000 random operations keep the invariant.
- **Tests not run and reasons:** sanitizers (runtime libraries missing), static analysis, clang-format, WASM build, a second compiler; zone kinds beyond the eight listed (for example overlay or equip links) are not modeled here.
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W03-D (ownership and control), W03-G (snapshots) and W03-H (views) once accepted.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
