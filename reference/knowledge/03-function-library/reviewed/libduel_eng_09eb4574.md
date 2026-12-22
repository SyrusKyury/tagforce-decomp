# FindEffectEntry

`libduel_eng:09eb4574` | `0x48D74` | historical_original_mips

## Observed contract

Find the sorted 24-byte effect record by external card ID and effective group. Group 2 with event 0x23 uses group 0. Return zero on miss.

## ABI

a0: context prefix; r2: entry pointer or zero

## Writes and side effects

No writes described in the lookup contract.

## Counterexamples and limits

Bounds are inclusive final indices, not counts. Group bits are byte 3 bits 4–5. Do not equate group with trigger timing.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_REGISTRY_LOOKUP_AND_DRAW_QUEUE.md`, lines 10–37 (## Native lookup bounds are last indices).
- Source SHA-256: `4d5441da395dec89ebcf5b05b6114a8a9a19c735023a0378f67cd2e6f26ed728`.
- Historical tests: tests/test_native_watapon_queue_insertion_mips.py (65,536 lookup cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
