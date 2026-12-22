# Handoff ambiguous-art-warning

- **Work ID and status:** ambiguous-art-warning, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#310.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/ambiguous-art-warning`, starting SHA `e3cfdba4`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/content/paths/card_paths.py (+test), duel/content/compile-js/compile_catalog.js, duel/import/art/art.py (+test), duel/content/patch-js/test_card_patch.py, duel/release/limits/limits.py and LIMITS.md.
- **Requirement IDs, test IDs and decision records:** contract C04 (CONTRACTS.md: reject ambiguous art and preserve gameplay); closes unknown U-W13I-1 of W13-I.
- **Evidence with revision, symbol, fixture and confidence:** the build output above; log excerpt supplied by the maintainer. No game data committed.
- **Behavioral change or preserved invariant:** More than one artwork, summon clip or attack clip in a card folder is now a warning: none of that kind is used and the card (card.toml, scripts) stays. Before, the whole card was rejected. Errors for traversal, links, collisions, missing card.toml, ambiguous script keys and size limits are unchanged. The Python and JS implementations still agree byte for byte.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** python3 -B -m unittest discover in duel/content/paths (13 -> 14 tests), compile-js (9), scan, recovery, compile, patch-js (18), duel/import/art (11), duel/release/malformed (7), limits (8), browser-solo (17), fixture-card: all OK on Linux, Python 3.13, node.
- **Expected and observed results, first divergence and reproduction steps:** A folder with artwork.png and artwork.jpg now yields the card with a warning in the scan, the Python compiler and the JS compiler (same bytes).
- **Tests not run and reasons:** The full matrix run (CI does it); card_patch.js has no code of its own for this rule, it follows compile_catalog.js.
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Show the warning text in the page next to the refused list, if wanted; no other follow-up required.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
