# AppendPackedCardRef

`libduel_eng:09f0e618` | `0xA2E18` | historical_original_mips

## Observed contract

Append a packed halfword at context+8+2*old operand count; increment byte +7.

## ABI

Observed packing: owner low1, zone low4, key low9.

## Writes and side effects

Context operand array and byte +7.

## Counterexamples and limits

Helper lacks a demonstrated independent bound check.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_SELECTION_OPERANDS_AND_FIFO.md`, lines 27–51 (## 189 — operand storage and request wrapper:144 cases).
- Source SHA-256: `0033657e52b98b5df4e2741451b3b3813f5ae2b138234bd5bf554eca058c2185`.
- Historical tests: tests/test_native_g1_selection_operand_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
