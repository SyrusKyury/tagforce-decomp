# InitializeNativeCandidateSelection

`libduel_eng:09eb28f0` | `0x470F0` | historical_original_mips

## Observed contract

Store selection owner and argument, clear bounded initial storage, reset/enumerate candidate list, then take UI/transport route according to native state.

## ABI

Owner and selection argument; tested 0x2C route.

## Writes and side effects

0x10D8DC/0x10D8E0/0x10D8E4; candidate count and arrays.

## Counterexamples and limits

Observed clearing lengths 512/256 bytes, not entire allocation. UI completion and other modes untested.

## Dependencies

`libduel_eng:09f243c8`, `libduel_eng:09f62e44`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_SELECTION_OPERANDS_AND_FIFO.md`, lines 71–92 (## 191 — actual initializer and catalog callback:12 cases).
- Source SHA-256: `0033657e52b98b5df4e2741451b3b3813f5ae2b138234bd5bf554eca058c2185`.
- Historical tests: tests/test_native_g1_selection_initializer_mips.py (12 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
