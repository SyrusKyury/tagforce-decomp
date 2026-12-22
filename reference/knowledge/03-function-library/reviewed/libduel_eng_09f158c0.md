# CheckPendingNotificationEligibility

`libduel_eng:09f158c0` | `0xAA0C0` | historical_original_mips

## Observed contract

Scan pending code bytes and return eligibility. Skip codes 00,0A,0C,11,1A,1C,1E; codes >=0x22 bypass the 34-entry table.

## ABI

player, card ID; r2 Boolean

## Writes and side effects

No non-stack writes or payload reads in historical replay.

## Counterexamples and limits

A skipped notification may have another native producer. Not universal admission; 1A alone never qualifies in this helper.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_NOTIFICATION_ELIGIBILITY.md`, lines 8–34 (## Consumer AA0C0:1A is skipped, not accepted).
- Source SHA-256: `f88c184b21a2cf0b750079ce435a5a3abff4fce1abf6cfea36bb1249852702d7`.
- Historical tests: tests/test_notification_eligibility_mips.py (16,490 calls)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
