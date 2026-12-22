# LocatePhysicalCardKey

`libduel_eng:09f4a214` | `0xDEA14` | historical_original_mips

## Observed contract

Locate matching nine-bit physical key, field first then off-field arrays in native order; return packed coordinate or not-found sentinel 0x1000.

## ABI

physical key; result low byte player, next byte location, upper16 off-field index (battle fallback may be 0xFFFF).

## Writes and side effects

No writes described.

## Counterexamples and limits

Field excludes ID0; off-field counts do not independently exclude ID0. Empty battle snapshot with key0 can match. No blanket stale-key authentication.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_CONSTRUCTOR_AND_PROTOCOL.md`, lines 63–90 (## 142 — DEA14 locates by full physical9-bit key).
- Source SHA-256: `e399c14d03c5abf8cd889a71519ba88238b108e4ef5a70088065328adc396e4d`.
- Historical tests: tests/native_constructor_cases.py (131 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
