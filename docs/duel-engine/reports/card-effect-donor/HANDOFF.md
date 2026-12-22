# Handoff card-effect-donor

- **Work ID and status:** card-effect-donor, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#316.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/card-effect-donor`, starting SHA `eb61af1a`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** include/host_cards.h, platform/pc/cards.c, src/libduel_eng/card_desc.c (under #ifndef __MWERKS__), platform/web/ui/lib/game_cards.js, duel/content/patch-js/card_patch.js and cli.js (+test), tests/game-cards (+test), docs/game-cards.md.
- **Requirement IDs, test IDs and decision records:** extends the card-patch format with an optional original-effect.txt; no decision record. Product decision delegated by the maintainer (blanket authorization of 2026-12-22).
- **Evidence with revision, symbol, fixture and confidence:** observed: the four effect tables (duel_desc_main/1/2/3 at 0x08907FB4, 0x0890C76C, 0x0890F214, 0x08910294) are sorted by ids 4022..6956, the same numbering as the card numbers; duel_card_desc (0x0884E2xx) searches them by a->id. Inferred: a handler of the donor resolves for another card number. Unknown: whether handlers that read the card number behave.
- **Behavioral change or preserved invariant:** A card of a patch with original-effect.txt (4000..6956) has its effect looked up under the game card number; every other card, and a card without the file, keeps its own number. host_card_effect_donor returns the same number for the game cards, 0, negatives, numbers above 8191 and invalid donors.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** python3 -m unittest discover -s tests/game-cards: 2 OK (11 checks, new: donor, no donor, out of range donors, the game cards, no file); duel/content/patch-js new test OK and the file 19 OK; wasm_link.py: 0 undefined, 0 duplicate; make wasm-web OK. Linux, clang/wasm-ld from emsdk 7.0.5, node.
- **Expected and observed results, first divergence and reproduction steps:** Install a patch whose card folder has original-effect.txt with a simple monster effect; the duel should run that effect for the card. Not observed.
- **Tests not run and reasons:** make MODULE=libduel_eng check: not run (.venv/bin/splat missing on this host); the change is under #ifndef __MWERKS__ like dk_parts.c and gim.c. The effect in a real duel with the ISO: not run (no way to drive the game headless here).
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Try a simple donor with the game and report the Save report; then decide whether the editor gets a field for it.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
