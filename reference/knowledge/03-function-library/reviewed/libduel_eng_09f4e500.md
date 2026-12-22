# FindPreferredAvailableMonsterSlot

`libduel_eng:09f4e500` | `0xE2D00` | historical_original_mips

## Observed contract

Query availability in original order [2,3,1,4,0]; return first valid index or 0xFFFFFFFF.

## ABI

player; return slot or 0xFFFFFFFF.

## Writes and side effects

No writes described.

## Counterexamples and limits

Not a card-specific summon legality check.

## Dependencies

`libduel_eng:09f4e2c4`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_CONSTRUCTOR_AND_PROTOCOL.md`, lines 56–62 (## 141 — native slot preference is not left-to-right).
- Source SHA-256: `e399c14d03c5abf8cd889a71519ba88238b108e4ef5a70088065328adc396e4d`.
- Historical tests: tests/native_constructor_cases.py (64 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
