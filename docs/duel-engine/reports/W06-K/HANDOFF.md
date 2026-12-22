# Handoff W06-K

- **Work ID and status:** W06-K, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#123.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W06-K`, starting SHA `5ec943a1`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/lua/malicious/{lua_malicious.h,lua_malicious.c,test_lua_malicious.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** Guards for string.rep, table.move and string.find/match/gmatch/gsub (limits MALG_*), installed per sandbox; 32 fixtures (loops, recursion, string/table growth, oversized error, nesting, forbidden access, pattern backtracking) each with an exact expected status. Found by probe: before the guards a 12-quantifier pattern ran over 20 s and string.rep('',2e9) 4.5 s, table.move 2e9 never ended; the instruction hook cannot stop library-side loops.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/lua/malicious/run_tests.py: 6 tests pass, map (6,12); fixture run takes 0.04 s total
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: boundaries exact (65536/65537, 512/513 subject, 2/3 quantifiers, 64/65 pattern), back-references, bad arguments, tiny memory limit, error text cut
- **Tests not run and reasons:** sanitizers, wasm/browser, static analysis; pattern guard is conservative (counts quantifier characters inside classes and escapes, so some legal patterns are refused); other library loops (e.g. utf8, table.sort with huge arrays within memory) were probed only lightly; not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Install malg_install in the sandbox factory at integration (with det_install and register); use a fresh sandbox per script file
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
