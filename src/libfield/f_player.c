// @range 0x0880AC74-0x0880BB98
// @data 0x0883A51C-0x0883A534
/* The player character: setup, drawing, input lock, the effect attached to it, the marks it leaves
   on the cells under it, its per-frame update, the stick input and the movement. */
#include "libfield.h"
#ifndef __MWERKS__
#include "host_pointer.h"
#include "host_characters.h"
#include "host_pointer_path.h"
#include "host_pointer_field.h"
#include "host_stage.h"
#endif
void fld_chr_update(FieldChr *c);

void fld_player_update(void);                  /* 0x0880AC94 */
void fld_player_loaded_a(int *file, FieldChr *c);
void fld_player_loaded_b(int *file, FieldChr *c);
void fld_fx_free(int fx);                      /* 0x088271DC */
int fld_fx_attach(FieldChr *c, int kind, int b);      /* 0x08827144 */
void fld_cell_mark(int cx, int cz, int v);     /* 0x0881CE28 */
PadState *pad_get(void);
int region_get(void);
void fld_dir_vec(Vec3 *out, int i);
float fld_stick_axis(int v);
#ifdef __MWERKS__
void fld_chr_collide(Vec3 *out, Vec3 *vel, Vec3 *pos, float r, int flag);
#else
void fld_chr_collide(Vec3 *out, Vec3 *vel, Vec3 *pos, float r);
#define fld_chr_collide(a0, a1, a2, a3, a4) fld_chr_collide(a0, a1, a2, a3) /* port: the definition takes 4 arguments, the rest are not read */
#endif
void fld_npc_near(FieldNpc **out, int *n, FieldNpc *p, float r);
int fld_dir_nearest(Vec3 *v);
Vec3 *vec3_cross_nw(Vec3 *out, Vec3 *a, Vec3 *b);
Vec3 *vec3_zero(Vec3 *out);

void fld_player_init(void)
{
    memset(&field_player, 0, sizeof(FieldPlayer));
#ifndef __MWERKS__
    host_here[0] = 0;
#endif
}

void fld_player_reset(void)
{
    fld_chr_reset(&field_player.c);
}

void fld_player_input(void);
void fld_player_fx(int kind, int b);
void fld_player_mark_cells(int v);
void fld_player_move(void);
void fld_player_seek(void);
int fld_bg_id(void);
int fld_bg_event(int bg, int cx, int cz);
int fld_story_flag(int id, int arg);
int fld_fx_kind(FieldFx *fx);

#ifndef __MWERKS__
/* ---- click to walk ---- */

#define WALK_WINDOW HOST_PATH_SIDE
#define WALK_SEEN 40                   /* cells of the window that can be on the screen */
#define WALK_REACHED 0.1f              /* one step */
#define WALK_PATIENCE 30               /* frames without getting closer */
#define WALK_LEGS 4

typedef enum { WALK_NO, WALK_PLACE, WALK_PERSON, WALK_EVENT } WalkAim;

static struct {
    WalkAim aim;
    int arrived;                       /* the path is walked: fld_walk_mouse acts */
    int run;
    int bg;                            /* the room it belongs to */
    int x, z;                          /* the cell to reach; that of the person when the path was made */
    int person;                        /* its kind, as in fld_npc_find */
    int talk;                          /* there it talks at once, without the menu */
    int leg;                           /* paths made because the last one could not reach the end */
    float far;                         /* from the end of the last leg to the aim */
    int stuck;                         /* searched again because something was in the way */
    int closed_x, closed_z;            /* the cell where that happened, -1 none */
    int waited;                        /* frames without getting closer */
    float left;                        /* the shortest rest of the way so far */
    int x0, z0;                        /* the window of the path */
    int n, at;                         /* cells of the path, those done */
    unsigned short path[HOST_PATH_CELLS];
} walk;

static unsigned char walk_cells[HOST_PATH_CELLS];

int fld_cell_marked(int cx, int cz);
int fld_cell_door(int cx, int cz);
int fld_map_walkable(int x, int z, int flag);
void *fld_map_cells(void);
void fld_pos_set(Vec3 *p, int cx, int cz);
int fld_npc_facing_id(FieldNpc *p);
FieldNpc *fld_npc_find(int id);
void fld_npc_all(FieldNpc **out, int *n);
int fld_chr_kind(int id);
int fld_item_take_a(int cx, int cz, int take);
int fld_item_take_b(int cx, int cz, int take);
void *fld_dl_quad(void *list, void *verts);
unsigned short region_pick_value(int flag);

void fld_walk_cancel(void)
{
    walk.aim = WALK_NO;
    walk.arrived = 0;
}

/* What fld_chr_collide lets the player walk on, without the cells where a person stands. */
static int walk_cell(int x, int z)
{
    FieldMap *m = fld_map_get();
    int bg = fld_bg_id(), attr;

    if (m == 0 || x < 0 || z < 0 || x >= m->w || z >= m->h || !fld_map_walkable(x, z, 1))
        return HOST_PATH_BLOCKED;
    attr = fld_map_attr(x, z);
    if (attr == 3 || attr == 5 || (x == walk.closed_x && z == walk.closed_z))
        return HOST_PATH_BLOCKED;
    if ((bg == 12 || bg == 37) && x == 15 && z >= 11 && z < 26)
        return HOST_PATH_BLOCKED;      /* fld_player_update never lets the player go there */
    return fld_cell_marked(x, z) || fld_cell_door(x, z) != -1 ? HOST_PATH_EXIT : HOST_PATH_FREE;
}

/* A window of `side` cells with the player in the middle. */
static void walk_map(HostPathMap *map, int side, int with_cells)
{
    FieldMap *m = fld_map_get();
    int cx, cz, i;

    memset(map, 0, sizeof(*map));
    fld_pos_to_cell(field_player.c.pos.x, field_player.c.pos.z, &cx, &cz);
    map->x0 = cx - side / 2;
    map->z0 = cz - side / 2;
    map->w = map->h = side;
    map->cells = walk_cells;
    if (m != 0 && m->vw != 0) {
        map->heights = (const float *)fld_map_cells();
        map->vertex_w = m->vw;
        map->vertex_h = m->n_vert / m->vw;
    }
    for (i = 0; with_cells && i < side * side; i++)
        walk_cells[i] = walk_cell(map->x0 + i % side, map->z0 + i / side);
}

/* The rectangle where fld_chr_draw shows a character that stands at the pixel (x, y), from the quads of f_chrdraw.c: 64 pixels for one
   unit to the side and 64 * sqrt(2 / 3) for one unit up. */
static int walk_on_figure(FieldChr *c, float x, float y)
{
    switch (fld_chr_kind(c->id)) {
    case 0:                            /* fld_chr_model_quads: -0.398 to 0.402 by -0.178 to 1.429 units */
        return host_pointer_in((int)x - 26, (int)y - 75, 52, 85);
    case 1:                            /* fld_chr_sprite_quad: 25 pixels left to 26 right, 12 below to 68 above */
        return host_pointer_in((int)x - 25, (int)y - 68, 51, 80);
    default:                           /* fld_sprite_quad: 4 by 3.27 units, from 0.25 under the ground */
        return host_pointer_in((int)x - 128, (int)y - 158, 256, 171);
    }
}

/* The person under the pointer, the nearest to the camera, or 0. */
static FieldNpc *walk_person(void)
{
    FieldNpc *all[32], *best = 0;
    float at[2], depth, nearest = 0.0f;
    int n, i;

    fld_npc_all(all, &n);
    for (i = 0; i < n; i++) {
        FieldChr *c = &all[i]->m.c;

        host_path_project((const float *)&field_player.c.pos, (const float *)&c->pos, at);
        depth = c->pos.x + c->pos.y + c->pos.z;
        if (c->visible && walk_on_figure(c, at[0], at[1]) && (best == 0 || depth > nearest)) {
            best = all[i];
            nearest = depth;
        }
    }
    return best;
}

/* The cells of the map from which fld_npc_facing accepts a person: `reach` from it or from a point of its path (a counter). */
static int walk_goals(const HostPathMap *map, FieldNpc *npc, float reach, int *goals, int max)
{
    int n = 0, i, x, z, cx, cz;

    for (i = -1; i < (npc->path != 0 ? npc->n_path : 0); i++) {
        Vec3 to = npc->m.c.pos;

        if (i >= 0)
            fld_pos_set(&to, npc->path[i * 6], npc->path[i * 6 + 1]);
        fld_pos_to_cell(to.x, to.z, &cx, &cz);
        for (z = cz - 3; z <= cz + 3; z++) {
            for (x = cx - 3; x <= cx + 3; x++) {
                int cell = x - map->x0 + (z - map->z0) * map->w;
                Vec3 at, d;

                if (x < map->x0 || z < map->z0 || x >= map->x0 + map->w || z >= map->z0 + map->h || n >= max)
                    continue;
                if (map->cells[cell] != HOST_PATH_FREE && !(x == map->x0 + map->w / 2 && z == map->z0 + map->h / 2))
                    continue;
                fld_pos_set(&at, x, z);
                vec3_sub(&d, &to, &at);
                if (fabsf_vfpu(d.y) < 1.0f && fld_vec3_len(&d) <= reach)
                    goals[n++] = cell;
            }
        }
    }
    return n;
}

static float walk_distance(const HostPathMap *map, int cell)
{
    float dx = (float)(map->x0 + cell % map->w - walk.x), dz = (float)(map->z0 + cell / map->w - walk.z);

    return dx * dx + dz * dz;
}

/* Makes the path to the aim, or a leg that ends closer to it than the last one. 0: there is none. */
static int walk_plan(void)
{
    HostPathMap map;
    int goals[128], from, goal, n = 0;
    float far;

    walk_map(&map, WALK_WINDOW, 1);
    from = map.w / 2 + map.h / 2 * map.w;
    if (walk.aim == WALK_PERSON) {
        FieldNpc *npc = fld_npc_find(walk.person);
        float reach;

        if (npc == 0)
            return 0;
        reach = npc->m.c.id == 0x3A ? 1.5f : 0.75f;                   /* as in fld_npc_facing */
        fld_pos_to_cell(npc->m.c.pos.x, npc->m.c.pos.z, &walk.x, &walk.z);
        /* first the cells that are near enough wherever in the last step the player stops */
        n = host_path_find(&map, from, goals, walk_goals(&map, npc, reach - WALK_REACHED, goals, 128), walk.path, HOST_PATH_CELLS);
        if (n < 0)
            n = host_path_find(&map, from, goals, walk_goals(&map, npc, reach - 0.01f, goals, 128), walk.path, HOST_PATH_CELLS);
    } else {
        n = -1;
    }
    if (walk.x < map.x0 || walk.z < map.z0 || walk.x >= map.x0 + map.w || walk.z >= map.z0 + map.h)
        return 0;
    goal = walk.x - map.x0 + (walk.z - map.z0) * map.w;
    far = 0.0f;
    if (walk.aim != WALK_PERSON && (goal == from || walk_cells[goal] != HOST_PATH_BLOCKED))
        n = host_path_find(&map, from, &goal, 1, walk.path, HOST_PATH_CELLS);
    if (n < 0) {
        goal = host_path_nearest(&map, from, goal);                  /* only a cell that is closer than `from` */
        far = walk_distance(&map, goal);
        if (goal == from)
            return 0;
        n = host_path_find(&map, from, &goal, 1, walk.path, HOST_PATH_CELLS);
    }
    walk.far = far;
    walk.x0 = map.x0;
    walk.z0 = map.z0;
    walk.n = n;
    walk.at = 0;
    walk.waited = 0;
    walk.left = 1e9f;
    return n >= 0;
}

static void walk_start(WalkAim aim, int x, int z, int person, int talk)
{
    walk.aim = aim;
    walk.arrived = 0;
    walk.run = host_pointer()->twice;
    walk.bg = fld_bg_id();
    walk.x = x;
    walk.z = z;
    walk.person = person;
    walk.talk = talk;
    walk.leg = walk.stuck = 0;
    walk.closed_x = walk.closed_z = -1;
    if (!walk_plan())
        fld_walk_cancel();
}

/* The way to the next cell of the path, from where the player stands now: running asks twice in a frame. 0: no walk, or it is over. */
static int walk_way(Vec3 *way)
{
    Vec3 *p = &field_player.c.pos;

    if (walk.aim == WALK_NO || walk.arrived)
        return 0;
    for (; walk.at < walk.n; walk.at++) {
        int cell = walk.path[walk.at];

        way->x = 0.25f + 0.5f * (walk.x0 + cell % WALK_WINDOW) - p->x;
        way->y = 0.0f;
        way->z = 0.25f + 0.5f * (walk.z0 + cell / WALK_WINDOW) - p->z;
        if (fld_vec3_len(way) > WALK_REACHED)
            return 1;
    }
    if (walk.far > 0.0f && ++walk.leg < WALK_LEGS && walk_plan())
        return walk_way(way);
    walk.arrived = 1;
    return 0;
}

/* Once per frame before the player moves: another room, a person who left its place, something in the way. */
static void walk_watch(void)
{
    FieldNpc *npc;
    Vec3 way;
    float left;
    int x, z;

    if (walk.aim == WALK_NO)
        return;
    if (walk.bg != fld_bg_id() || field_player.busy != 0) {
        fld_walk_cancel();
        return;
    }
    if (walk.aim == WALK_PERSON) {
        npc = fld_npc_find(walk.person);
        if (npc == 0 || !npc->m.c.visible) {
            fld_walk_cancel();
            return;
        }
        fld_pos_to_cell(npc->m.c.pos.x, npc->m.c.pos.z, &x, &z);
        if (x != walk.x || z != walk.z) {
            walk.arrived = 0;
            if (!walk_plan()) {
                fld_walk_cancel();
                return;
            }
        }
    }
    if (!walk_way(&way))
        return;
    left = (walk.n - walk.at) * 2.0f + fld_vec3_len(&way);
    if (left < walk.left - 0.05f) {
        walk.left = left;
        walk.waited = 0;
    } else if (++walk.waited > WALK_PATIENCE) {
        walk.closed_x = walk.x0 + walk.path[walk.at] % WALK_WINDOW;
        walk.closed_z = walk.z0 + walk.path[walk.at] / WALK_WINDOW;
        if (walk.stuck++ || !walk_plan())
            fld_walk_cancel();
    }
}

/* The walk is over: turns the player so that the Triangle button means the aim, and returns that button, or the one of the menu. */
static unsigned int walk_act(void)
{
    FieldChr *c = &field_player.c;
    WalkAim aim = walk.aim;
    int want = aim == WALK_PERSON ? walk.person : -1, dir = c->dir, i, cx, cz;
    FieldNpc *npc = aim == WALK_PERSON ? fld_npc_find(want) : 0;
    Vec3 to;

    fld_walk_cancel();
    fld_pos_to_cell(c->pos.x, c->pos.z, &cx, &cz);
    if (aim == WALK_PLACE || (aim == WALK_EVENT && (cx != walk.x || cz != walk.z)))
        return 0;
    if (npc != 0) {
        vec3_sub(&to, &npc->m.c.pos, &c->pos);
        dir = fld_dir_nearest(&to);
    }
    for (i = 0; i < 8; i++) {
        c->dir = (dir + (i & 1 ? (i + 1) / 2 : 8 - i / 2)) % 8;       /* the best direction, then those beside it */
        if (fld_npc_facing_id((FieldNpc *)c) == want)
            return aim == WALK_PERSON && !walk.talk ? region_pick_value(0) : 0x1000;
    }
    c->dir = dir;
    return 0;
}

/* ---- what the buttons of the mouse would do ---- */

#define TIP_RESTS 60                   /* frames until the tip of the floor goes away from a pointer that rests */

/* For its own words the game has a text in its language; the others are in English. */
static struct {
    const char *left, *right;          /* 0: that button has nothing to say */
    int left_entry, right_entry;       /* entry of the texts of the field instead, 0 none */
    int rests;
} tip;

static void tip_set(const char *left, int left_entry, const char *right, int right_entry)
{
    tip.left = left;
    tip.left_entry = left_entry;
    tip.right = right;
    tip.right_entry = right_entry;
}

static unsigned short *tip_text(const char *text, int entry, unsigned short *out)
{
    unsigned short *of_game = entry ? table_get_entry(fld_gim_get(5), entry) : 0;
    int i;

    if (of_game != 0 && of_game[0] != 0)
        return of_game;
    for (i = 0; text[i] && i < 15; i++)
        out[i] = (unsigned char)text[i];
    out[i] = 0;
    return out;
}

static void *tip_rect(void *list, int x, int y, int w, int h, unsigned int color)
{
    struct {
        unsigned int color;
        short x, y, z, pad;
    } *v = dl_alloc_inline(&list, 0x18);

    memset(v, 0, 0x18);
    v[0].x = x;
    v[0].y = y;
    v[1].x = x + w;
    v[1].y = y + h;
    v[0].color = v[1].color = color;
    return fld_dl_quad(list, v);
}

/* a mouse of 10 by 13 pixels with one button lit */
static void *tip_mouse(void *list, int x, int y, int right)
{
    const unsigned int body = 0xFFF0F0F0, line = 0xFF404040, lit = 0xFF20A0FF;

    list = tip_rect(list, x + 1, y, 8, 13, body);
    list = tip_rect(list, x, y + 1, 10, 11, body);
    list = tip_rect(list, right ? x + 6 : x + 1, y + 1, 3, 4, lit);
    list = tip_rect(list, x + 4, y, 1, 5, line);
    list = tip_rect(list, x + 5, y, 1, 5, line);
    return tip_rect(list, x, y + 5, 10, 1, line);
}

void fld_tip_draw(void)
{
    void *list;
    const HostPointer *p = host_pointer();
    unsigned short own[2][16], *text[2];
    int width[2] = { 0, 0 }, n = 0, w = 6, x, y, i;

    text[0] = tip.left != 0 ? tip_text(tip.left, tip.left_entry, own[0]) : 0;
    text[1] = tip.right != 0 ? tip_text(tip.right, tip.right_entry, own[1]) : 0;
    if (text[0] == 0 && text[1] == 0)
        return;
    list = dl_select_layer(4, 0);
    font_set_size(13, 13);
    font_set_flag4(1);
    for (i = 0; i < 2; i++) {
        if (text[i] != 0) {
            width[i] = (font_measure_text(text[i]) + 63) >> 6;
            w += 14 + width[i] + (n++ ? 8 : 0);
        }
    }
    x = p->x + 16;                     /* below the pointer, or on its other side at the edges */
    y = p->y + 16;
    if (x + w > 478)
        x = p->x - w - 4;
    if (y + 19 > 270)
        y = p->y - 23;
    if (x < 2)
        x = 2;
    list = tip_rect(list, x, y, w, 19, 0xC0201008);
    for (i = 0, n = x + 3; i < 2; i++) {
        if (text[i] == 0)
            continue;
        list = tip_mouse(list, n, y + 3, i);
        font_text_set(list);
        font_set_color(0xFFFFFFFF);
        font_draw_text((n + 14) << 6, (y + 3) << 6, (480 - n - 14) << 6, text[i]);
        list = font_text_clear();
        n += 14 + width[i] + 8;
    }
    dl_set_list(list);
}

unsigned int fld_walk_mouse(void)
{
    HostPathMap map;
    FieldNpc *npc;
    int cell, x, z, event;

    tip_set(0, 0, 0, 0);
    tip.rests = host_pointer()->moved ? 0 : tip.rests + 1;
    host_pointer_own(HOST_POINTER_RIGHT);
    npc = host_pointer()->active && host_pointer()->inside && host_pointer_zone_at(FIELD_ZONE_PDA) < 0 ? walk_person() : 0;
    if (npc == 0 && host_pointer_take(HOST_POINTER_RIGHT)) {
        fld_walk_cancel();
        return region_pick_value(0);
    }
    if (walk.arrived)
        return walk_act();
    if (!host_pointer()->active || !host_pointer()->inside)
        return 0;
    if (host_pointer_zone_at(FIELD_ZONE_PDA) >= 0) {
        host_pointer_hint(HOST_HINT_CLICKABLE);
        tip_set("PDA", 0, 0, 0);
        return host_pointer_take(HOST_POINTER_LEFT) ? 0x8000 : 0;
    }
    if (npc != 0) {
        host_pointer_hint(HOST_HINT_CLICKABLE);
        tip_set("Menu", 0, "Talk", 1);
        if (host_pointer_take(HOST_POINTER_LEFT))
            walk_start(WALK_PERSON, 0, 0, npc->m.c.kind, 0);
        else if (host_pointer_take(HOST_POINTER_RIGHT))
            walk_start(WALK_PERSON, 0, 0, npc->m.c.kind, 1);
        return 0;
    }
    walk_map(&map, WALK_SEEN, 0);
    cell = host_path_pick(&map, (const float *)&field_player.c.pos, host_pointer()->x + 0.5f, host_pointer()->y + 0.5f);
    if (cell < 0)
        return 0;
    x = map.x0 + cell % map.w;
    z = map.z0 + cell / map.w;
    walk.closed_x = walk.aim == WALK_NO ? -1 : walk.closed_x;
    event = fld_bg_event(fld_bg_id(), x, z);
    if (event || walk_cell(x, z) != HOST_PATH_BLOCKED) {
        host_pointer_hint(HOST_HINT_CLICKABLE);
        if (event)
            tip_set("Use", event + 7, 0, 0);                          /* as in fld_hud_event */
        else if (fld_cell_marked(x, z))
            tip_set("Exit", 0, 0, 0);
        else if (fld_cell_door(x, z) != -1)
            tip_set("Enter", 0, 0, 0);
        else if (fld_item_take_a(x, z, 0) > 0 || fld_item_take_b(x, z, 0) > 0)
            tip_set("Pick up", 0, 0, 0);
        else if (tip.rests < TIP_RESTS)
            tip_set("Go here", 0, "Menu", 0);
    }
    if (host_pointer_take(HOST_POINTER_LEFT)) {
        /* a wall or a table: the free cell beside it, not one at the other end of the room */
        walk_start(event ? WALK_EVENT : WALK_PLACE, x, z, -1, 0);
        if (walk.aim != WALK_NO && walk.far > 8.0f && walk_cell(x, z) == HOST_PATH_BLOCKED)
            fld_walk_cancel();
    }
    return 0;
}
#endif

/* per frame: input and step (twice when running), the block in front of the rooms 0x0C/0x25, the walk
   toward a target cell, the cell marks, the effect of the event under the player (padac[2] on) and
   the footstep sound flags on frames 1 and 4 of the walk (padac[3] last frame) */
#ifndef __MWERKS__
FieldStory *fld_story_get(void);
/* where he stands, for the button that keeps places */
static void host_here_write(FieldChr *c)
{
    FieldStory *st = fld_story_get();
    int x, z;

    fld_pos_to_cell(c->pos.x, c->pos.z, &x, &z);
    host_here[1] = x;
    host_here[2] = z;
    host_here[3] = c->dir;
    host_here[4] = st->w[3] != 0 ? *(int *)st->w[3] : 0;
    host_here[5] = st->w[4] != 0 ? *(int *)st->w[4] : 0;
    host_here[0] = host_here[6];
}
#endif

void fld_player_update(void)
{
    FieldPlayer *p = &field_player;
    FieldChr *c;
    int k;
    int ev;
    int cx;
    int cz;

    fld_ctx_get();
    c = &field_player.c;
    if (field_player.lock != 0) {
#ifndef __MWERKS__
        walk_watch();
#endif
        fld_player_input();
        fld_player_move();
        switch (fld_bg_id()) {
        case 12:
        case 37:
            cz = p->c.pos.z / 0.5f;
            cx = p->c.pos.x / 0.5f;
            if (cx == 14 && cz >= 11 && 26 > cz && p->c.pos.x >= 7.25f && c->vel.x > 0.0f)
                c->vel.x = 0.0f;
            break;
        }
        if (c->run != 0) {
            fld_player_mark_cells(0);
            vec3_add(&c->pos, &c->pos, &c->vel);
            fld_player_mark_cells(1);
            fld_player_input();
            fld_player_move();
            switch (fld_bg_id()) {
            case 12:
            case 37:
                cz = p->c.pos.z / 0.5f;
                cx = p->c.pos.x / 0.5f;
                if (cx == 14 && cz >= 11 && 26 > cz && p->c.pos.x >= 7.25f && c->vel.x > 0.0f)
                    c->vel.x = 0.0f;
                break;
            }
        }
    } else {
#ifndef __MWERKS__
        fld_walk_cancel();
#endif
        c->anim = 0;
#ifndef __MWERKS__
        c->anim = host_stage_player_walks();
#endif
        memset(&c->vel, 0, sizeof(Vec3));
    }
    if (p->busy != 0)
        fld_player_seek();
    fld_player_mark_cells(0);
    vec3_add(&c->pos, &c->pos, &c->vel);
    fld_player_mark_cells(1);
    fld_chr_update(c);
#ifndef __MWERKS__
    host_here_write(c);
#endif
    ev = fld_bg_event(fld_bg_id(), ((volatile Vec3 *)&c->pos)->x / 0.5f, c->pos.z / 0.5f);
    if (ev == 0) {
        if (p->padac[2] != 0)
            fld_player_fx(0, 0);
        p->padac[2] = 0;
    } else {
        switch (ev) {
        case 1:
        default:
            k = 11;
            break;
        case 2:
            k = 12;
            break;
        case 3:
            k = 13;
            break;
        case 4:
            k = 14;
            break;
        }
        if (p->padac[2] == 0 || fld_fx_kind((FieldFx *)c->fx) != k)
            fld_player_fx(k, 0);
        p->padac[2] = 1;
    }
    switch (c->anim) {
    case 0:
        p->padac[3] = -1;
        break;
    case 1:
        if (p->padac[3] != c->frame || p->padac[3] == -1) {
            switch (c->frame) {
            case 1:
                fld_story_flag(0x6259, 0);
                break;
            case 4:
                fld_story_flag(0x625A, 0);
                break;
            }
            p->padac[3] = c->frame;
        }
        break;
    }
}

void fld_player_draw(void)
{
    FieldPlayer *p = &field_player;
    FieldChr *c = &field_player.c;

    if (field_player.file_a && *p->file_a && p->file_b && *p->file_b)
        fld_chr_draw(c);
}

void fld_player_lock(void)
{
    field_player.lock = 1;
}

void fld_player_stop(void)
{
    FieldChr *c = &field_player.c;

    c->frame = 0;
    c->anim = 0;
}

#ifndef __MWERKS__
#include "host_style_field.h"

/* What the player wears has changed, or he comes into a room. */
void fld_player_restyle(int dir)
{
    FieldPlayer *p = &field_player;
    Vec3 at = p->c.pos;

    /* arg8c, pos and the rest as fld_chr_setup leaves them; a model that it knows, but nothing is asked for yet */
    p->c.kind = 1;
    p->c.id = 1;
    memset(p->c.tex, 0, 8);
    p->c.type = 0;
    p->c.dir = dir;
    p->c.visible = 1;
    p->c.arg8c = 0;
    p->c.anim = 0;
    p->c.frame = 0;
    if (style_dress(&p->c)) {
        p->c.fx = 0;
        p->file_a = &style_files[0];
        p->file_b = &style_files[1];
    } else {
        fld_chr_setup(&p->c, 1, 1, 0, 0, 0, dir, 1, 0, fld_player_loaded_a, fld_player_loaded_b, 0);
    }
    p->c.pos = at;
}

/* The same where he stands, as he stands; nothing when he is not on the map. */
void fld_player_dress(void)
{
    if (field_player.active != 0)
        fld_player_restyle(field_player.c.dir);
}
#endif

void fld_player_setup(float x, float z, int dir)
{
#ifndef __MWERKS__
    fld_walk_cancel();
#endif
#ifndef __MWERKS__
    fld_player_restyle(dir);
#else
    fld_chr_setup(&field_player.c, 1, 1, 0, 0, 0, dir, 1, 0, fld_player_loaded_a,
                  fld_player_loaded_b, 0);
#endif
    field_player.c.pos.x = x;
    field_player.c.pos.z = z;
    fld_map_height(&field_player.c.pos, x, z);
    field_player.active = 1;
    fld_player_update();
}

int fld_player_loaded(void)
{
    FieldChr *c = &field_player.c;

    if (c->tex[0] && c->tex[1])
        return 1;
    return 0;
}

FieldChr *fld_player_get(void)
{
    FieldPlayer *p = &field_player;
    FieldChr *r;

    if (field_player.active != 0)
        r = &p->c;
    else
        r = 0;
    return r;
}

void fld_player_get_pos(Vec3 *out)
{
    FieldPlayer *p = &field_player;

    if (field_player.active)
        fld_chr_get_pos(out, &p->c);
}

void fld_player_fx(int kind, int b)
{
    FieldChr *c = &field_player.c;

    if (kind == 0 && b == 0) {
        fld_fx_free(c->fx);
        c->fx = 0;
    } else {
        c->fx = fld_fx_attach(c, kind, b);
    }
}

void fld_player_set_lock(int lock)
{
    field_player.lock = lock;
}

int fld_player_idle(void)
{
    return !field_player.busy;
}

/* marks the cells under the four corners of the player with v */
void fld_player_mark_cells(int v)
{
    FieldChr *c = &field_player.c;
    Vec3 q[4];
    int cx;
    int cz;
    int i;
    Vec3 *p;

    if (fld_map_get()) {
        fld_chr_corners(&c->pos, 0.1f, &q[0], &q[1], &q[2], &q[3]);
        for (i = 0, p = q; i < 4; i++, p++) {
            fld_pos_to_cell(p->x, p->z, &cx, &cz);
            if (fld_map_attr(cx, cz) != 3)
                fld_cell_mark(cx, cz, v);
        }
    }
}

void fld_player_loaded_a(int *file, FieldChr *c)
{
#ifndef __MWERKS__
    if (c->id != 1)                    /* he has changed while it was read */
        return;
#endif
    field_player.file_a = file;
    if (file)
        c->tex[0] = *file;
}

void fld_player_loaded_b(int *file, FieldChr *c)
{
#ifndef __MWERKS__
    if (c->id != 1)
        return;
#endif
    field_player.file_b = file;
    if (file)
        c->tex[1] = *file;
}

/* the direction pad (diagonals first) or else the stick: sets the direction, the walking flag and the
   unit step of the player */
void fld_player_input(void)
{
    FieldChr *c = &field_player.c;
    float m[9];
    Vec3 u;
    Vec3 w;
    unsigned int b = pad_get()->b.down;

#ifndef __MWERKS__
    if (b & 0xF0)
        fld_walk_cancel();             /* the pad takes over */
#endif
    if ((b & 0x20) && (b & 0x40)) {
        c->anim = 1;
        c->dir = 7;
        {
            Vec3 t;

            fld_dir_vec(&t, 7);
            c->vel = t;
        }
    } else if ((b & 0x20) && (b & 0x10)) {
        c->anim = 1;
        c->dir = 5;
        {
            Vec3 t;

            fld_dir_vec(&t, 5);
            c->vel = t;
        }
    } else if ((b & 0x80) && (b & 0x40)) {
        c->anim = 1;
        c->dir = 1;
        {
            Vec3 t;

            fld_dir_vec(&t, 1);
            c->vel = t;
        }
    } else if ((b & 0x80) && (b & 0x10)) {
        c->anim = 1;
        c->dir = 3;
        {
            Vec3 t;

            fld_dir_vec(&t, 3);
            c->vel = t;
        }
    } else if (b & 0x10) {
        c->anim = 1;
        c->dir = 4;
        {
            Vec3 t;

            fld_dir_vec(&t, 4);
            c->vel = t;
        }
    } else if (b & 0x40) {
        c->anim = 1;
        c->dir = 0;
        {
            Vec3 t;

            fld_dir_vec(&t, 0);
            c->vel = t;
        }
    } else if (b & 0x80) {
        c->anim = 1;
        c->dir = 2;
        {
            Vec3 t;

            fld_dir_vec(&t, 2);
            c->vel = t;
        }
    } else if (b & 0x20) {
        c->anim = 1;
        c->dir = 6;
        {
            Vec3 t;

            fld_dir_vec(&t, 6);
            c->vel = t;
        }
    } else {
        c->vel.x = fld_stick_axis(pad_get()->b.analog_x);
        c->vel.y = 0.0f;
        c->vel.z = fld_stick_axis(pad_get()->b.analog_y);
        if (fld_vec3_len(&c->vel) >= 0.5f) {
            float best = 2.0f;
            int i;
            float d;

#ifndef __MWERKS__
            fld_walk_cancel();
#endif
            mat3_identity(m);
            mat3_rot_y(m, m, 0.7853982f);
            mat3_transform_vec3(&c->vel, m, &c->vel);
            vec3_normalize(&c->vel, &c->vel);
            for (i = 0; i < 8; i++) {
                Vec3 t;

                fld_dir_vec(&t, i);
                u = *(Vec3 *)&t;
                vec3_sub(&w, &u, &c->vel);
                d = fld_vec3_len(&w);
                if (d < best) {
                    best = d;
                    c->dir = i;
                }
            }
            c->anim = 1;
#ifndef __MWERKS__
        } else if (walk_way(&w)) {
            vec3_normalize(&c->vel, &w);
            c->dir = fld_dir_nearest(&c->vel);
            c->anim = 1;
#endif
        } else {
            c->anim = 0;
            memset(&c->vel, 0, sizeof(Vec3));
        }
    }
}

/* the step of the player for this frame: its last velocity clipped against the blocked cells, then
   slid along the NPC in front of it (a second NPC in front stops it); run with the run button */
void fld_player_move(void)
{
    FieldChr *c = &field_player.c;
    int flag;
    unsigned int mask;
    Vec3 v;
    Vec3 up;
    Vec3 down;
    float m[9];
    Vec3 side;
    Vec3 to;
    Vec3 t;
    FieldNpc *near[32];
    int n;
    Vec3 q;
    int i;
    float k;

    fld_map_get();
    flag = 0;
    if (region_get() != 0)
        mask = 0x2000;
    else
        mask = 0x4000;
    if (pad_get()->b.down & mask)
        c->run = 1;
    else
        c->run = 0;
#ifndef __MWERKS__
    if (walk.aim != WALK_NO && !walk.arrived && walk.run)
        c->run = 1;
#endif
    if (pad_get()->b.down & mask)
        flag = 1;
    vec3_normalize(&v, &c->vel);
    vec3_scale(&v, &v, 0.1f);
    fld_chr_collide(&v, &v, &c->pos, 0.1f, flag);
    vec3_normalize(&v, &v);
    vec3_scale(&v, &v, 0.1f);
    if (c->anim == 1 && fld_vec3_len(&v) > 0.0f)
        c->dir = fld_dir_nearest(&v);
    {
        Vec3 tmp = { 0.0f, 1.0f, 0.0f };
        up = *(Vec3 *)&tmp;
    }
    {
        Vec3 tmp = { 0.0f, -1.0f, 0.0f };
        down = *(Vec3 *)&tmp;
    }
    vec3_normalize(&v, &v);
    vec3_scale(&v, &v, 0.1f);
    fld_npc_near(near, &n, (FieldNpc *)c, 0.45f);
    for (i = 0; i < n; i++) {
        vec3_sub(&to, &near[i]->m.c.pos, &c->pos);
        if (vec3_dot(&to, &v) < 0.0f)
            continue;
        if (i > 0) {
            memset(&v, 0, sizeof(v));
            break;
        }
        mat3_identity(m);
        mat3_rot_y(m, m, 1.5707964f);
        mat3_transform_vec3(&side, m, &v);
        k = vec3_dot(&to, &side);
        if (k > 0.0f)
            vec3_cross_nw(&t, &down, &to);
        else if (k < 0.0f)
            vec3_cross_nw(&t, &up, &to);
        else
            vec3_zero(&t);
        vec3_dot(&t, &v);
        vec3_scale(&t, &t, 0.1f);
        vec3_add(&q, &c->pos, &t);
        fld_chr_collide(&v, &t, &q, 0.1f, flag);
    }
    if (fld_vec3_len(&v) <= 0.01f)
        memset(&v, 0, sizeof(v));
    c->vel = v;
}

/* walks the player toward the centre of its target cell (x at +0xAC, z at +0xB0) by steps of 0.1;
   busy drops to 0 once it is within 0.1 */
void fld_player_seek(void)
{
    FieldPlayer *p = &field_player;
    FieldChr *c = &field_player.c;
    Vec3 to;
    Vec3 v;
    Vec3 d;

    {
        char *q = (char *)&to;
        int k = 12;

        if (q)
            do {
                *q++ = 0;
            } while (--k);
    }
    to.x = 0.25f + 0.5f * ((volatile int *)field_player.padac)[0];
    to.z = 0.25f + 0.5f * field_player.padac[1];
    vec3_sub(&d, &to, &c->pos);
    d.y = 0.0f;
    if (fld_vec3_len(&d) <= 0.1f) {
        p->busy = 0;
        v = d;
    } else {
        v = d;
        vec3_normalize(&v, &v);
        vec3_scale(&v, &v, 0.1f);
    }
    c->vel = v;
    c->anim = 1;
    if (fld_vec3_len(&c->vel) > 0.0f)
        c->dir = fld_dir_nearest(&c->vel);
}
