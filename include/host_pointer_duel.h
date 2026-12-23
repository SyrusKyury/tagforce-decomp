/* Which card or zone of the duel field is under the pointer, for the port only (docs/features/F335/FEATURE.md, sections 4.5 and 6.3).
   Pure functions over numbers the caller copies from the game; game thread only. */
#ifndef HOST_POINTER_DUEL_H
#define HOST_POINTER_DUEL_H

/* A higher layer is in front of every lower one, whatever the distance: the hand is drawn over the field. */
#define HOST_DUEL_FIELD 0
#define HOST_DUEL_HAND 1

/* A card, or the place for one: 62 x 88 units around pos, flat in its own XZ plane (dd_card_quad.c), turned by rot. */
typedef struct HostDuelTarget {
    float pos[3];
    float rot[4];  /* unit quaternion x, y, z, w, as DdCobj.rot and dd_slot_xform give it */
    int layer;     /* HOST_DUEL_* */
    int location;  /* the caller's own; not read here */
} HostDuelTarget;

/* Game pixel of a point, with the constants of the action window (func_088215A0). mvp: model, view and projection multiplied as there,
   columns first. 0 when the point is not in front of the camera or the matrix is not usable; out is then not written. */
int host_duel_project(const float mvp[16], const float p[3], float out[2]);
/* Index of the target in front at the pixel, or -1. Of equally near ones the first. A target partly behind the camera is not picked. */
int host_duel_pick(const float mvp[16], const HostDuelTarget *targets, int n, float x, float y);

#endif
