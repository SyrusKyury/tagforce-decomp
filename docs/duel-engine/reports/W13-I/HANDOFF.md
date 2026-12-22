# Handoff W13-I

- **Work ID and status:** W13-I, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#276.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W13-I`, starting SHA `3ebfe93a`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/import/art/art.py, test_art.py
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** set_artwork validates a PNG or JPEG structurally (CRCs, IHDR, IDAT/IEND, JPEG frame and scan, size and dimension bounds) and replaces artwork.* atomically; the logical hash (card.toml canonical + *.lua bytes, no artwork or clips) is unchanged by an art change; a refused image, a non-card folder and a crash leave the folder as it was (a crash between removing the old art and placing the new leaves no art, never two files); neighbors untouched; the content scan still finds the card
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. cd duel/import/art && python3 -B -m unittest -v test_art -> 11 tests OK
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: truncated, bad CRC, empty, text, GIF, WebP, animated PNG, data after IEND, 9000 px, JPEG without scan, cut JPEG, oversized, non-bytes, non-card folder, crash while writing, ordinary failure, removal
- **Tests not run and reasons:** no real artwork from a game database (none exists in the repository); animated formats, GIF and WebP refused until a verified decoder part; the Python probe is not the C media worker and is not a decoder; U-W13I-1: card_paths.check_folder treats two artwork files as an ERROR that rejects the whole card, while contract C04 says ambiguous art should be ignored with the card kept: not changed here (W04-C is accepted), module avoids creating the case; not wired into wasm
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W13-J reset and reimport
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
