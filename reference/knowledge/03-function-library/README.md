# TF1 Reverse Engineering Library — v0.2

Private contributor working library. Target: Tag Force 1 EU ULES-00600, original
libduel_eng SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
Upstream function index blob: `2fc6fd96499f26e013111b6567e15e6441432cd7`.
Do not treat this repository as a C++ decompilation or a replacement for upstream.

## What this release contains

- 2,488 indexed function entries, including 88 reviewed source contracts.
- 2,210 further structural associations, and 190 references requiring review.
- 296 original documents reopened and matched against the previous inventory SHA-256,
  with 15,778 sections indexed. Source documents are referenced, not bundled.
- 9,424 evidence links; 5,172 native pointer associations; 364 candidate enumerator rows.
- 7 reviewed layouts and 32 historical structured ABI source notes (not individually reviewed).
- Original event/callback/command tables from the private inventory, and a prioritized queue for future semantic review.

No native binary, raw disassembly file, dump, generated game code, original ISO,
or native test executable is included. This is a private working bundle: the
metadata and historical notes must be reviewed before public redistribution.
The historical tests were not run again in this session. Upstream names are proposals,
not recovered Konami symbols.

## Quick start (Python 3, standard library only)

```sh
python3 tf1kb.py stats
python3 tf1kb.py function 0x48D74
python3 tf1kb.py function libduel_eng:09eb4574 --compact
python3 tf1kb.py card 5799
python3 tf1kb.py event 0x3B
python3 tf1kb.py search "candidate" --reviewed
python3 tf1kb.py reviewed --topic selection
```

The `function` command returns all stored evidence links, registrations, native
event-site associations, direct relocated transfer links and the reviewed
contract where available. `card` expects the decimal external Card ID. `event`
searches labels, numeric event fields, sites and boundary names in the imported
census; command IDs and event IDs are **not interchangeable**. Direct transfer
links do not cover every call or establish a complete call graph.

## Files

| File | Purpose |
|---|---|
| `functions.jsonl` | Canonical per-function records |
| `function_index.csv` | Compact human-readable function index |
| `reviewed/` | English function dossiers and machine-readable reviewed contracts |
| `native_layouts_reviewed.json` | Seven native structures with limits and source references |
| `structured_abi_source_notes.jsonl` | Historical structured assertions; not new verified contracts |
| `sources.jsonl`, `source_sections.jsonl` | Source archive/member coordinates, hashes and section locators |
| `tables/` | Original inventory metadata and structured associations |
| `proposed_functions.csv` | Candidate rows for upstream import_names.py |
| `proposed_names_by_id.json` | Candidate names keyed directly by upstream ID |
| `merge_names_preview.py` | Read-only comparison by default; optional new merged file, existing names preserved |
| `next_review_queue.csv` | Remaining work, ranked by association/reference counts, not correctness or effort |
| `SUMMARY.json` | Counts and validation boundaries |

## Evidence discipline

`source_contract_reviewed` = source report read, paraphrased into an explicit
bounded contract; not new native execution and not a completed swap.
`structural_association_only` = an address/role linkage from the inventory,
not a semantic description of the entire function.
`reference_requires_review` = source reference or candidate needing qualification.
For the reviewed contract, `historical_original_mips` means the cited prior report
describes original-instruction execution; controlled leaves and limitations
remain binding. `historical_static_abi` means the cited source describes static
analysis, not original-code execution in that contract.

Citations give the exact archive member, lines and SHA-256 for the main reviewed
source. Some tests combine multiple function bodies; counts in individual
dossiers are historical counts, not independent new test totals.

## Public contribution workflow

Review each proposed name and contract against the current upstream tree,
secondary entry points, existing symbols and claims. `import_names.py` writes
its output database wholesale; do not run it on this partial CSV alone against
the live repository. Compare against the actual upstream names first:

```sh
python3 merge_names_preview.py /path/to/data/names.json
```

Optionally add `--out /path/to/proposed-merged-names.json` to create a new file.
This helper preserves existing entries; conflicting names require human review.
Use the upstream `tfdecomp.py` build/static/session verification workflow for any
actual C++ swap. Do not equate imported names with decompiled functions.

## Source and coverage limitations

Historical handoffs and current root documents were recovered and checked against
the previously generated file manifest. The accessible current snapshot ZIP copy
was truncated at a later member; its required root documents and reviewed test
sources were recovered, and all 296 indexed document hashes match. This does
not certify every byte or every member of that ZIP. The missing large historical
archives described in the first inventory remain unresolved. No new PPSSPP,
Unicorn, C++ build or upstream claim was executed. No remote writes occurred.

## Regional comparison and verification policy (v0.2)

The upstream US–EU crosswalk is a machine-generated reference, not a byte
comparison or proof of a correct EU C++ swap. Its blob SHA is
`e2fa6a97bc706a32f405f9fae5f59c05b6024156` (2026-12-13 report).
Of 2,463 indexed EU duel-engine functions, 1,541 are EXACT_LAYOUT and
922 are not (256 STRONG_EQUIVALENT, 434 PROBABLE, 13 RELATED_ONLY,
219 UNPAIRED). Among 88 reviewed historical EU contracts, 43 are exact
and 45 non-exact. Both groups remain in scope. Prioritize non-exact
where independent EU evidence adds value; use reviewed exact contracts
to help verify implementation and edge cases. No row implies a finished
swap or a current claim.

- `regional_function_crosswalk.csv`: all indexed duel-engine entries.
- `regional_priority_queue.csv`: non-exact priority queue.
- `regional_exact_review_queue.csv`: exact entries; retained for independent EU verification.
- `regional_reviewed_contracts.csv`: all 88 reviewed contracts.
- `command_namespace_crosswalk.csv`: historical main FIFO opcodes and
  separately scoped deferred resolver commands. Numeric opcodes alone
  do not identify their namespace; interior handler sites are not swap starts.

```sh
python3 tf1kb.py region NON_EXACT --reviewed
python3 tf1kb.py region EXACT_LAYOUT --reviewed
python3 tf1kb.py command 0x19
```

US GPL-3.0 material is reference-only under the upstream MIT contribution
policy. The library's regional class is not a permission to copy code.
Use the EU generated code locally as the authority, check live claims before
starting, and validate both exact and non-exact swaps using the upstream
static/build/session checks. The live Pages endpoints could not be retrieved
during the final check; the repository snapshot and regional report can lag
the website. Recheck status before claiming. No upstream writes performed.
