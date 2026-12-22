# TF1 R6.28-R6.30 — Full Spell/Trap Immunity Composite Backend

## Starting point
R6.27 proved that the earlier interpretation of `0x6007`/`0x6008` as complete Spell/Trap immunity was too strong. Live counterexamples:

- Elfo Mistico + `0x6007`: Final Destiny was blocked, but Stim-Pack still modified ATK and later decreased it.
- Abisso Splendente + `0x6008`: Broken Axe immediate ATK increase was blocked, but the later Standby decrease still applied.

Therefore the old E7FD8-only implementation was only a partial source-class applicability blocker.

## R6.28 — source-bound stat filter
Static analysis of Stim-Pack and Broken Axe showed that both bypasses converge in the central stat recomputation function beginning around `0xEB5A8`.

The RuntimeEffectRecord loop around `0xECD54` has, at the same time:
- target player/position;
- source player/position;
- low-nibble relation/class mode;
- source-bound classes 6..13.

R6.28 hooks `0xECD98`. For class 6..13 it resolves the source Card ID and Type, queries the target's custom backend immunity key, and on hit skips the current source-bound stat record through the native next-record path at `0xEE264`. On miss it replays the original instructions exactly.

This closes the concrete Stim-Pack/Broken-Axe stat leak without Card-ID-specific patches.

## R6.29 — native immunity mask integration
Further analysis showed that `E7FD8` is not the lowest vanilla immunity seam.

Native lower helpers:
- `E7C30`: Spell immunity mask producer;
- `E7EA4`: Trap immunity mask producer.

They are consumed not only through `E7FD8`, but directly by relation helpers such as `D9D50` / `D9DEC`.

R6.29 integrates:
- `0x6007` into `E7C30`;
- `0x6008` into `E7EA4`;

and returns native mask `3`, matching the strongest vanilla all-controller immunity profile observed in cards such as the Horus Spell-immunity family and Wildheart/Tenkabito Trap-immunity family.

R6.28 remains required because central stat recomputation bypasses those lower immunity helpers.

## R6.30 — runtime validation probe
Built on R6.29.

Fixture installation uses only the already runtime-proven Normal Summon success seam around `0x1E828`:
- Elfo Mistico: only `0x6007`;
- Abisso Splendente: only `0x6008`.

No R6.13 broad lifecycle hook is restored.

### Runtime tests
1. Elfo + Stim-Pack: no ATK increase and no later decrease, or TF1 may exclude Elfo from the relevant target/application path according to native immunity behavior.
2. Elfo + Final Destiny: Elfo remains unaffected while ordinary monsters are affected.
3. Abisso + Broken Axe: neither immediate ATK increase nor later Standby decrease applies.
4. Normal Summon / Monster Set regression control remains normal.

### Interpretation threshold
If tests 1-3 pass, the public semantic can be promoted to runtime-proven across representative:
- direct Spell/Trap applicability;
- relation/source-bound persistent stat contribution;
- later stat recomputation from a persistent Trap source.

Do not yet claim mathematical universality across every possible TF1 subsystem until the remaining bypass audit is complete.
