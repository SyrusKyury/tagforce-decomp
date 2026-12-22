# Handoff card-effect-donor-id

- **Work ID and status:** card-effect-donor-id, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#316.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/card-effect-donor-id`, starting SHA `eb61af1a`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** src/libduel_eng/card_desc.c (under #ifndef __MWERKS__), docs/game-cards.md.
- **Requirement IDs, test IDs and decision records:** extends the card-patch format with an optional original-effect.txt; no decision record. Product decision delegated by the maintainer (blanket authorization of 2026-12-22).
- **Evidence with revision, symbol, fixture and confidence:** observed: table d1 holds id 4546 (Skelengel) with resolve 0x0887F8E4 (duel_0887F8E4, src/libduel_eng/effects_p.c), a shared handler that does `switch (a->id)` with cases such as 0x11C2 (= 4546) setting the number of cards n. With a custom id the switch would fall to its default. Inferred: other handlers behave alike.
- **Behavioral change or preserved invariant:** duel_card_desc also writes the donor number into a->id, not only the lookup, so the handlers see the donor. Cards without a donor and the game cards get their own number back: a->id is unchanged for them.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** make host-check: 0 files fail; wasm_link.py: 0 undefined, 0 duplicate; make wasm-web OK. Linux, emsdk 7.0.5.
- **Expected and observed results, first divergence and reproduction steps:** Install build/volpe-pescatrice.zip (donor 4546), flip the card in a duel: a draw prompt should appear. Not observed.
- **Tests not run and reasons:** libduel_eng does not run in the tests/game-cards harness, so the substitution has no automated test; make MODULE=libduel_eng check not run (.venv/bin/splat missing); a duel with the ISO not run.
- **Dependencies, conflicts and blockers:** fixes #318, which only changed the search.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Try the Volpe Pescatrice with the game; report Save report if nothing happens.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
