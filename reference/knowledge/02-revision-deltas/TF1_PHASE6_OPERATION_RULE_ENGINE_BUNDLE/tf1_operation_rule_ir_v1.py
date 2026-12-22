from __future__ import annotations
from dataclasses import dataclass
from enum import Enum
from typing import Optional, Tuple

class CapabilityError(ValueError): pass

class Status(str, Enum):
    RUNTIME_PROVEN='RUNTIME_PROVEN'
    STATIC_PROVEN='STATIC_PROVEN'
    DESIGN_READY='DESIGN_READY'
    COMPAT_ONLY='COMPAT_ONLY'
    OPEN='OPEN'

class Cause(str, Enum):
    EFFECT='EFFECT'
    COST='COST'
    RULE='RULE'

class Placement(str, Enum):
    DEFAULT='DEFAULT'
    TOP='TOP'
    BOTTOM='BOTTOM'

class MoveKind(str, Enum):
    DESTROY='DESTROY'
    SEND_TO_GRAVE='SEND_TO_GRAVE'
    DISCARD='DISCARD'
    RELEASE='RELEASE'
    BANISH='BANISH'
    RETURN_HAND='RETURN_HAND'
    RETURN_DECK='RETURN_DECK'
    SHUFFLE_DECK='SHUFFLE_DECK'

@dataclass(frozen=True)
class Move:
    kind: MoveKind
    cause: Cause = Cause.EFFECT
    placement: Placement = Placement.DEFAULT
    from_zone: Optional[str] = None

@dataclass(frozen=True)
class LoweredMove:
    adapter: str
    event: Optional[str]
    operation_mode: Optional[int]
    backend_notes: Tuple[str,...]
    status: Status

# Public IR intentionally never exposes raw C9D80 destination/reason bits.
def lower_move(m: Move) -> LoweredMove:
    if m.kind == MoveKind.DESTROY:
        if m.cause not in (Cause.EFFECT, Cause.RULE):
            raise CapabilityError('DESTROY-as-cost is not a normalized semantic; model the actual cost (RELEASE/DISCARD/SEND/BANISH)')
        return LoweredMove('CA1AC','FIELD_CARD_LEFT_FIELD',None,
            ('native destruction legality E8290(...,1)','field transition to GY with destruction reason'),Status.RUNTIME_PROVEN)
    if m.kind == MoveKind.SEND_TO_GRAVE:
        if m.from_zone == 'HAND':
            if m.cause == Cause.EFFECT:
                return LoweredMove('C3B08','SEND_TO_GRAVEYARD',0,('Hand->GY effect semantic',),Status.STATIC_PROVEN)
            if m.cause == Cause.COST:
                return LoweredMove('C3B18','SEND_TO_GRAVEYARD',1,('Hand->GY cost/pre-resolution semantic',),Status.RUNTIME_PROVEN)
            raise CapabilityError('Hand->GY RULE lowering is not frozen as a public adapter')
        if m.from_zone in (None,'FIELD') and m.cause == Cause.EFFECT:
            return LoweredMove('CA94C','FIELD_CARD_LEFT_FIELD',None,('field->GY without destruction',),Status.STATIC_PROVEN)
        raise CapabilityError('SEND_TO_GRAVE source/cause combination not normalized')
    if m.kind == MoveKind.DISCARD:
        if m.from_zone not in (None,'HAND'): raise CapabilityError('DISCARD is a Hand semantic')
        if m.cause == Cause.EFFECT:
            return LoweredMove('C37E8','DISCARD',0,('effect-caused discard; distinct from generic send',),Status.STATIC_PROVEN)
        if m.cause == Cause.COST:
            return LoweredMove('C388C','DISCARD',1,('cost/pre-resolution discard',),Status.RUNTIME_PROVEN)
        if m.cause == Cause.RULE:
            return LoweredMove('native hand-maintenance family','DISCARD',2,('rule/maintenance mode; bounded native family',),Status.STATIC_PROVEN)
    if m.kind == MoveKind.RELEASE:
        if m.cause != Cause.COST:
            raise CapabilityError('v1 only freezes RELEASE as effect cost; other Release semantics require a dedicated profile')
        return LoweredMove('2DF0C + CA7A4/CA854','FIELD_CARD_LEFT_FIELD',None,
            ('E2F08 legality','GY destination with Release/Tribute reason'),Status.RUNTIME_PROVEN)
    if m.kind == MoveKind.BANISH:
        if m.cause == Cause.EFFECT:
            return LoweredMove('CA378','FIELD_CARD_LEFT_FIELD',None,('field banish destination adapter',),Status.RUNTIME_PROVEN)
        if m.cause == Cause.COST and m.from_zone == 'GRAVEYARD':
            return LoweredMove('A45F8/list + C40F4',None,None,('Bazoo/Lekunga GY banish cost family',),Status.STATIC_PROVEN)
        raise CapabilityError('BANISH cost is currently frozen only for selected GY resources')
    if m.kind == MoveKind.RETURN_HAND:
        if m.cause != Cause.EFFECT: raise CapabilityError('RETURN_HAND cause profile not normalized beyond effect movement')
        return LoweredMove('CA534','FIELD_CARD_LEFT_FIELD',None,('Hand destination',),Status.STATIC_PROVEN)
    if m.kind == MoveKind.RETURN_DECK:
        if m.cause != Cause.EFFECT: raise CapabilityError('RETURN_DECK cause profile not normalized beyond effect movement')
        if m.placement in (Placement.DEFAULT, Placement.TOP):
            return LoweredMove('CA608','FIELD_CARD_LEFT_FIELD',None,('Deck default/top placement',),Status.STATIC_PROVEN)
        if m.placement == Placement.BOTTOM:
            return LoweredMove('CA64C','FIELD_CARD_LEFT_FIELD',None,('Deck bottom placement',),Status.STATIC_PROVEN)
        raise CapabilityError('unsupported Deck placement')
    if m.kind == MoveKind.SHUFFLE_DECK:
        if m.placement != Placement.DEFAULT: raise CapabilityError('shuffle has no top/bottom placement')
        return LoweredMove('C05F8 -> CMD54 -> DF794',None,None,
            ('Fisher-Yates native Deck shuffle','event 0x24 is a separate deck-state invalidation pulse, not SHUFFLE'),Status.STATIC_PROVEN)
    raise CapabilityError(f'unsupported movement {m}')

class NegationKind(str, Enum):
    NEGATE_EFFECT='NEGATE_EFFECT'
    NEGATE_ACTIVATION='NEGATE_ACTIVATION'
    NEGATE_ACTIVATION_AND_DESTROY='NEGATE_ACTIVATION_AND_DESTROY'

class SourceDisposition(str, Enum):
    NONE='NONE'
    DESTROY='DESTROY'
    RETURN_HAND='RETURN_HAND'

@dataclass(frozen=True)
class Negation:
    kind: NegationKind
    source_disposition: SourceDisposition = SourceDisposition.NONE

@dataclass(frozen=True)
class LoweredNegation:
    lifecycle_action: str
    source_action: Optional[str]
    backend_side_effects: Tuple[str,...]
    status: Status

def lower_negation(n: Negation) -> LoweredNegation:
    if n.kind == NegationKind.NEGATE_EFFECT:
        if n.source_disposition != SourceDisposition.NONE:
            raise CapabilityError('NEGATE_EFFECT does not imply movement of the source; compose a separate operation if card text requires it')
        return LoweredNegation('suppress previous EffectContext effect only',None,
            ('vanilla suppress-only family 0x80C2C/others','raw runtime flag remains private'),Status.DESIGN_READY)
    if n.kind == NegationKind.NEGATE_ACTIVATION:
        if n.source_disposition == SourceDisposition.DESTROY:
            # canonical public convenience still lowers compositionally
            return LoweredNegation('negate previous activation + suppress + terminalize','destroy source with negate/counter destruction reason',
                ('C4790-style source notification remains backend-private',),Status.DESIGN_READY)
        if n.source_disposition == SourceDisposition.RETURN_HAND:
            return LoweredNegation('negate previous activation + suppress + terminalize','CA534 return source to Hand',
                ('Goblin Out of the Frying Pan vanilla anchor','C4790-style source notification remains backend-private'),Status.DESIGN_READY)
        return LoweredNegation('negate previous activation + suppress + terminalize',None,
            ('source disposition is independently composable',),Status.DESIGN_READY)
    if n.kind == NegationKind.NEGATE_ACTIVATION_AND_DESTROY:
        if n.source_disposition not in (SourceDisposition.NONE,SourceDisposition.DESTROY):
            raise CapabilityError('NEGATE_ACTIVATION_AND_DESTROY cannot request a conflicting source disposition')
        return LoweredNegation('negate previous activation + suppress + terminalize','destroy source with negate/counter destruction reason',
            ('vanilla generic resolver family 0x79DC8 / CA2A8',),Status.STATIC_PROVEN)
    raise CapabilityError('unknown negation')

class ReplacementKind(str, Enum):
    PREVENT_EFFECT_DAMAGE='PREVENT_EFFECT_DAMAGE'
    REDIRECT_DAMAGE_SPELL_OF_PAIN_COMPAT='REDIRECT_DAMAGE_SPELL_OF_PAIN_COMPAT'
    REDIRECT_DAMAGE_BARREL_BEHIND_DOOR_COMPAT='REDIRECT_DAMAGE_BARREL_BEHIND_DOOR_COMPAT'
    PREVENT_DAMAGE_BOARD_ERASER_COMPAT='PREVENT_DAMAGE_BOARD_ERASER_COMPAT'
    REPLACE_PREVIOUS_OPERATION_DARK_DEAL_COMPAT='REPLACE_PREVIOUS_OPERATION_DARK_DEAL_COMPAT'
    REPLACE_DESTRUCTION='REPLACE_DESTRUCTION'
    REPLACE_EFFECT_WITH='REPLACE_EFFECT_WITH'

@dataclass(frozen=True)
class Replacement:
    kind: ReplacementKind
    replacement_operation: Optional[str]=None

@dataclass(frozen=True)
class LoweredReplacement:
    policy: str
    status: Status
    public_general: bool


def lower_replacement(r: Replacement) -> LoweredReplacement:
    if r.kind == ReplacementKind.PREVENT_EFFECT_DAMAGE:
        return LoweredReplacement('InterceptionPolicyRegistry/PREVENT_EFFECT_DAMAGE',Status.DESIGN_READY,True)
    if r.kind in {
        ReplacementKind.REDIRECT_DAMAGE_SPELL_OF_PAIN_COMPAT,
        ReplacementKind.REDIRECT_DAMAGE_BARREL_BEHIND_DOOR_COMPAT,
        ReplacementKind.PREVENT_DAMAGE_BOARD_ERASER_COMPAT,
        ReplacementKind.REPLACE_PREVIOUS_OPERATION_DARK_DEAL_COMPAT,
    }:
        if r.replacement_operation is not None:
            raise CapabilityError('compatibility policy bodies do not accept arbitrary replacement operations')
        return LoweredReplacement('InterceptionPolicyRegistry/'+r.kind.value,Status.COMPAT_ONLY,False)
    if r.kind == ReplacementKind.REPLACE_DESTRUCTION:
        raise CapabilityError('generic destruction replacement is not frozen; Fake Trap is card-protocol-specific and Union substitution belongs to relation work')
    if r.kind == ReplacementKind.REPLACE_EFFECT_WITH:
        raise CapabilityError('arbitrary REPLACE_EFFECT_WITH(operation) remains OPEN')
    raise CapabilityError('unknown replacement')

# 6D model: immunity is explicitly multi-stage. This is a plan/capability description,
# not a claim that all source classes are runtime-proven yet.
@dataclass(frozen=True)
class ImmunityProfile:
    source_class: str  # SPELL / TRAP

@dataclass(frozen=True)
class LoweredImmunity:
    activation_attempt_policy: str
    resolution_policy: str
    continuous_modifier_policy: str
    relation_policy: str
    status: Status

def lower_immunity(i: ImmunityProfile) -> LoweredImmunity:
    if i.source_class not in ('SPELL','TRAP'):
        raise CapabilityError('v1 full source-class immunity is only modeled for SPELL/TRAP')
    return LoweredImmunity(
        activation_attempt_policy='do not erase sole activation candidate merely because custom source-class immunity exists',
        resolution_policy='apply native source-class immunity mask during resolution/revalidation',
        continuous_modifier_policy='skip source-bound class 6..13 stat contribution from immune source class',
        relation_policy='direct native lower-helper relation consumers receive source-class immunity mask',
        status=Status.DESIGN_READY,
    )
