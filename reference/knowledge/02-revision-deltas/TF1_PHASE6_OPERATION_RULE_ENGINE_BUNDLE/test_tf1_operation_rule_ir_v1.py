import random
from tf1_operation_rule_ir_v1 import *

def must_fail(fn):
    try: fn()
    except CapabilityError: return
    raise AssertionError('expected CapabilityError')

def targeted():
    assert lower_move(Move(MoveKind.DESTROY)).adapter == 'CA1AC'
    assert lower_move(Move(MoveKind.SEND_TO_GRAVE,Cause.COST,from_zone='HAND')).operation_mode == 1
    assert lower_move(Move(MoveKind.DISCARD,Cause.EFFECT,from_zone='HAND')).event == 'DISCARD'
    assert lower_move(Move(MoveKind.RELEASE,Cause.COST)).status == Status.RUNTIME_PROVEN
    assert 'C40F4' in lower_move(Move(MoveKind.BANISH,Cause.COST,from_zone='GRAVEYARD')).adapter
    assert lower_move(Move(MoveKind.RETURN_DECK,placement=Placement.BOTTOM)).adapter == 'CA64C'
    assert 'CMD54' in lower_move(Move(MoveKind.SHUFFLE_DECK)).adapter
    must_fail(lambda: lower_move(Move(MoveKind.DESTROY,Cause.COST)))
    must_fail(lambda: lower_move(Move(MoveKind.BANISH,Cause.COST,from_zone='HAND')))
    assert lower_negation(Negation(NegationKind.NEGATE_EFFECT)).source_action is None
    assert lower_negation(Negation(NegationKind.NEGATE_ACTIVATION,SourceDisposition.RETURN_HAND)).source_action.startswith('CA534')
    assert lower_negation(Negation(NegationKind.NEGATE_ACTIVATION_AND_DESTROY)).status == Status.STATIC_PROVEN
    must_fail(lambda: lower_negation(Negation(NegationKind.NEGATE_EFFECT,SourceDisposition.DESTROY)))
    assert lower_replacement(Replacement(ReplacementKind.PREVENT_EFFECT_DAMAGE)).public_general
    must_fail(lambda: lower_replacement(Replacement(ReplacementKind.REPLACE_DESTRUCTION)))
    must_fail(lambda: lower_replacement(Replacement(ReplacementKind.REPLACE_EFFECT_WITH,'DRAW(1)')))
    assert lower_immunity(ImmunityProfile('SPELL')).status == Status.DESIGN_READY

def randomized(n=50000,seed=0x633):
    random.seed(seed); accepted=0; rejected=0
    kinds=list(MoveKind); causes=list(Cause); placements=list(Placement); zones=[None,'FIELD','HAND','GRAVEYARD','DECK']
    for _ in range(n):
        m=Move(random.choice(kinds),random.choice(causes),random.choice(placements),random.choice(zones))
        try:
            x=lower_move(m); accepted+=1
            # invariants: backend never leaks raw central mover as public adapter
            assert x.adapter != 'C9D80'
            if m.kind==MoveKind.DISCARD: assert x.event=='DISCARD'
            if m.kind==MoveKind.SHUFFLE_DECK: assert x.event is None
        except CapabilityError: rejected+=1
    assert accepted and rejected
    return accepted,rejected

if __name__=='__main__':
    targeted(); a,r=randomized(); print(f'PASS targeted + randomized 50000: accepted={a} rejected={r}')
