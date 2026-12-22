# Handoff card-desc-test

- **Work ID and status:** card-desc-test, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#322.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/card-desc-test`, starting SHA `eb61af1a`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** tests/game-cards (build.py, check.js, test_game_cards.py, new desc.c), docs/game-cards.md. No production code changed.
- **Requirement IDs, test IDs and decision records:** extends the card-patch format with an optional original-effect.txt; no decision record. Product decision delegated by the maintainer (blanket authorization of 2026-12-22).
- **Evidence with revision, symbol, fixture and confidence:** observed: table d1 holds id 4546 (Skelengel) with resolve 0x0887F8E4 (duel_0887F8E4, src/libduel_eng/effects_p.c), a shared handler that does `switch (a->id)` with cases such as 0x11C2 (= 4546) setting the number of cards n. With a custom id the switch would fall to its default. Inferred: other handlers behave alike.
- **Behavioral change or preserved invariant:** Test only: pins the invariant of #320 (a card of the player with a donor gets an entry through the donor, its condition runs and the action carries the donor number; cards of the game and cards without a donor are untouched; no file borrows nothing).
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** python3 -m unittest discover -s tests/game-cards: 2 OK (12 checks). Mutation: with the a->id line removed the new check fails (4011 !== 4546); file restored. Linux, emsdk 7.0.5.
- **Expected and observed results, first divergence and reproduction steps:** Observed as above. The tables here are synthetic (ids 4000 + 3 i), not the game data.
- **Tests not run and reasons:** The game handlers themselves (the real tables of libduel_eng) and a real duel: not run.
- **Dependencies, conflicts and blockers:** none; follows #320.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** None for the test; the real duel check stays with the maintainer.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
