# Handoff compile-js

- **Work ID and status:** compile-js, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#306.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/compile-js`, starting SHA `3e8101bb`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/content/compile-js/{compile_catalog.js,cli.js,test_compile_js.py}; duel/release/browser-solo (index.html folder modes, build_demo.py copies compile_catalog.js, cdp_check.py folder steps, tests)
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** The page compiles a picked card folder itself with the same rules and the same TFCC bytes as compile_catalog.py, so no Python is needed; the JS reader refuses what it does not support (strict TOML subset).
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. unittest in duel/content/compile-js: 9 OK (fixtures compile to the same 7131 bytes as Python; 30 mutations of a card each agree on accept/refuse and bytes; the hostile root of the malformed exercise agrees; folder-level rules agree: folding collisions, two artworks, bad UTF-8 script, CRLF scripts, unknown files, 9 scripts, 70 KB script, 70 entries, nested card; folder order independent; embedded schema and value tables equal the Python ones; SHA-256 equals hashlib for lengths 0..199). unittest browser-solo 11 OK. cdp_check.py in Chromium: picked card folder compiled in the page gives the native catalog transcript with 'compiled_here 23 cards'; a folder with an extra broken card still plays and lists 'refused broken'; earlier steps unchanged.
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: Refusal parity corpus (30 mutations, hostile root, folder rules); damaged/unsupported TOML (multi-line strings, inline tables, floats) is refused.
- **Tests not run and reasons:** The port is verified against Python on these corpora, not proven equal for all inputs; reasons are shorter than Python diagnostics; case folding is an approximation for non-ASCII file names; sanitizers n/a; Firefox and Safari were not driven; the cdp check is not in CI; macOS/Windows have not run the node-based suite on this part before the PR (CI will).
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Add the TOML features cards may need (multi-line strings) if authors hit the refusal; run cdp_check.py in CI when a Chromium is available.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
