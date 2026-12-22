# Reverse engineering notebook — ORIGINAL EU libduel_eng.prx

**Authoritative original**: `originals/gmodule/libduel_eng.prx` — size 1,470,794 bytes, SHA256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
Offsets here are **module-relative offsets used by the existing source/tests**, *not* absolute runtime addresses. In the on-disk PRX, several tests read instructions at `offset + 0x60` (ELF segment/file offset mapping); preserve this distinction. At runtime check loader relocation: use live `text_base+offset` when checking MIPS JAL target, not the raw on-disk instruction word.

| Event | Native code | Native evidence | Level |
|---|---:|---|---|
| Standby | `0x02` | native producer around `+0x3FD9C`; original `record+0x38` gate at `+0x3FE54` | Real PPSSPP LP observed (selected). |
| End Phase | `0x05` | producer `+0x3B664`, admission gate at `+0x3B710`, queue path `+0x3B76C→+0x49E40` | Host/static. |
| Normal Summon | `0x06` | original self producer `+0x1D910`; self hook `+0x1E684`; observer collector JAL `+0x1E45C→+0xB97F4` | Self PPSSPP proven; new scope preliminary. |
| Flip Summon | `0x07` | JAL to *same* native observer collector `+0x1ED68→+0xB97F4` | Self PPSSPP proven; other host-only 5G10.67. |
| Special Summon | `0x08` | native queue path `+0x200A0→+0x49E40` | Self PPSSPP proven; other path and coverage host/static only. |
| Attack declared | `0x12` | producer around `+0x34600`, G1 queue site `+0x34658` | Static + host; event delivery not PPSSPP proven. |
| Damage Step started | `0x14` | producer around `+0x34DF0` | Static + host; event subject semantics need proof. |
| Battle destroyed | `0x16` | producer around `+0x37FBC` | Static + host; need prove exact subject/cause. |

## Group 1 native engine
- Queue `+0x49E40`, originally referenced by e.g. observer `+0xB98D4`; inspect owner and `event_payload` (the bridge copies a 32-bit tag at context `+0x14` in some paths).
- Native observer collector `+0xB97F4` runs on Normal *and* Flip calls. Example vanilla `Burattinaio Misterioso` card ID `4172` (`0x104C`), G1 slot0 around `+0x79CE4`. Collector scans both players, five positions and deliberately omits the summoned subject's position. It queues G1 for other observer(s), unlike Breaker self.
- The same collector is invoked from both Normal and Flip; an observer's event **must know originating caller**. Do not treat generic collector code as Normal by default.
- Vanilla collector route and native queue must continue being called **exactly once** with original arguments and delay semantics; new wrappers are incremental.

## Exact original instruction proof points
From `RAPPORTO_5G10_67.md` and test `tests/test_5g10_67_scoped.py`:
```text
module offset   disk MIPS word   note
+0x1E45C        0x0C02E5FD      Normal observer JAL -> B97F4
+0x1E460        0x00022F02      Normal original delay slot
+0x1ED68        0x0C02E5FD      Flip observer JAL -> B97F4
+0x1ED6C        0x00022F02      Flip original delay slot
+0x200A0        0x0C012790      Special queue JAL -> 49E40
+0x200A4        0x304501FF      Special original delay slot
+0xB98D4        0x0C012790      native observer -> G1 queue
+0x49DB0        0xAE120014      G1 queue copies context payload
```
The on-disk original JAL is **not** the relocated live word. Previous 5G10.65 failed runtime with `[TF1OTHER] install=-3 site=1E45C`; see `KNOWN_BUGS_AND_GUARDS.md` for fix in 5G10.66.

## Important negative evidence
- Native `0x08` is generic Special: it does **not** prove Fusion, Ritual, revival or Special-from-Deck. A revived Fusion monster must not be marked Fusion Summoned.
- A native queue call does **not** guarantee the custom card is admitted by the G1 registry; native gates such as `record+0x38` remain relevant.
- A card ID is **not** physical identity; card ID, field slot and controller alone do not make a stable identity across movement/copies. Existing 5G10.65–67 uses event-specific actor context plus serial; test duplicate IDs, long chains, both players and reset between duels.

## Recommended reverse-engineering method
1. Verify original byte SHA and exact region first. Consult code `tests/test_5g10_67_scoped.py`, `tests/test_5g10_64_battle.py` for signatures.
2. Draw native producer → original caller/branch → original G1 record/gate → queue → slot condition/prepare → Lua callback and resolution. Confirm A/B with a native vanilla card that both triggers and does not trigger.
3. Add a reversible *diagnostic-only* hook if necessary, keep original call/delay, and log compact structured fields (`code`, `owner`, `subject`, `serial`, `admit`, `resolve`). Never make arbitrary source assumptions.
4. Distinguish **static proof**, **host synthetic test**, **PPSSPP smoke**, and **fully observed in-game** in every milestone report.
