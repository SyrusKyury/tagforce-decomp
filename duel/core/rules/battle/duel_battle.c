#include "duel_battle.h"

#include <stddef.h>
#include <string.h>

static BattleStatus set_target(Battle *b, TargetMode mode, CardRef target, ZoneId zone, uint32_t position)
{
    targets_init(&b->target, TARGET_POLICY_ALL);
    b->mode = mode;
    if (mode == TARGET_DIRECT) {
        return BATTLE_OK;
    }
    return targets_declare(&b->target, target, zone, position) == TARGETS_OK ? BATTLE_OK : BATTLE_INVALID_ARGUMENT;
}

BattleStatus battle_declare(Battle *b, CardRef attacker, uint8_t attacker_player, uint8_t defender_player, TargetMode mode,
                            CardRef target, ZoneId zone, uint32_t position)
{
    if (b == NULL || attacker.instance.value == 0u || attacker.incarnation.value == 0u || attacker_player > 1u || defender_player > 1u ||
        attacker_player == defender_player || (mode != TARGET_ATTACK && mode != TARGET_DEFENSE && mode != TARGET_DIRECT)) {
        return BATTLE_INVALID_ARGUMENT;
    }
    Battle nb;
    memset(&nb, 0, sizeof nb);
    nb.attacker = attacker;
    nb.attacker_player = attacker_player;
    nb.defender_player = defender_player;
    if (set_target(&nb, mode, target, zone, position) != BATTLE_OK) {
        return BATTLE_INVALID_ARGUMENT;
    }
    nb.state = B_DECLARED;
    *b = nb;
    return BATTLE_OK;
}

/* The attacker must be the declared incarnation and stand in a monster zone of the attacking player. */
static int attacker_stands(const Battle *b, const IdsRegistry *ids, const ZoneTable *zones)
{
    ZoneId at = {0u, 0u};
    if (ids_ref_check(ids, b->attacker) != IDS_OK || zones_locate(zones, b->attacker.instance, &at) != ZONES_OK) {
        return 0;
    }
    return at.kind == (uint8_t)ZONE_MONSTER && at.player == b->attacker_player;
}

BattleStatus battle_begin_damage(Battle *b, const IdsRegistry *ids, const ZoneTable *zones)
{
    if (b == NULL || ids == NULL || zones == NULL) {
        return BATTLE_INVALID_ARGUMENT;
    }
    if (b->state != B_DECLARED) {
        return BATTLE_BAD_STATE;
    }
    if (!attacker_stands(b, ids, zones)) {
        b->state = B_CANCELLED;
        return BATTLE_CANCELLED;
    }
    if (b->mode != TARGET_DIRECT) {
        TargetCheck c;
        if (targets_recheck(&b->target, ids, zones, &c) != TARGETS_OK) {
            return BATTLE_INVALID_ARGUMENT;
        }
        if (!c.resolves) {
            b->state = B_TARGET_GONE;
            return BATTLE_TARGET_GONE;
        }
    }
    if (dmg_begin(&b->dmg, b->attacker_player, b->defender_player, b->mode) != DMG_OK) {
        return BATTLE_INVALID_ARGUMENT;
    }
    b->reads = 0u;
    b->state = B_DAMAGE;
    return BATTLE_OK;
}

BattleStatus battle_confirm(Battle *b, const IdsRegistry *ids, const ZoneTable *zones)
{
    if (b == NULL || ids == NULL || zones == NULL) {
        return BATTLE_INVALID_ARGUMENT;
    }
    if (b->state != B_DAMAGE) {
        return BATTLE_BAD_STATE;
    }
    if (b->dmg.calculated) {
        return BATTLE_OK;
    }
    int stands = attacker_stands(b, ids, zones);
    if (stands && b->mode != TARGET_DIRECT) {
        TargetCheck c;
        if (targets_recheck(&b->target, ids, zones, &c) != TARGETS_OK) {
            return BATTLE_INVALID_ARGUMENT;
        }
        stands = c.resolves;
    }
    if (!stands) {
        b->state = B_CANCELLED;
        return BATTLE_CANCELLED;
    }
    return BATTLE_OK;
}

BattleStatus battle_replay(Battle *b, TargetMode mode, CardRef target, ZoneId zone, uint32_t position)
{
    if (b == NULL || (mode != TARGET_ATTACK && mode != TARGET_DEFENSE && mode != TARGET_DIRECT)) {
        return BATTLE_INVALID_ARGUMENT;
    }
    if (b->state != B_TARGET_GONE) {
        return BATTLE_BAD_STATE;
    }
    if (b->replays >= BATTLE_MAX_REPLAYS) {
        return BATTLE_REPLAY_LIMIT;
    }
    TargetSet keep = b->target;
    TargetMode keep_mode = b->mode;
    if (set_target(b, mode, target, zone, position) != BATTLE_OK) {
        b->target = keep;
        b->mode = keep_mode;
        return BATTLE_INVALID_ARGUMENT;
    }
    b->replays++;
    b->state = B_DECLARED;
    return BATTLE_OK;
}

BattleStatus battle_step(Battle *b, BattleReadFn read, void *user)
{
    if (b == NULL || read == NULL) {
        return BATTLE_INVALID_ARGUMENT;
    }
    if (b->state != B_DAMAGE) {
        return BATTLE_BAD_STATE;
    }
    int32_t atk = 0, val = 0;
    if (b->dmg.step == DS_BEFORE_CALC) {                  /* the next advance enters the calculation */
        b->reads++;
        if (read(user, &atk, &val) != 0 || atk < 0 || val < 0) {
            b->reads--;
            return BATTLE_READ_FAILED;
        }
    }
    if (dmg_advance(&b->dmg, atk, val) != DMG_OK) {
        return BATTLE_BAD_STATE;
    }
    if (b->dmg.step == DS_DONE) {
        b->state = B_FINISHED;
    }
    return BATTLE_OK;
}

BattleStatus battle_result(const Battle *b, DamageOutcome *out)
{
    if (b == NULL || out == NULL) {
        return BATTLE_INVALID_ARGUMENT;
    }
    memset(out, 0, sizeof *out);
    if (b->state != B_DAMAGE && b->state != B_FINISHED) {
        return BATTLE_BAD_STATE;
    }
    return dmg_outcome(&b->dmg, out) == DMG_OK ? BATTLE_OK : BATTLE_BAD_STATE;
}
