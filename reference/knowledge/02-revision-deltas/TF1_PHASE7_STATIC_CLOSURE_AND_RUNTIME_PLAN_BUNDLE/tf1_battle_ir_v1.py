from dataclasses import dataclass, field
from enum import Enum
from typing import Optional, Tuple

class CapabilityError(ValueError):
    pass

class Evidence(str, Enum):
    RUNTIME_PROVEN = 'RUNTIME_PROVEN'
    STATIC_IMPLEMENTED = 'STATIC_PROVEN_IMPLEMENTATION'
    STATIC_ARCH = 'STATIC_PROVEN_ARCHITECTURE'
    DESIGN_READY = 'DESIGN_READY'
    BACKEND_INTERNAL = 'BACKEND_INTERNAL'
    OPEN = 'OPEN_COMPILE_ERROR'

class AttackQuota(str, Enum):
    VANILLA = 'VANILLA'
    TWICE = 'TWICE'
    EACH_OPPONENT_MONSTER_ONCE = 'EACH_OPPONENT_MONSTER_ONCE'
    PER_EQUIP = 'PER_EQUIP'
    PER_SELF_COPY_GY = 'PER_SELF_COPY_GY'
    MAX_N = 'MAX_N'

class DamageTransform(str, Enum):
    NONE = 'NONE'
    HALF_OUTGOING_POST_NATIVE_FINAL = 'HALF_OUTGOING_POST_NATIVE_FINAL'
    DOUBLE_OUTGOING_POST_NATIVE_FINAL = 'DOUBLE_OUTGOING_POST_NATIVE_FINAL'

class BattleWindow(str, Enum):
    ATTACK_DECLARED = 'ON_ATTACK_DECLARED'              # event 0x12
    BATTLE_STEP = 'ON_BATTLE_STEP'                      # event 0x13
    DAMAGE_STEP_STARTED = 'ON_DAMAGE_STEP_STARTED'      # event 0x14
    DAMAGE_CALCULATION = 'ON_DAMAGE_CALCULATION'        # event 0x0D
    BATTLE_REVEAL_PROCESSING = 'BATTLE_FACEUP_REVEAL_EFFECT_PROCESSING' # direct 0x15
    DAMAGE_PENDING = 'ON_BATTLE_DAMAGE_PENDING'         # event 0x0E
    DAMAGE_APPLIED = 'ON_BATTLE_DAMAGE_APPLIED'         # event 0x0F
    BATTLE_DESTROYED_SENT = 'ON_BATTLE_DESTROYED_AND_SENT' # event 0x16
    BATTLE_PHASE_ENDING = 'ON_BATTLE_PHASE_ENDING'      # event 0x17

@dataclass(frozen=True)
class AttackRules:
    cannot_attack: bool = False
    must_attack_if_able: bool = False
    can_attack_directly_optional: bool = False
    cannot_attack_directly: bool = False
    target_predicate: Optional[str] = None
    quota: AttackQuota = AttackQuota.VANILLA
    quota_value: Optional[int] = None

@dataclass(frozen=True)
class DamageRules:
    piercing: bool = False
    transform: DamageTransform = DamageTransform.NONE
    # These are intentionally bounded profiles, not a single NO_BATTLE_DAMAGE bool.
    prevent_to_controller_profile: bool = False
    prevent_involving_self_profile: bool = False
    reflect_involving_self_profile: bool = False

@dataclass(frozen=True)
class BattleEffectIR:
    attack: AttackRules = field(default_factory=AttackRules)
    damage: DamageRules = field(default_factory=DamageRules)
    cannot_be_destroyed_by_battle: bool = False
    trigger_window: Optional[BattleWindow] = None

@dataclass(frozen=True)
class LoweringPlan:
    adapters: Tuple[str, ...]
    notes: Tuple[str, ...] = ()


def validate(ir: BattleEffectIR) -> None:
    a, d = ir.attack, ir.damage
    if a.can_attack_directly_optional and a.cannot_attack_directly:
        raise CapabilityError('optional-direct and cannot-direct are contradictory')
    if a.quota == AttackQuota.MAX_N:
        if a.quota_value is None or not (1 <= a.quota_value <= 255):
            raise CapabilityError('MAX_N requires 1..255')
    elif a.quota_value is not None:
        raise CapabilityError('quota_value is only valid for MAX_N')
    # The static family exists, but mixed custom quota policies are represented by one enum
    # so the IR cannot silently stack undefined precedence.
    if d.reflect_involving_self_profile and d.prevent_involving_self_profile:
        raise CapabilityError('reflect and prevent-involving-self precedence is not normalized')
    if d.reflect_involving_self_profile and d.prevent_to_controller_profile:
        raise CapabilityError('reflect and player-level prevention precedence is not normalized')


def lower(ir: BattleEffectIR) -> LoweringPlan:
    validate(ir)
    a, d = ir.attack, ir.damage
    out, notes = [], []
    if a.cannot_attack:
        out.append('E4994_ATTACK_BLOCK_GATE[0x6001]')
    if a.can_attack_directly_optional:
        out.append('E6D24_OPTIONAL_DIRECT_ADAPTER[0x6011]')
    if a.cannot_attack_directly:
        out.extend(('E6CE0_DIRECT_VETO[0x6014]', 'E6D24_DIRECT_VETO[0x6014]'))
    if a.target_predicate is not None:
        out.append(f'E5D3C_POST_VANILLA_TARGET_FILTER[{a.target_predicate}]')
    if a.must_attack_if_able:
        out.append('0x31F4C_MANDATORY_ATTACK_MANAGER->E4E0C[0x6015]')
    quota_map = {
        AttackQuota.VANILLA: None,
        AttackQuota.TWICE: 'MULTIATTACK_TWICE[0x600C]',
        AttackQuota.EACH_OPPONENT_MONSTER_ONCE: 'MULTIATTACK_EACH_OPPONENT_ONCE[0x600D]',
        AttackQuota.PER_EQUIP: 'MULTIATTACK_PER_EQUIP[0x600E]',
        AttackQuota.PER_SELF_COPY_GY: 'MULTIATTACK_PER_SELF_COPY_GY[0x600F]',
        AttackQuota.MAX_N: f'MULTIATTACK_MAX_N[0x6010,value={a.quota_value}]',
    }
    q = quota_map[a.quota]
    if q: out.append(q)
    if d.piercing:
        out.append('PIERCING_NATIVE_GENERATION_GATE[0x6012]')
    if d.transform == DamageTransform.HALF_OUTGOING_POST_NATIVE_FINAL:
        out.append('POST_NATIVE_FINAL_DAMAGE_HALF[0x6017]')
    elif d.transform == DamageTransform.DOUBLE_OUTGOING_POST_NATIVE_FINAL:
        out.append('POST_NATIVE_FINAL_DAMAGE_DOUBLE[0x6016]')
    if d.prevent_to_controller_profile:
        out.append('BOUNDED_PLAYER_BATTLE_DAMAGE_PREVENTION_PROFILE')
        notes.append('STATIC architecture only; exact profile/lifetime must be selected, not generic NO_BATTLE_DAMAGE')
    if d.prevent_involving_self_profile:
        out.append('BOUNDED_SELF_BATTLE_DAMAGE_PREVENTION_PROFILE')
        notes.append('STATIC architecture only; battle-involving-self scope')
    if d.reflect_involving_self_profile:
        out.append('BOUNDED_SELF_BATTLE_DAMAGE_REFLECT_PROFILE')
        notes.append('STATIC architecture only; receiver rewrite in BattleDamageRecord builder')
    if ir.cannot_be_destroyed_by_battle:
        out.append('BATTLE_DESTRUCTION_RESULT_CLEAR[0x600B]')
    if ir.trigger_window is not None:
        out.append(f'BATTLE_WINDOW[{ir.trigger_window.value}]')
    return LoweringPlan(tuple(out), tuple(notes))

# Explicit operations that are not persistent rules.
OP_ZERO_CURRENT_BATTLE_DAMAGE = 'CMD0x27_ZERO_CURRENT_BATTLE_DAMAGE'
OP_REDIRECT_ATTACK_TARGET = 'CMD0x19_REDIRECT_ATTACK_TARGET'
# Replay bookkeeping is intentionally not public.
BACKEND_ATTACK_REPLAY = 'NATIVE_REVALIDATION_AFTER_BATTLE_CONTEXT_MUTATION'

# Compile-error surfaces: deliberately not approximated.
UNSUPPORTED_PUBLIC = {
    'GENERIC_NO_BATTLE_DAMAGE': 'split into reactive/player/self-scoped policies first',
    'RAW_ATTACK_REPLAY_FLAG': 'replay is backend revalidation protocol',
    'RAW_FORCE_ATTACKER_MODE': 'CMD0x1A semantics remain bounded/specialized',
    'RAW_UPDATE_MONSTER_ATTACK_STATE_MODE': 'CMD0x1B mode enum not normalized',
    'RAW_BATTLE_SKIP_DAMAGE_TRANSITION': 'CMD0x1F bounded specialized family',
    'RAW_BATTLE_RESPONSE_TRANSITION': 'CMD0x20 canonical state/mode not fully normalized',
    'GENERIC_REPLACE_BATTLE_DESTRUCTION': 'use rule gate or Phase6 DESTROY composition; no raw +0x2C marker',
    'EXACT_VANILLA_DAMAGE_TRANSFORM_PRIORITY': 'not claimed across every concurrent vanilla modifier',
    'PRECISE_BEFORE_DAMAGE_CALCULATION_ALIAS': 'must bind to a proven narrower window before public exposure',
}
