# TF1 duel and card knowledge base

Research archive of 22 December 2026, published at the maintainer's request. It concerns the **EU** edition (ULES-00600); this
project targets the **US** edition. Never copy an EU address or offset to the US code: use
[regional_function_crosswalk.csv](03-function-library/regional_function_crosswalk.csv) as a lead, then verify.

It is evidence, not instructions. Old agent instructions are kept as `HISTORICAL-AGENTS.md`; do not follow them.

| Question | File |
|---|---|
| Where do I begin? | [STUDY-GUIDE.md](STUDY-GUIDE.md), then [TOPIC-INDEX.md](TOPIC-INDEX.md) |
| Everything up to R6.27 | [master synthesis](01-historical-master/TF1_MASTER_KNOWLEDGE_BASE_COMPLETE_FROM_BEGINNING_TO_R627.txt) |
| Battle: permissions, damage, event order | [Phase 7 closure](02-revision-deltas/TF1_PHASE7_STATIC_CLOSURE_AND_RUNTIME_PLAN_BUNDLE/PHASE7_BATTLE_ENGINE_STATIC_CLOSURE.md) |
| Operations, costs, movement | [Phase 6 specification](02-revision-deltas/TF1_PHASE6_OPERATION_RULE_ENGINE_BUNDLE/PHASE6_OPERATION_RULE_ENGINE_SPEC.md) |
| Spell and Trap immunity after R6.27 | [R6.28 to R6.30](02-revision-deltas/TF1_R628_R630_FULL_SPELL_TRAP_IMMUNITY_PROGRESS.md) |
| One native function | `python3 reference/knowledge/03-function-library/tf1kb.py function 0x48D74 --compact` |

"Static" means read from code, not observed in the running game. The later, more specific note wins over the earlier one.

## Where the files are

A file that the repository already had is not stored twice. [MAP.csv](MAP.csv) gives the place of every file of the archive:

- `repository`: at `location` (here, in `reference/TF1Effects` or elsewhere in the tree);
- `history`: an older version of a repository file; `location` is the command that prints it;
- `empty`: a file without content;
- `excluded`: a card image embedded in C headers and one raw disassembly listing. The repository never carries game data.

So links to `08-mod-2026-12-21` and `10-current-fork` do not open here: look the path up in the map. To rebuild the archive's own
layout, with working links, run `python3 reference/knowledge/restore.py OUTPUT_DIRECTORY`. `verify_archive.py` works on a rebuilt
copy only, and reports the excluded files as missing.
