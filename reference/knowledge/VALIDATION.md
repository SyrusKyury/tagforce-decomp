# Consolidation validation (22 December 2026)

- The original master text SHA-256 matches the historical manifest exactly:
  `c6e61b32065f20aed1ec39b23e0e7803b8b8918593b0e4b7709d7107ead77348`.
  The original count is 20,690 logical lines (20,689 newline characters).
- All input ZIP members were checked by CRC before import. Original binaries and
  assets, vendor dependency files and card packages are omitted; the excluded
  member ledger records the reasons. Historical manifests may refer to those
  omitted files. The full historical KB v0.2 checksum set passes.
- `python3 03-function-library/tf1kb.py stats`: 2,488 records, 88 reviewed
  contracts, 9,424 evidence links. Compact function lookup for 0x48D74 returned
  reviewed FindEffectEntry, 25 evidence links.
- Synthetic current card reader suite: 16/16 tests passed.
- Synthetic current card mapper suite: 13/13 tests passed.
- Phase 6 operation IR: targeted + 50,000 randomized cases passed
  (19,162 accepted, 30,838 rejected).
- Phase 7 battle IR: targeted + 50,000 randomized cases passed
  (4,973 accepted, 45,027 rejected).
- Newly authored navigation links verified against retained files. A basic scan
  for common GitHub credential/private-key signatures found no matching files;
  this was not a comprehensive confidentiality audit.
- No new native binary analysis, PSP/PPSSPP runtime replay, current full game
  build, public redistribution review or exhaustive behavioral validation was
  performed during consolidation. The original KB itself states that some prior
  large archives were unresolved. Do not equate packaging with completeness of
  reverse engineering.

All numeric historical coverage is preserved with its source and revision.
