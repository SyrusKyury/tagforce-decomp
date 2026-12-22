# EnqueueSelectedOperandCommand

`libduel_eng:09f2fdc8` | `0xC45C8` | historical_original_mips

## Observed contract

Forward command 0x29, owner bit, zone, key and ordinal to command queue.

## ABI

Observed packet: command|owner<<15, zone16, key16, ordinal16.

## Writes and side effects

Native command FIFO via CD700.

## Counterexamples and limits

Construction/enqueue is not consumer completion. Full inputs are not the same as packed CardRef masks.

## Dependencies

`libduel_eng:09f38f00`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_SELECTION_OPERANDS_AND_FIFO.md`, lines 27–51 (## 189 — operand storage and request wrapper:144 cases).
- Source SHA-256: `0033657e52b98b5df4e2741451b3b3813f5ae2b138234bd5bf554eca058c2185`.
- Historical tests: tests/test_native_g1_selection_operand_mips.py; tests/test_native_g1_selection_stage3_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
