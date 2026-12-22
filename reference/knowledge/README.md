# Tag Force 1 · Duel and card research knowledge base
**Consolidated 22 December 2026 — research handoff for maintainers, engineers and LLM collaborators**

This collection transfers the available historical reverse-engineering knowledge and
the current engineering work on the duel and card-data modules. It is an offline
research library, not a game distribution or a claim that the engine is fully understood.

**Start with [STUDY-GUIDE.md](STUDY-GUIDE.md).** It explains the architecture,
the study order, evidence boundaries and the exact files to consult. The original
historical notes are preserved in their original languages (Italian and English);
the new navigation and explanations are in English.

## Contents

| Folder | Contents |
|---|---|
| [01-historical-master](01-historical-master/) | Complete original 20,690-line master synthesis and cumulative historical appendix through R6.27, with original manifest |
| [02-revision-deltas](02-revision-deltas/) | Earlier field/selection/cost/registry research, R6.28–R6.33 corrections, Phase 6 operation rule engine and Phase 7 battle static closure and deferred experiments |
| [03-function-library](03-function-library/README.md) | Searchable EU function library v0.2, 2,488 entries with evidence tiers and 88 reviewed contracts |
| [04-inventory](04-inventory/MASTER_LIST.md) | Contribution inventory, ABI, address, callback, event, source and test indexes |
| [05-crosswalk](05-crosswalk/README.md) | EU function/callback/event mapping to contribution work |
| [06-historical-handoff](06-historical-handoff/) | 15 December handoff with historical research, test sources, logs and checkpoint, retaining document/member coordinates |
| [07-mod-5G10.67](07-mod-5G10.67/) | Earlier user-created TF1Effects SDK research and reproducibility sources |
| [08-mod-2026-12-21](08-mod-2026-12-21/) | Later TF1Effects research, native-event matrix, Lua contracts, parallel investigations, tests and tooling |
| [09-engineering-v1.1](09-engineering-v1.1/) | Dated engineering design v1.1; superseded where newer repo documents differ |
| [10-current-fork](10-current-fork/docs/duel-engine/README.md) | Pinned current fork documentation, portable duel modules, tests, research reference and engineering workflow |
| [11-portability-reference](11-portability-reference/) | Historical host-width audit |

## Quick questions

- **What's in the card database?** [CARD-DATABASE.md](10-current-fork/docs/duel-engine/CARD-DATABASE.md) and [formats.md](10-current-fork/docs/formats.md).
- **What do native effect callbacks do?** Read master synthesis sections 9–18, the [function library](03-function-library/README.md), and the [effect ABI](08-mod-2026-12-21/docs/TF1_EFFECT_ABI.md).
- **Which native events are understood?** [Census 5G10.817](08-mod-2026-12-21/docs/CODEX_HANDOFF/NATIVE_EVENT_CENSUS.md) and its CSV.
- **How do we design new capabilities safely?** [Migration strategy](10-current-fork/docs/duel-engine/MIGRATION-STRATEGY.md), [contracts](10-current-fork/docs/duel-engine/CONTRACTS.md) and [contribution framework](10-current-fork/docs/engineering/CONTRIBUTION-FRAMEWORK.md).
- **How do I validate one function?** The 88 dossiers in [03-function-library/reviewed](03-function-library/reviewed/) identify source excerpts and test evidence. Follow the [evidence policy](STUDY-GUIDE.md#evidence-and-precedence) before changing code.

## Evidence and integrity

[SNAPSHOT.json](SNAPSHOT.json) records the exact fork SHA and corpus counts.
[SOURCE-MANIFEST.csv](SOURCE-MANIFEST.csv) records the original source/member and
SHA-256 for each retained item. [EXCLUDED-MEMBERS.csv](EXCLUDED-MEMBERS.csv)
lists filtered entries and expanded nested archives. [SHA256SUMS](SHA256SUMS)
covers the delivered files. Run `sha256sum -c SHA256SUMS` from this directory
on Linux (or use [verify_archive.py](verify_archive.py) with Python 3).

The off-repository master file is byte-identical to its original manifest. Other
source files are preserved as available, not silently rewritten. Some archived
documents link to files absent from this research export, including excluded binaries,
build dependencies, card packages and earlier archives; use the original source
or a lawful local copy where required. Historical status and scripts are not current
working instructions. Nested source ZIPs are expanded into `.zip.contents`.

**Distribution note:** This is the requester's working research archive. It includes
historical private handoffs, source notes, test logs and numeric mappings. Review
the rights, content, identifiers and technical claims before public redistribution.
No original or patched PRX, ISO, executable, game artwork or extracted game resource
directory is bundled. The archive is not intended to reconstruct the original game
or provide its proprietary assets. No repository write was performed to create it.
