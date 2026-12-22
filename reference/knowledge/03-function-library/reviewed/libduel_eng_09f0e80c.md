# AppendSelectedOperandAndRequest

`libduel_eng:09f0e80c` | `0xA300C` | historical_original_mips

## Observed contract

If CardRef count below five, append through A2E18; at five save overflow token; emit selection request through C45C8; increment context byte +6 modulo 256.

## ABI

Effect context and source coordinate/key on observed path; exact argument order in fixture.

## Writes and side effects

Context counts, inline operands/overflow; command request.

## Counterexamples and limits

No general safe growth guarantee; packet retains wider fields than packed inline operand.

## Dependencies

`libduel_eng:09f0e618`, `libduel_eng:09f2fdc8`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_SELECTION_OPERANDS_AND_FIFO.md`, lines 27–51 (## 189 — operand storage and request wrapper:144 cases).
- Source SHA-256: `0033657e52b98b5df4e2741451b3b3813f5ae2b138234bd5bf554eca058c2185`.
- Historical tests: tests/test_native_g1_selection_operand_mips.py (144 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
