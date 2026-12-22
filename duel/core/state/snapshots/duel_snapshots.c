#include "duel_snapshots.h"

#include <stddef.h>
#include <string.h>

static bool viewer_valid(const TeamLayout *layout, uint8_t viewer)
{
    return viewer == VIEW_PUBLIC || viewer < layout->player_count;
}

bool snap_can_read(uint8_t viewer, uint8_t owner, ZoneKind kind, bool face_up)
{
    if (!view_can_see(viewer, owner, kind)) {
        return false;
    }
    return face_up || viewer == owner;
}

static void fill(CardSnapshot *out, uint8_t player, uint8_t kind, uint16_t position, bool readable, uint32_t instance,
                 uint32_t incarnation, bool face_up, const CardData *printed, const CardData *effective)
{
    memset(out, 0, sizeof *out);
    out->player = player;
    out->kind = kind;
    out->position = position;
    if (readable) {
        out->visible = 1u;
        out->instance = instance;
        out->incarnation = incarnation;
        out->face_up = face_up ? 1u : 0u;
        out->printed = *printed;
        out->effective = *effective;
    }
}

SnapStatus snap_take(const ZoneTable *table, const TeamLayout *layout, uint8_t viewer, CardRef ref, bool face_up,
                     const CardData *printed, const CardData *effective, CardSnapshot *out)
{
    ZoneId where;
    uint32_t pos;
    uint32_t i;
    if (table == NULL || layout == NULL || printed == NULL || effective == NULL || out == NULL ||
        ref.instance.value == 0u || ref.incarnation.value == 0u) {
        return SNAP_INVALID_ARGUMENT;
    }
    if (!viewer_valid(layout, viewer)) {
        return SNAP_UNKNOWN_VIEWER;
    }
    if (zones_locate(table, ref.instance, &where) != ZONES_OK) {
        return SNAP_NOT_PLACED;
    }
    pos = 0u;
    for (i = 0u; i < ZONES_MAX_CAPACITY; i++) {
        InstanceId at;
        if (zones_at(table, where, i, &at) == ZONES_OK && at.value == ref.instance.value) {
            pos = i;
            break;
        }
    }
    fill(out, where.player, where.kind, (uint16_t)pos, snap_can_read(viewer, where.player, (ZoneKind)where.kind, face_up),
         ref.instance.value, ref.incarnation.value, face_up, printed, effective);
    return SNAP_OK;
}

void lki_init(LkiStore *store)
{
    if (store != NULL) {
        memset(store, 0, sizeof *store);
    }
}

SnapStatus lki_record(LkiStore *store, CardRef ref, ZoneId zone, uint32_t position, bool face_up, const CardData *printed,
                      const CardData *effective)
{
    LkiRecord *r;
    if (store == NULL || printed == NULL || effective == NULL || ref.instance.value == 0u || ref.incarnation.value == 0u ||
        zone.kind >= ZONE_KIND_COUNT || position > 0xFFFFu || store->next >= LKI_MAX) {
        return SNAP_INVALID_ARGUMENT;
    }
    r = &store->rec[store->next];
    memset(r, 0, sizeof *r);
    r->used = 1u;
    r->face_up = face_up ? 1u : 0u;
    r->player = zone.player;
    r->kind = zone.kind;
    r->position = (uint16_t)position;
    r->instance = ref.instance.value;
    r->incarnation = ref.incarnation.value;
    r->printed = *printed;
    r->effective = *effective;
    store->next = (store->next + 1u) % LKI_MAX;
    return SNAP_OK;
}

SnapStatus lki_get(const LkiStore *store, const TeamLayout *layout, uint8_t viewer, CardRef ref, CardSnapshot *out)
{
    uint32_t k;
    if (store == NULL || layout == NULL || out == NULL || ref.instance.value == 0u || ref.incarnation.value == 0u ||
        store->next >= LKI_MAX) {
        return SNAP_INVALID_ARGUMENT;
    }
    if (!viewer_valid(layout, viewer)) {
        return SNAP_UNKNOWN_VIEWER;
    }
    /* newest first: walk backwards from the slot before `next` */
    for (k = 1u; k <= LKI_MAX; k++) {
        const LkiRecord *r = &store->rec[(store->next + LKI_MAX - k) % LKI_MAX];
        if (r->used != 0u && r->instance == ref.instance.value && r->incarnation == ref.incarnation.value) {
            fill(out, r->player, r->kind, r->position, snap_can_read(viewer, r->player, (ZoneKind)r->kind, r->face_up != 0u),
                 r->instance, r->incarnation, r->face_up != 0u, &r->printed, &r->effective);
            return SNAP_OK;
        }
    }
    return SNAP_NOT_FOUND;
}
