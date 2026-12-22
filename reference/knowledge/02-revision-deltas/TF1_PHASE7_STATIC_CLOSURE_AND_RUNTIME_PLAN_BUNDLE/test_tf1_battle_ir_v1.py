import random
from tf1_battle_ir_v1 import *

def targeted():
    p = lower(BattleEffectIR(
        attack=AttackRules(must_attack_if_able=True, can_attack_directly_optional=True,
                           target_predicate='FACEUP_AND_CURRENT_ATK_LE_1500'),
        damage=DamageRules(piercing=True, transform=DamageTransform.DOUBLE_OUTGOING_POST_NATIVE_FINAL),
        cannot_be_destroyed_by_battle=True,
        trigger_window=BattleWindow.DAMAGE_PENDING))
    s='|'.join(p.adapters)
    assert 'E6D24_OPTIONAL' in s and 'E5D3C' in s and '0x31F4C' in s
    assert 'PIERCING' in s and 'DAMAGE_DOUBLE' in s and '0x600B' in s
    try:
        lower(BattleEffectIR(attack=AttackRules(can_attack_directly_optional=True,cannot_attack_directly=True)))
        assert False
    except CapabilityError: pass
    try:
        lower(BattleEffectIR(attack=AttackRules(quota=AttackQuota.MAX_N,quota_value=0)))
        assert False
    except CapabilityError: pass
    try:
        lower(BattleEffectIR(damage=DamageRules(reflect_involving_self_profile=True,prevent_involving_self_profile=True)))
        assert False
    except CapabilityError: pass

def randomized(n=50000, seed=0x7A77):
    r=random.Random(seed); accepted=rejected=0
    quotas=list(AttackQuota); transforms=list(DamageTransform); wins=list(BattleWindow)
    for _ in range(n):
        q=r.choice(quotas)
        qv = r.choice([None,0,1,2,3,255,256])
        ir=BattleEffectIR(
          attack=AttackRules(
            cannot_attack=bool(r.getrandbits(1)), must_attack_if_able=bool(r.getrandbits(1)),
            can_attack_directly_optional=bool(r.getrandbits(1)), cannot_attack_directly=bool(r.getrandbits(1)),
            target_predicate=r.choice([None,'FACEUP','CURRENT_ATK_LE_1500','FACEUP_AND_CURRENT_ATK_LE_1500']),
            quota=q, quota_value=qv),
          damage=DamageRules(
            piercing=bool(r.getrandbits(1)), transform=r.choice(transforms),
            prevent_to_controller_profile=bool(r.getrandbits(1)),
            prevent_involving_self_profile=bool(r.getrandbits(1)),
            reflect_involving_self_profile=bool(r.getrandbits(1))),
          cannot_be_destroyed_by_battle=bool(r.getrandbits(1)),
          trigger_window=r.choice([None]+wins))
        try:
            p=lower(ir); accepted+=1
            # Invariants: contradictory direct policy never accepted.
            assert not (ir.attack.can_attack_directly_optional and ir.attack.cannot_attack_directly)
            # MAX_N range and value discipline.
            if ir.attack.quota == AttackQuota.MAX_N:
                assert ir.attack.quota_value is not None and 1 <= ir.attack.quota_value <= 255
            else:
                assert ir.attack.quota_value is None
            # No undefined reflect/prevent stacking.
            assert not (ir.damage.reflect_involving_self_profile and (ir.damage.prevent_involving_self_profile or ir.damage.prevent_to_controller_profile))
            assert isinstance(p.adapters, tuple)
        except CapabilityError:
            rejected+=1
    return accepted,rejected

if __name__=='__main__':
    targeted(); a,r=randomized(); print(f'PASS targeted + 50000 randomized: accepted={a} rejected={r}')
