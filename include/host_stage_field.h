/* People of the map that a scene of the player moves (host_stage.h). A part of src/libfield/f_npc.c, only for the port.
   A walk is a path of cells found once, when it begins; where there is none he goes straight there, so that a scene never stops. */
#ifndef HOST_STAGE_FIELD_H
#define HOST_STAGE_FIELD_H
#include "host_stage.h"
#include "host_pointer_path.h"

#define STAGE_WALKS 33                 /* the people of the map and the player */
#define STAGE_PATH 256
#define STAGE_STEP 0.05f               /* a frame, as the people of the map walk; running twice as much */

static struct StageWalk {
    int who;                           /* 0: free */
    int run, n, at;
    int wander;                        /* how far he walks around by himself, for afterwards */
    int dir;                           /* at the end, -1 as he comes */
    float done;                        /* of the way to the next cell, 0 to 1 */
    Vec3 from;
    unsigned char x[STAGE_PATH], z[STAGE_PATH];
} stage_walks[STAGE_WALKS];
static int stage_mine[32];             /* kind of those that the scene brought */
static int stage_talk[3];              /* who is talked to, while another one is loaded */

void fld_player_mark_cells(int v);
int fld_map_attr(int x, int z);
void *fld_map_cells(void);
int fld_dir_from_vec(Vec3 *v, int diag);

void fpic_host(int n);
int fpic_idle(void);

void host_stage_reset(void)
{
    memset(stage_walks, 0, sizeof stage_walks);
    memset(stage_mine, 0, sizeof stage_mine);
}

static FieldChr *stage_chr(int who)
{
    FieldNpc *n;

    if (who == HOST_STAGE_PLAYER)
        return field_player.active ? &field_player.c : 0;
    n = fld_npc_find(who);
    return n != 0 ? &n->m.c : 0;
}

static struct StageWalk *stage_walk(int who)
{
    int i;

    for (i = 0; i < STAGE_WALKS; i++)
        if (stage_walks[i].who == who)
            return &stage_walks[i];
    return 0;
}

static int stage_inside(int x, int z)
{
    FieldMap *m = fld_map_get();

    return m != 0 && x >= 0 && z >= 0 && x < m->w && z < m->h && x < 256 && z < 256;
}

/* He stands in a cell, also for what the map keeps about him. */
static void stage_at(int who, int x, int z)
{
    FieldNpc *n = who != HOST_STAGE_PLAYER ? fld_npc_find(who) : 0;

    if (n != 0) {
        fld_cell_mark(n->xac, n->xb0, 0);
        n->xac = n->xb4 = x;
        n->xb0 = n->xb8 = z;
        n->m.x9c = x;
        n->xa0 = z;
        n->xbc = 0;
    }
}

static void stage_turn(int who, int dir)
{
    FieldChr *c = stage_chr(who);
    FieldNpc *n = who != HOST_STAGE_PLAYER ? fld_npc_find(who) : 0;

    if (c == 0 || dir < 0)
        return;
    c->dir = n != 0 ? (dir & 7) | 1 : dir & 7;           /* the people of the map have pictures for four directions, the odd ones */
    if (n != 0 && n->turned) {
        n->saved_dir = c->dir;                          /* he was turned to the player and would turn back */
        n->saved_anim = 0;
    }
}

static void stage_stop(struct StageWalk *w)
{
    FieldChr *c = stage_chr(w->who);

    if (c != 0) {
        c->anim = 0;
        stage_turn(w->who, w->dir >= 0 ? w->dir : c->dir);
        if (w->who != HOST_STAGE_PLAYER)
            fld_npc_find(w->who)->xa4 = w->wander;
    }
    w->who = 0;
}

static void stage_move(int who, FieldChr *c, Vec3 *to)
{
    if (who == HOST_STAGE_PLAYER)
        fld_player_mark_cells(0);
    c->pos = *to;
    if (who == HOST_STAGE_PLAYER)
        fld_player_mark_cells(1);
}

/* The cells from where he is to x, z, into w. */
static void stage_path(struct StageWalk *w, FieldChr *c, int x, int z)
{
    static unsigned char cells[HOST_PATH_CELLS];
    static unsigned short path[HOST_PATH_CELLS];
    FieldMap *m = fld_map_get();
    HostPathMap map;
    int cx, cz, i, goal, n = -1;

    fld_pos_to_cell(c->pos.x, c->pos.z, &cx, &cz);
    memset(&map, 0, sizeof map);
    map.w = map.h = HOST_PATH_SIDE;
    map.x0 = (cx + x) / 2 - map.w / 2;
    map.z0 = (cz + z) / 2 - map.h / 2;
    map.cells = cells;
    map.heights = (const float *)fld_map_cells();
    map.vertex_w = m->vw;
    map.vertex_h = m->vw != 0 ? m->n_vert / m->vw : 0;
    for (i = 0; i < HOST_PATH_CELLS; i++) {
        int px = map.x0 + i % map.w, pz = map.z0 + i / map.w, attr;

        cells[i] = HOST_PATH_BLOCKED;
        if (!stage_inside(px, pz) || !fld_map_walkable(px, pz, 1))
            continue;
        attr = fld_map_attr(px, pz);
        if ((attr != 3 && attr != 5) || (px == x && pz == z) || (px == cx && pz == cz))
            cells[i] = HOST_PATH_FREE;
    }
    goal = x - map.x0 + (z - map.z0) * map.w;
    if (x >= map.x0 && z >= map.z0 && x < map.x0 + map.w && z < map.z0 + map.h && cx >= map.x0 && cz >= map.z0 && cx < map.x0 + map.w && cz < map.z0 + map.h)
        n = host_path_find(&map, cx - map.x0 + (cz - map.z0) * map.w, &goal, 1, path, HOST_PATH_CELLS);
    if (n < 0 || n > STAGE_PATH) {
        w->n = 1;
        w->x[0] = (unsigned char)x;
        w->z[0] = (unsigned char)z;
        return;
    }
    for (w->n = n, i = 0; i < n; i++) {
        w->x[i] = (unsigned char)(map.x0 + path[i] % map.w);
        w->z[i] = (unsigned char)(map.z0 + path[i] / map.w);
    }
}

static void stage_leave(int i)
{
    FieldNpc *n = &field_npcs.npc[i];
    struct StageWalk *w = stage_walk(n->m.c.kind);

    if (w != 0)
        w->who = 0;
    fld_cell_mark(n->xac, n->xb0, 0);
    if (field_npcs.talking && field_npcs.talk_id == n->m.c.kind) {        /* fld_npc_turn_back would look for him */
        field_npcs.talking = 0;
        field_npcs.talk_id = 0;
    }
    if (n->path) {
        fld_free(n->path);
        n->path = 0;
    }
    fld_chr_reset(&n->m.c);
    n->m.c.visible = n->m.active = 0;
    n->turned = 0;
    stage_mine[i] = 0;
}

int host_stage_start(HostStage *s)
{
    FieldNpcs *b = &field_npcs;
    FieldChr *c = s->what != HOST_STAGE_PICTURE ? stage_chr(s->who) : 0, *other;
    struct StageWalk *w = s->who > 0 ? stage_walk(s->who) : 0;
    Vec3 v;
    int i;

    switch (s->what) {
    case HOST_STAGE_LOOK:
        s->there = c != 0 ? 1 : fld_npc_free_slot() >= 0 ? 0 : -1;
        stage_talk[0] = b->talk_id;
        stage_talk[1] = b->talk_dir;
        stage_talk[2] = b->talking;
        break;
    case HOST_STAGE_LOADED:
        b->talk_id = stage_talk[0];
        b->talk_dir = stage_talk[1];
        b->talking = stage_talk[2];
        for (i = 0; i < 32; i++)
            if (b->npc[i].m.active && b->npc[i].m.c.kind == s->who)
                stage_mine[i] = s->who;
        break;
    case HOST_STAGE_PLACE:
        if (c == 0 || !stage_inside(s->x, s->z))
            break;
        if (w != 0)
            stage_stop(w);
        fld_pos_set(&v, s->x, s->z);
        stage_at(s->who, s->x, s->z);
        stage_move(s->who, c, &v);
        c->visible = 1;
        c->anim = 0;
        stage_turn(s->who, s->dir);
        break;
    case HOST_STAGE_WALK:
        if (c == 0 || !stage_inside(s->x, s->z))
            break;
        if (w != 0)
            stage_stop(w);
        w = stage_walk(0);
        if (w == 0)
            break;
        memset(w, 0, sizeof *w);
        stage_path(w, c, s->x, s->z);
        w->who = s->who;
        w->run = s->run;
        w->dir = s->dir;
        w->from = c->pos;
        if (s->who != HOST_STAGE_PLAYER) {
            w->wander = fld_npc_find(s->who)->xa4;
            fld_npc_find(s->who)->xa4 = 0;             /* or his own steps would go on in between */
        }
        if (w->n == 0)
            stage_stop(w);
        break;
    case HOST_STAGE_TURN:
        if (c == 0)
            break;
        if (s->dir == 8) {
            other = stage_chr(s->x);
            if (other == 0 || other == c)
                break;
            vec3_sub(&v, &other->pos, &c->pos);
            stage_turn(s->who, fld_dir_from_vec(&v, s->who != HOST_STAGE_PLAYER));
        } else {
            stage_turn(s->who, s->dir);
        }
        break;
    case HOST_STAGE_PICTURE:
        fpic_host(s->who);
        break;
    case HOST_STAGE_LEAVE:
        for (i = 0; i < 32; i++)
            if (s->who == 0 ? stage_mine[i] != 0 && b->npc[i].m.active : b->npc[i].m.active && b->npc[i].m.c.kind == s->who)
                stage_leave(i);
        break;
    }
    return 1;
}

int host_stage_done(HostStage *s)
{
    int i;

    if (s != 0 && s->what == HOST_STAGE_PICTURE)
        return fpic_idle();
    if (s == 0 || s->what != HOST_STAGE_WAIT)
        return 1;
    for (i = 0; i < STAGE_WALKS; i++)
        if (stage_walks[i].who != 0 && (s->who == 0 || stage_walks[i].who == s->who))
            return 0;
    return 1;
}

int host_stage_player_walks(void) { return stage_walk(HOST_STAGE_PLAYER) != 0; }

void host_stage_update(void)
{
    int i;

    for (i = 0; i < STAGE_WALKS; i++) {
        struct StageWalk *w = &stage_walks[i];
        FieldChr *c;
        Vec3 to, d;
        float far, step = w->run ? 2.0f * STAGE_STEP : STAGE_STEP;

        if (w->who == 0)
            continue;
        c = stage_chr(w->who);
        if (c == 0) {
            w->who = 0;
            continue;
        }
        fld_pos_set(&to, w->x[w->at], w->z[w->at]);
        vec3_sub(&d, &to, &w->from);
        d.y = 0.0f;
        far = fld_vec3_len(&d);
        if (far > 0.001f)
            c->dir = fld_dir_from_vec(&d, w->who != HOST_STAGE_PLAYER);
        c->anim = 1;
        c->run = w->run;
        w->done = far > step ? w->done + step / far : 1.0f;
        if (w->done >= 1.0f) {
            stage_at(w->who, w->x[w->at], w->z[w->at]);
            stage_move(w->who, c, &to);
            w->from = to;
            w->done = 0.0f;
            if (++w->at >= w->n) {
                c->run = 0;
                stage_stop(w);
            }
        } else {
            vec3_lerp(&d, &w->from, &to, w->done);
            stage_move(w->who, c, &d);
        }
    }
}
#endif
