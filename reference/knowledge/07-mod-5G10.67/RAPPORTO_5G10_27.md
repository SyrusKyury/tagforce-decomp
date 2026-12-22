# Reverse audit 5G10.27 — Breaker Normal Summon and safe custom extension

## Evidence and provenance

Input is the authentic Tag Force 1 EU MIPS `libduel_eng.prx`, SHA-256
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
Absolute addresses shown below are offsets into its `.text` virtual image,
with physical ELF file offsets `+0x60`. Opcode assertions are in
`tests/test_5g10_27_native_normal.py`.

### Native proof

| Address | Original instruction | Significance |
| --- | --- | --- |
| `0x20650` | `jal 0x1D910` | Selector value 1 reaches first Summon producer |
| `0x1E470` | `jal 0xE0B38` | General field/position gate precedes catalog |
| `0x1E684` | `addiu $v1,$zero,0x1617` | Breaker (5655) ID literal |
| `0x1E688` | `beq $v0,$v1,0x1E84C` | Native Breaker branches to request path |
| `0x1E68C` | `nop` | Real delay slot, must not be lost |
| `0x1E690` | `addiu $v1,$zero,0x15D4` | Next original comparison, fallthrough |
| `0x1E720` | `addiu $v1,$zero,0x128E` | Hannibal (4750) literal |
| `0x1E724` | `beq $v0,$v1,0x1E84C` | Hannibal shares request path |
| `0x1E854` | `lui $v1,0x0C20` | Event6, main Group1 context constant |
| `0x1E890` | `jal 0x49E40` | Native activation request, not resolution |

The same `0x20530` selector uses values 2 and 3 for producers
`0x1E9EC` and `0x1F324`. The value 4 branch calls `0x200D0`; no direct
`jal 0x49E40` is inside `0x200D0`'s disassembled body, so treating it as
another trigger event is premature.

### Interpretation

The original Breaker and Hannibal use the same local candidate selection
and share `slot0=0x93090` in main group1 to add a Spell Counter. Their separate
main group3 entries handle manual cost/target/resolve; the ATK bonus for Breaker
comes from a statistic-processing path. Thus **Normal Summon self**, **manual
activation** and **continuous stat adjustment** are not one trigger table.

### Experimental implementation

The optional 5G10.27 bridge replaces only the two native instructions at
`0x1E684/0x1E688`, preserving the original Breaker branch. On non-Breaker
Card IDs it calls a C matcher that recognizes exactly one designated custom
ordinary Effect Monster (example 6834), then jumps to the **original**
`0x1E84C` request builder; unmatched IDs resume at `0x1E690`.

**Trampoline ABI detail:** the original overwritten `0x1E684` instruction writes
`$v1` (`$3`), NOT `$a0` (unlike the earlier Electrum hook). The new assembly
recreates `addiu $v1,$zero,0x1617` and `beq $v0,$v1` exactly; the MIPS-assembled
first instructions were checked to be `0x24031617`, `0x1043004D`, `0x00000000`
(the branch displacement is different because the native target is represented
by an internal trampoline label). Using `$a0` would overwrite a register that
the original code did not modify, so this is a required compatibility property.

Registry group1 gets one custom entry with `slot2` requiring native event6
and `slot0` running a target-free, no-cost Lua effect. It does not patch
Breaker/Hannibal registration, modify effect opcodes or invent a native event.

### Validation performed

- Original 14 opcode checkpoints verified against SHA-matched PRX.
- Host C tests for one-card eligibility, rejected cost/target/malformed
  cases, code6 acceptance, code8 rejection, and match-gate install state.
- MIPS trampoline assembly compiled with Clang's MIPS target.
- 5G10.20 A/B regressions plus 5G10.7/8 host trace regressions passed.
- **No PSPDEV PRX linking and no PPSSPP runtime** in current environment.

### Open uncertainties

Pre-catalog field-position `0xE0B38`, group1 feasibility, callback layout on
Normal Summon vs Special, and whether the `cardref_count==0` guard accepts every
legitimate Normal Summon context remain unverified dynamically. If it rejects
legitimate cases, do not silently remove the guard: inspect the actual native
context first. Also, the temporary `on="monster_summoned"` is not a final
user-facing distinction of `normal` vs `special`.
