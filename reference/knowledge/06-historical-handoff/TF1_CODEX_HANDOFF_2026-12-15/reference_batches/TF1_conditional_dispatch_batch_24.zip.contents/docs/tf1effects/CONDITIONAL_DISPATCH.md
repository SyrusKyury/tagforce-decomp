# EU conditional callback dispatch

## Scope and evidence

24 independently rewritten EU entries, each 68 bytes (1,632 native bytes total). All were listed as `todo` in the upstream live function index during reconciliation. Historical registry evidence is used for discovery and attribution, not as proof of the implementation. No US implementation, original binary, or generated game code is included.

The packed source halfword at context +2 holds owner in bit 0, zone in bits 1–5, and event in bits 6–11. The source byte view preserves the observed byte-load width. `EffectContext` remains the canonical 24-byte layout; the partial views expose the exact-width reads without inventing fields. Native callees remain original-policy boundaries. Names on opaque callees are provisional caller-side descriptions, not recovered engine semantics.

Every non-leaf here preserves a 16-byte guest stack adjustment at each native call, original call order, the observed argument registers, and relevant r2 values. Pure leaves do not adjust SP. Native stack save words and all caller-clobbered register values after return are not modeled as an equivalence claim.

## Entry contracts and registration evidence

### Group 1

#### `libduel_eng:09e82cb0` — `DispatchAfterQuery15C1CTo15C8C`

Offset `0x174B0`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Call 0x15C1C with incoming arguments; if r2 is zero, return zero. Otherwise call 0x15C8C with original a0/a1 and remaining argument registers from the first call; return its r2.

Historical registration cells: card 6046, secondary group 3 index 13 (secondary_handler).

Evidence index: research/registration_records_tf1_eu.csv CSV line 2029. No secondary entry recorded in the historical registry.

#### `libduel_eng:09e83ad8` — `QueryIndexedAttackBelow2400`

Offset `0x182D8`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Read source owner; call 0x3684(owner, 0). If result is UINT32_MAX return zero. Otherwise forward the low eight bits as both coordinates to calculated-ATK reader 0xEEA04. Return signed ATK < 2400.

Historical registration cells: card 5613, secondary group 3 index 55 (secondary_handler).

Evidence index: research/registration_records_tf1_eu.csv CSV line 2071. No secondary entry recorded in the historical registry.

#### `libduel_eng:09e8729c` — `DispatchAfterQuery15C1CTo15BE0`

Offset `0x1BA9C`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Call 0x15C1C; return zero if it returns zero; otherwise dispatch to 0x15BE0 with saved a0/a1, retaining other argument registers and r2.

Historical registration cells: card 6574, secondary group 6 index 217 (secondary_handler).

Evidence index: research/registration_records_tf1_eu.csv CSV line 2424. No secondary entry recorded in the historical registry.

#### `libduel_eng:09ec8330` — `RequestOwnerUnlessEvent35`

Offset `0x5CB30`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Return one unconditionally. Unless event code is 35, call 0x2DF0C(owner, 0xFFFF, 1, preserved a3...). The raw source low byte is in r2 at the call.

Historical registration cells: card 4889, main group 0 index 156 (slot3); card 5613, main group 0 index 404 (slot3); card 5980, main group 0 index 513 (slot3); card 6493, main group 0 index 663 (slot3); card 4518, main group 3 index 10 (slot3); card 5477, main group 3 index 66 (slot3); card 5671, main group 3 index 98 (slot3).

Evidence index: research/registration_records_tf1_eu.csv CSV line 158; research/registration_records_tf1_eu.csv CSV line 406; research/registration_records_tf1_eu.csv CSV line 515; research/registration_records_tf1_eu.csv CSV line 665; research/registration_records_tf1_eu.csv CSV line 1408; research/registration_records_tf1_eu.csv CSV line 1464; research/registration_records_tf1_eu.csv CSV line 1496. No secondary entry recorded in the historical registry.

#### `libduel_eng:09ec8924` — `RequestCoordinateOnEvent2`

Offset `0x5D124`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Return one unconditionally. For event code 2, call 0xCA7A4(owner, zone, preserved a2...). r2 at entry to the native callee equals sourceLow << 26 (modulo 2^32).

Historical registration cells: card 4738, main group 1 index 38 (slot3).

Evidence index: research/registration_records_tf1_eu.csv CSV line 805. No secondary entry recorded in the historical registry.

#### `libduel_eng:09ec933c` — `DispatchAfterQuery678B8OrFailure`

Offset `0x5DB3C`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Call gate 0x678B8. If zero return UINT32_MAX. Otherwise call 0x5C4D8 with saved a0/a1 and residual a2..a7; propagate r2.

Historical registration cells: card 4970, main group 1 index 68 (slot3); card 6479, main group 1 index 382 (slot3); card 6736, main group 1 index 433 (slot3); card 4915, main group 2 index 22 (slot3); card 4917, main group 2 index 23 (slot3); card 4924, main group 2 index 27 (slot3); card 4926, main group 2 index 28 (slot3); card 4927, main group 2 index 29 (slot3); card 4930, main group 2 index 30 (slot3); card 5021, main group 2 index 31 (slot3); card 5423, main group 2 index 64 (slot3); card 5650, main group 2 index 76 (slot3); card 6117, main group 2 index 113 (slot3); card 6118, main group 2 index 114 (slot3); card 6205, main group 2 index 117 (slot3); card 6247, main group 2 index 121 (slot3); card 6388, main group 2 index 130 (slot3); card 6457, main group 2 index 136 (slot3); card 6597, main group 2 index 149 (slot3).

Evidence index: research/registration_records_tf1_eu.csv CSV line 835; research/registration_records_tf1_eu.csv CSV line 1149; research/registration_records_tf1_eu.csv CSV line 1200; research/registration_records_tf1_eu.csv CSV line 1244; research/registration_records_tf1_eu.csv CSV line 1245; research/registration_records_tf1_eu.csv CSV line 1249; research/registration_records_tf1_eu.csv CSV line 1250; research/registration_records_tf1_eu.csv CSV line 1251; research/registration_records_tf1_eu.csv CSV line 1252; research/registration_records_tf1_eu.csv CSV line 1253; research/registration_records_tf1_eu.csv CSV line 1286; research/registration_records_tf1_eu.csv CSV line 1298; research/registration_records_tf1_eu.csv CSV line 1335; research/registration_records_tf1_eu.csv CSV line 1336; research/registration_records_tf1_eu.csv CSV line 1339; research/registration_records_tf1_eu.csv CSV line 1343; research/registration_records_tf1_eu.csv CSV line 1352; research/registration_records_tf1_eu.csv CSV line 1358; research/registration_records_tf1_eu.csv CSV line 1371. No secondary entry recorded in the historical registry.

#### `libduel_eng:09ecb3c0` — `DispatchBySourceZone`

Offset `0x5FBC0`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Extract zone bits 1..5 from the source low byte. Call 0x5C4A0 for zone < 5, otherwise 0x5D168; r2 carries zone. Return callee r2.

Historical registration cells: card 5583, main group 3 index 75 (slot3); card 5587, main group 3 index 77 (slot3); card 6422, main group 3 index 175 (slot3).

Evidence index: research/registration_records_tf1_eu.csv CSV line 1473; research/registration_records_tf1_eu.csv CSV line 1475; research/registration_records_tf1_eu.csv CSV line 1573. No secondary entry recorded in the historical registry.

#### `libduel_eng:09ecbd2c` — `DispatchAfterQuery67A50OrFailure`

Offset `0x6052C`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Call gate 0x67A50. If zero return UINT32_MAX; otherwise dispatch to 0x5C4D8 with saved a0/a1 and residual a2..a7; propagate r2.

Historical registration cells: card 5880, main group 1 index 247 (slot3).

Evidence index: research/registration_records_tf1_eu.csv CSV line 1014. No secondary entry recorded in the historical registry.

### Group 2

#### `libduel_eng:09ed70d0` — `IsEventSixThroughEight`

Offset `0x6B8D0`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Pure predicate: return one for packed event codes 6, 7 or 8, zero for all other codes.

Historical registration cells: card 5114, main group 0 index 236 (slot2).

Evidence index: research/registration_records_tf1_eu.csv CSV line 238. No secondary entry recorded in the historical registry.

#### `libduel_eng:09ed8018` — `QueryDuringPhaseTwoOrFour`

Offset `0x6C818`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Read 32-bit duel phase at module+0x111C6C. Call 0x6FDE4 only in phases 2 or 4, with r2 equal to phase. Otherwise return zero.

Historical registration cells: card 5234, main group 0 index 282 (slot2).

Evidence index: research/registration_records_tf1_eu.csv CSV line 284. No secondary entry recorded in the historical registry.

#### `libduel_eng:09ed8ebc` — `AcceptEvent35OrPositiveOwnerQuery`

Offset `0x6D6BC`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Return one for event 35. Otherwise call 0xE1F58(owner,1), with raw source byte in r2, and return one only if the signed result is strictly positive (not negative/nonzero).

Historical registration cells: card 5345, main group 0 index 322 (slot2).

Evidence index: research/registration_records_tf1_eu.csv CSV line 324. No secondary entry recorded in the historical registry.

#### `libduel_eng:09ed988c` — `QueryOwnerWhenFixedCardQueryIsZero`

Offset `0x6E08C`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Call 0xE0F04 with fixed first argument 0x135D. If result is nonzero return zero. Otherwise read the saved context source byte and call 0xD82B4(owner, residual a1...), returning normalized nonzero.

Historical registration cells: card 5331, main group 0 index 317 (slot2); card 5432, main group 0 index 353 (slot2).

Evidence index: research/registration_records_tf1_eu.csv CSV line 319; research/registration_records_tf1_eu.csv CSV line 355. No secondary entry recorded in the historical registry.

#### `libduel_eng:09edaab8` — `IsEvent22WithOpposingPayloadOwner`

Offset `0x6F2B8`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Pure predicate: event must be 22 and bit 1 of context byte +21 must equal the opposing owner (1 - source owner). Return zero otherwise.

Historical registration cells: card 5596, main group 1 index 195 (slot2).

Evidence index: research/registration_records_tf1_eu.csv CSV line 962. No secondary entry recorded in the historical registry.

#### `libduel_eng:09edac38` — `DispatchAfterQuery67810To6799C`

Offset `0x6F438`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Call gate 0x67810; if zero return zero, otherwise call 0x6799C with saved a0/a1 and residual a2..a7; return r2.

Historical registration cells: card 5602, main group 3 index 84 (slot2).

Evidence index: research/registration_records_tf1_eu.csv CSV line 1482. No secondary entry recorded in the historical registry.

#### `libduel_eng:09edce3c` — `DispatchAfterQuery67810To71864`

Offset `0x7163C`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Call gate 0x67810; if zero return zero, otherwise call 0x71864 with saved a0/a1 and residual a2..a7; return r2.

Historical registration cells: card 5927, main group 3 index 116 (slot2).

Evidence index: research/registration_records_tf1_eu.csv CSV line 1514. No secondary entry recorded in the historical registry.

#### `libduel_eng:09edd020` — `QueryIndexedDefenseAtLeast2000`

Offset `0x71820`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Call 0x72950; if zero return zero. Otherwise read words at module+0x10C5A4/+0x10C5C0 and call calculated-DEF reader 0xEEA44 with them. Preserve relocated HI16 of the second address in r2 at call; return signed DEF >= 2000.

Historical registration cells: card 5970, main group 1 index 275 (slot2).

Evidence index: research/registration_records_tf1_eu.csv CSV line 1042. No secondary entry recorded in the historical registry.

### Group 3

#### `libduel_eng:09edddf8` — `DispatchByEventFive`

Offset `0x725F8`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Call 0x7256C if event is 5, otherwise 0x6DE44. Both receive incoming arguments and r2=5; propagate callee result.

Historical registration cells: card 6103, main group 1 index 305 (slot2); card 6104, main group 1 index 306 (slot2).

Evidence index: research/registration_records_tf1_eu.csv CSV line 1072; research/registration_records_tf1_eu.csv CSV line 1073. No secondary entry recorded in the historical registry.

#### `libduel_eng:09edee28` — `OpponentRecordResult`

Offset `0x73628`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Pure predicate with non-boolean result: read opposing player word at module+0x10E4F8 + opponent*0xFAC; return 2 if nonzero, else 1. Exact field meaning unresolved.

Historical registration cells: card 6221, main group 0 index 585 (slot2).

Evidence index: research/registration_records_tf1_eu.csv CSV line 587. No secondary entry recorded in the historical registry.

#### `libduel_eng:09ee1edc` — `QueryOwnerCardDuringPhaseThree`

Offset `0x766DC`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Only in phase 3, call 0xDADC0(owner,11,raw 16-bit card ID, preserved a3...) with raw source byte in r2. Return normalized nonzero; otherwise zero.

Historical registration cells: card 6584, main group 0 index 700 (slot2).

Evidence index: research/registration_records_tf1_eu.csv CSV line 702. No secondary entry recorded in the historical registry.

#### `libduel_eng:09ee299c` — `QueryThenInspectSourceHighByte`

Offset `0x7719C`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Call 0x71724. If nonzero return 2. Otherwise inspect bits 4..5 of the saved context byte +3 and return one iff both bits are clear.

Historical registration cells: card 6682, main group 0 index 729 (slot2).

Evidence index: research/registration_records_tf1_eu.csv CSV line 731. No secondary entry recorded in the historical registry.

#### `libduel_eng:09ee2bb8` — `IsEvent31Or32WithoutSecondArgument`

Offset `0x773B8`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Pure predicate: return zero immediately if incoming a1 is nonzero, without dereferencing a0. Otherwise return one for event code 31 or 32, zero for all others.

Historical registration cells: card 6712, main group 0 index 735 (slot2).

Evidence index: research/registration_records_tf1_eu.csv CSV line 737. No secondary entry recorded in the historical registry.

#### `libduel_eng:09ee66f0` — `EnqueueOwnerTaggedPacket39`

Offset `0x7AEF0`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Enqueue action via 0xCD700 with a0=39 | (owner<<15), a1=a2=a3=0, r2 equal to a0 and residual a4..a7 preserved. Return zero.

Historical registration cells: card 4064, main group 2 index 1 (slot0).

Evidence index: research/registration_records_tf1_eu.csv CSV line 1223. No secondary entry recorded in the historical registry.

#### `libduel_eng:09eebcf8` — `RequestContextWhenFixedCardQueryNonpositive`

Offset `0x804F8`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Call 0xE0F04 with fixed first argument 0x12FB. Only if the signed return is <=0, call 0x78240 with original a0 and residual a1..a7. Return zero.

Historical registration cells: card 4842, main group 0 index 117 (slot0).

Evidence index: research/registration_records_tf1_eu.csv CSV line 119. No secondary entry recorded in the historical registry.

#### `libduel_eng:09eecbcc` — `EnqueueOwnerTaggedPacket28`

Offset `0x813CC`; size 68 bytes; input a0 normally points to an effect context, a1 is the existing secondary argument, remaining registers are forwarded where applicable. Result is r2. No explicit guest-memory write outside the native stack frame; native callees can have their own effects.

Enqueue action via 0xCD700 with a0=28 | (owner<<15), a1=1, a2=a3=0, r2 equal to a0 and residual a4..a7 preserved. Return zero.

Historical registration cells: card 4875, main group 0 index 149 (slot0); card 4875, main group 2 index 20 (slot0).

Evidence index: research/registration_records_tf1_eu.csv CSV line 151; research/registration_records_tf1_eu.csv CSV line 1242. No secondary entry recorded in the historical registry.

## Deferred entry: `libduel_eng:09ed707c`

The initial tail adapter at offset 0x6B87C passed its entry-only comparison, but the upstream catalog assigns 84 bytes to the containing function, including registered secondary entry 0x6B884 (card 5113, slot2). The primary entry is card 5111. Do not register this function as complete until the secondary-entry behavior and hook mechanism have been verified. Replaced with 0x813CC; the final batch therefore retains 24 full catalog functions.

## Reproduction

Use a locally owned EU ULES-00600 PRX (SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`). From the repository root:

```sh
python3 tools/test/tf1effects/conditional_dispatch/compare.py /path/to/libduel_eng.prx --group 1
python3 tools/test/tf1effects/conditional_dispatch/compare.py /path/to/libduel_eng.prx --group 2
python3 tools/test/tf1effects/conditional_dispatch/compare.py /path/to/libduel_eng.prx --group 3
```

Use `--group all` when all three source units are present. The original-instruction interpreter reads the EU text section from the supplied PRX, handles branch-likely and delay-slot behavior, and applies selected HI16 relocations for three bases aligned to 64 KiB. Native J/JAL callees are controlled test doubles, with identical scripted results and preserved argument registers except explicit argument updates. The C++ test double logs module-relative callee, r2, SP and a0–a7. Final r2, stack balance and ordered traces are compared. Source inputs cover all 64 event codes, both owners, all zones, phase values 0–7, zero/nonzero a1, and edge signed results including 1999/2000 and 2399/2400.

| Group | Comparisons | Native instructions reached | Differences |
|---|---:|---:|---:|
| 1 | 15,360 | 136/136 | 0 |
| 2 | 15,360 | 136/136 | 0 |
| 3 | 15,360 | 136/136 | 0 |
| Combined | 46,080 | 408/408 | 0 |

Each group compiles independently with C++17 `-Wall -Wextra -Werror -O2`. Initial testing caught an inverted signed comparison in 0x6D6BC; corrected before the final combined and individual runs.

## Remaining validation and readability debt

- This is a bounded host comparison, not full runtime equivalence. Native callees are not executed, arbitrary callee register clobbering and memory effects are not exercised, and full PRX relocation, stack scratch bytes, all-register parity, and composed swaps are not proved.
- Full Recomp compile against the actual game runtime, full-tree upstream scanner, game replay and plugin replay remain pending; do not mark as runtime verified.
- Several named callee offsets are intentionally provisional until their own native contracts are integrated. The per-player record word and payload byte meanings remain incomplete. No semantic card-effect claims are inferred from registration alone.
- Confirm any uncatalogued secondary entry and current claims again before merging.
