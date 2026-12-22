# Phase 7 Battle IR v1 — compiler-facing specification

The public IR is semantic. Raw EffectKeys, native commands, battle globals, live offsets and MIPS addresses are backend-private.

```text
BattleRules {
  attack {
    cannot_attack: bool
    must_attack_if_able: bool
    direct_policy: VANILLA | OPTIONAL_DIRECT | CANNOT_DIRECT
    target_filter: PredicateIR?
    quota_policy:
      VANILLA
      | TWICE
      | EACH_OPPONENT_MONSTER_ONCE
      | ADDITIONAL_PER_EQUIP
      | ADDITIONAL_PER_SELF_COPY_IN_GY
      | MAX_N(n)
  }

  damage {
    piercing: bool
    outgoing_transform:
      NONE
      | HALF_POST_NATIVE_FINAL
      | DOUBLE_POST_NATIVE_FINAL
    prevention_profile:
      NONE
      | PLAYER_BATTLE_DAMAGE_BOUNDED_PROFILE
      | BATTLE_INVOLVING_SELF_BOUNDED_PROFILE
    reflect_profile:
      NONE
      | BATTLE_INVOLVING_SELF_BOUNDED_PROFILE
  }

  cannot_be_destroyed_by_battle: bool
}

BattleOperation =
    ZERO_CURRENT_BATTLE_DAMAGE
  | REDIRECT_ATTACK_TARGET(new_target)
  | Phase6Operation

BattleTriggerWindow =
    ON_ATTACK_DECLARED
  | ON_BATTLE_STEP
  | ON_DAMAGE_STEP_STARTED
  | ON_DAMAGE_CALCULATION
  | BATTLE_FACEUP_REVEAL_EFFECT_PROCESSING
  | ON_BATTLE_DAMAGE_PENDING
  | ON_BATTLE_DAMAGE_APPLIED
  | ON_BATTLE_DESTROYED_AND_SENT
  | ON_BATTLE_PHASE_ENDING
```

## Lowering invariants

1. Target filters run only after vanilla `E5D3C` legality succeeds.
2. `CANNOT_ATTACK_DIRECTLY` vetoes both ordinary (`E6CE0`) and special (`E6D24`) direct routes; it does not touch monster target legality.
3. `MUST_ATTACK_IF_ABLE` uses the native legal-attack query and never grants quota.
4. Attack Replay is backend revalidation after BattleContext mutation, not public data.
5. Piercing enters native damage generation; compiler does not externally calculate ATK-DEF.
6. A BattleDamageRecord identifies physical attacker and receiver and may coexist with a second record.
7. Reactive zeroing, scoped prevention, and reflect/redirect are distinct semantics.
8. Post-native-final HALF/DOUBLE is a bounded compiler layer; do not claim universal vanilla priority.
9. Destruction by an explicit battle effect should compose Phase6 `DESTROY`, not mutate raw native battle-result state.
10. Unsupported or ambiguous semantics must compile-error.
