# Target identity, eligibility and immunity

This note supplements [R6.27](RESEARCH-R627.md). It distinguishes historical EU reports, static observations in US source at 4f4efb4 and one isolated Linux experiment. It does not certify a working US immunity implementation. No game files are required for the experiment.

## W03-J and W09-F · A saved target can match again

The EU research compilation, sections 16.2–16.6, separates retrieval of a saved physical reference from a second check of the effect predicate. In US source, follow these operations in order.

1. In src/libduel_eng/effects_088A8B94.c, duel_088A8BB0 stores player, zone, a nine-bit UID and a two-bit placement count. The alternate helper duel_088A8CAC initializes the count to zero. Do not assume every producer captured a current count.
2. In that file, duel_088A9008 reads one of five inline entries or the shared target storage. It can write coordinates before returning false. Validate the index before calling it and consume the output only on success. A nonempty zone, matching UID and matching placement count are required.
3. In chain_resolve.c near line 178 the monster path also invokes duel_0884E440. Identity alone does not establish continued legality. The card_desc.c wrappers run the target callback with different values of duel_targeting_off. In act_target.c, duel_act_can_target consults that flag. Inspect each predicate before inferring its behavior.

Run this from the checkout root on Linux with a GNU-compatible compiler and linker.

```sh
sh docs/duel-engine/quality/run_placement_probe.sh
```

The [probe](quality/placement_probe.c) links the actual placement, target capture and validation functions. It substitutes zeroing and field notification services, omits unrelated sections and uses synthetic state. It creates a target in slot 2, then tests an invalid index, an empty slot and a same-ID copy with another UID. The empty slot still yields coordinates 0x0200 with a false return. The second copy is rejected even with the same placement count.

| Further placements of the original UID in slot 2 | Stored two-bit count | Original target accepted |
|---|---|---|
| 0 | 1 | Yes |
| 1 | 2 | No |
| 2 | 3 | No |
| 3 | 0 | No |
| 4 | 1 | Yes |

This characterizes the reconstructed C helper under repeated direct calls. It does not establish that one chain survives four placements in a legal duel, that the PSP binary has identical behavior, or that a stale operation commits. Legacy compilation can emit pointer-width warnings in unused routines. The test driver uses strict C17 warnings.

**New-engine regression requirement.** Repeat with a full-width incarnation allocated by the session. The initial reference must remain invalid after every return, including the fourth, and after checkpoint restore. Fail safely on allocator exhaustion. Never replace the old target with a card occupying its slot. Record any reached compatibility difference before changing legacy behavior.

## W06 and W09 · Selection contracts

Separate querying availability, selecting costs, selecting targets, revalidating and applying an operation. The EU R4-15 investigation distinguishes an exact-count release selection from declarations of Type or Attribute. Expose purpose and cardinality to Lua. Keep native mode numbers private. A target-only action can have a predicate without a dedicated condition function. Test zero eligible cards and exactly one before allowing a missing callback to imply eligibility.

The EU R4-10 observation about named families has a US counterpart. In act_cond2.c, duel_0887628C checks 0x1681, 0x16B3 and 0x16B4 unless action kind is 0x23. In field_find.c, duel_card_check_9148 calls duel_count_faceup_skip. The monster path consults duel_field_same_name. The explicit IDs identify names to check. A direct printed-ID comparison can miss changed names. Test all three, one missing, one face down, a changed name and the 0x23 branch. Do not derive a universal archetype rule from this one predicate.

## W07 and W09 · What the later EU experiments changed

| Historical evidence | Consequence for the port |
|---|---|
| R6.28 located source-bound stat recomputation shared by the Equip and deferred Trap counterexamples | Inspect contributions on every recomputation. Test suppression and reactivation while the relation exists |
| R6.29 found mask consumers below the original applicability filter, including relation checks | Verify direct application, relations and recomputed stats separately. Distinguish same-controller and opponent effects |
| R6.30 described a combined probe | Its expected outcomes are a test plan. The manifest explicitly requires a runtime test |
| R6.31 separated activation feasibility from resolution. R6.32 identified an earlier check that could still reject activation | Record every eligibility check in order, including short circuits. Changing one check cannot prove the path |
| R6.33 identified a caller-classification error in the probe after an intervening native call | Supply an explicit evaluation phase in the adapter. Do not infer it from a return address. Final live outcome remains unconfirmed |

The US immunity.c routes Trap type 0x17 through duel_slot_ref_immune and Spell type 0x16 through duel_slot_immune. The latter branch also handles a monster source when the tested zone is 5–9. Both use a controller-relative bit test. In effect_scan.c, duel_slot_e12e0 calls these helpers directly. In field_stats.c, duel_field_stats obtains both masks and processes source-slot entries separately. EU classes 6–13 are a research lead. Do not assume the same range or semantics at every US switch.

### Pending characterization matrix

Record whether activation was offered, whether a target was required, the accepted selection, the operation applied, the source relation, immediate stats and stats at the next Standby. Preserve decision order and RNG. Repeat with both controllers and an ordinary control.

| ID | Input | Observation to distinguish |
|---|---|---|
| I1 | Only a Spell-protected monster and a board-wide destruction Spell | R6.33 expected activation, normal resolution and survival. Keep this hypothesis open until observed |
| I2 | Protected and ordinary monsters together | A global rejection must not hide an ordinary monster's outcome |
| I3 | Equip with a later ATK change | Check relation creation, initial delta and later delta independently |
| I4 | Trap with immediate and deferred stat changes | Immediate prevention alone cannot certify later immunity |
| I5 | Target protection alone, then effect protection alone | Separate selection denial from application denial. Do not apply a targeting rule to a non-targeting effect |
| I6 | No protection and a routine summon or Set | Control for unrelated behavior changes and duplicated costs |

R6.27's partial results still stand. Do not expose universal Spell or Trap immunity to authors from these probes. Historical provenance comprises the R6.28–R6.30 progress note and the R6.30, R6.31, R6.32 and R6.33 experiment manifests. These describe proposed changes and expectations, not a passed final run.
