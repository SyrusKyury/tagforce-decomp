/* Click to walk: the real code of the player, the characters and the map of a room, in rooms made by the test. */
#include "check.h"
#include "libfield.h"
#include "host_pointer.h"
#include "host_pointer_path.h"
#include "host_pointer_field.h"

#define ACCEPT 0x4000
#define RUN 0x2000                     /* also cancel */
#define TRIANGLE 0x1000
#define W 100
#define H 60

extern unsigned int pad[20];           /* game.c: down, trig, release, rep, stick x and y */
static unsigned int now, stick = 0x80;

/* a room: the header of the game's file, its vertices and its cells */
static struct {
    FieldMap m;
    int vertices, attributes;          /* offsets, +0x0C and +0x10 */
    Vec3 v[(W + 1) * (H + 1)];
    unsigned char a[W * H];
} room;
static FieldCell exits[4];
static int hour = 12;
static int marks[W * H];
int event_x, event_z, event_kind;      /* game.c: fld_bg_event */

int fld_map_walkable(int x, int z, int flag);
void fld_pos_set(Vec3 *p, int cx, int cz);
void fld_scene_update(void);
void fld_player_mark_cells(int v);
FieldNpc *fld_npc_find(int id);

/* the eight directions of the game before their turn by 45 degrees: 0 is down on the screen, then clockwise */
const Vec3 field_dirs[8] = {
    { 0, 0, 1 }, { -1, 0, 1 }, { -1, 0, 0 }, { -1, 0, -1 }, { 0, 0, -1 }, { 1, 0, -1 }, { 1, 0, 0 }, { 1, 0, 1 }
};

FieldMap *fld_map_get(void) { return field_bg_state.map; }
void *fld_map_cells(void) { return room.v; }
void *fld_map_attrs(void) { return room.a; }
int fld_map_attr(int x, int z) { return x < 0 || z < 0 || x >= W || z >= H ? 0 : marks[x + z * W]; }

void fld_cell_mark(int x, int z, int v)
{
    if (x >= 0 && z >= 0 && x < W && z < H)
        marks[x + z * W] = v;
}

void fld_shadow_set(Vec3 *pos, void *shadow)
{
    (void)shadow;
    fld_map_height(pos, pos->x, pos->z);
}

static FieldChr *me(void) { return &field_player.c; }
static int cell_x(void) { return (int)(me()->pos.x / 0.5f); }
static int cell_z(void) { return (int)(me()->pos.z / 0.5f); }
static void wall(int x, int z) { room.a[x + z * W] = 0; }

static void open_room(int id, int x, int z, float slope)
{
    int i;

    room.m.w = W;
    room.m.h = H;
    room.m.n = W * H;
    room.m.vw = W + 1;
    room.m.n_vert = (W + 1) * (H + 1);
    room.vertices = (int)((char *)room.v - (char *)&room);
    room.attributes = (int)((char *)room.a - (char *)&room);
    for (i = 0; i < room.m.n_vert; i++) {
        room.v[i].x = i % (W + 1) * 0.5f;
        room.v[i].z = i / (W + 1) * 0.5f;
        room.v[i].y = i % (W + 1) * slope;
    }
    for (i = 0; i < W * H; i++) {
        room.a[i] = 1;
        marks[i] = 0;
    }
    memset(&field_bg_state, 0, sizeof(field_bg_state));
    field_bg_state.id = id;
    field_bg_state.map = &room.m;
    field_bg_state.cells = exits;
    memset(&field_npcs, 0, sizeof(field_npcs));
    memset(&field_player, 0, sizeof(field_player));
    memset(&field_scene, 0, sizeof(field_scene));
    field_scene.story.w[3] = (int)&hour;
    fld_walk_cancel();
    event_kind = 0;
    field_player.active = field_player.lock = 1;
    me()->kind = 1;
    fld_pos_set(&me()->pos, x, z);
    field_scene.saving = 1;
    field_scene.x88 = 1;
    host_pointer_post_leave();
}

static FieldNpc *person(int slot, int kind, int id, int x, int z)
{
    FieldNpc *n = &field_npcs.npc[slot];

    n->m.active = n->m.c.visible = 1;
    n->m.c.kind = kind;
    n->m.c.id = id;
    n->xac = n->xb4 = x;
    n->xb0 = n->xb8 = z;
    fld_pos_set(&n->m.c.pos, x, z);
    fld_cell_mark(x, z, 3);
    return n;
}

static void frame(unsigned int down)
{
    static unsigned int before;

    pad[0] = down | host_pointer_begin_frame(down, RUN, now += 33);
    pad[1] = pad[0] & ~before;
    pad[2] = 0;
    pad[3] = pad[1];
    pad[4] = pad[5] = stick;
    before = down;
    fld_scene_update();
}

static void at_point(float x, float y, float z)
{
    float p[3], out[2];

    p[0] = x;
    p[1] = y;
    p[2] = z;
    host_path_project((const float *)&me()->pos, p, out);
    host_pointer_post_move((int)out[0], (int)out[1], 480, 272);
}

static void at_cell(int x, int z)
{
    Vec3 p;

    fld_pos_set(&p, x, z);
    at_point(p.x, p.y, p.z);
}

static void press(int button)
{
    host_pointer_post_button(button, 1);
    host_pointer_post_button(button, 0);
}

/* Clicks and walks until the player rests; returns the frames. No step may leave the free cells or touch an exit. */
static int off_way;

static int walk(int limit)
{
    int i, still = 0;

    for (i = 0; i < limit && still < 5 && field_scene.x88 == 1; i++) {
        frame(0);
        still = me()->anim ? 0 : still + 1;
        if (!fld_map_walkable(cell_x(), cell_z(), 1))
            off_way++;
    }
    return i;
}

static int go(int x, int z)
{
    at_cell(x, z);
    press(HOST_POINTER_LEFT);
    return walk(900);
}

static void check_at(int x, int z)
{
    EQUAL(cell_x(), x);
    EQUAL(cell_z(), z);
    EQUAL(off_way, 0);
    off_way = 0;
}

static void places(void)
{
    int i, frames;

    test_case("F08 walks to a cell in every direction");
    for (i = 0; i < 8; i++) {
        static const signed char to[8][2] = { { 6, 0 }, { 0, 6 }, { -6, 0 }, { 0, -6 }, { 4, 4 }, { -4, 4 }, { 4, -4 }, { -5, 2 } };

        open_room(1, 30, 30, i & 1 ? 0.0f : 0.05f);
        frames = go(30 + to[i][0], 30 + to[i][1]);
        check_at(30 + to[i][0], 30 + to[i][1]);
        CHECK(frames < 60);
    }
    test_case("F08 around a wall");
    open_room(1, 30, 30, 0.0f);
    for (i = 24; i <= 36; i++)
        wall(i, 32);
    go(30, 35);
    check_at(30, 35);
    test_case("F08 a corridor of one cell with corners");
    open_room(1, 20, 20, 0.0f);
    for (i = 0; i < W * H; i++)
        room.a[i] = 0;
    for (i = 20; i <= 26; i++)
        room.a[i + 20 * W] = room.a[i + 24 * W] = 1;
    for (i = 20; i <= 24; i++)
        room.a[26 + i * W] = 1;
    go(20, 24);
    check_at(20, 24);
    test_case("F08 from the edge of a cell beside a corner");
    open_room(1, 30, 30, 0.0f);
    wall(31, 31);
    me()->pos.x += 0.2f;
    go(30, 33);
    check_at(30, 33);
    go(33, 31);
    check_at(33, 31);

    test_case("F09 running calls the walk twice in a frame");
    open_room(1, 30, 30, 0.0f);
    i = go(38, 30);
    open_room(1, 30, 30, 0.0f);
    at_cell(38, 30);
    press(HOST_POINTER_LEFT);
    frame(0);
    press(HOST_POINTER_LEFT);
    frames = 1 + walk(900);
    check_at(38, 30);
    CHECK(frames * 3 < i * 2 + 6);
    go(34, 30);
    CHECK(!me()->run);                                    /* the next walk is a walk */

    test_case("a wall or a table: the cell beside it");
    open_room(1, 30, 30, 0.0f);
    wall(34, 30);
    go(34, 30);
    CHECK(cell_x() + cell_z() >= 63 && cell_x() + cell_z() <= 65 && off_way == 0);
    open_room(1, 30, 30, 0.0f);
    for (i = 0; i < W * H; i++) {
        if (i % W > 33)
            room.a[i] = 0;
    }
    go(40, 30);
    check_at(30, 30);                                     /* too far inside the wall */
    test_case("outside of the room nothing happens");
    open_room(1, 1, 1, 0.0f);
    host_pointer_post_move(240, 4, 480, 272);
    press(HOST_POINTER_LEFT);
    walk(100);
    check_at(1, 1);
}

static void long_way(void)
{
    int i, frames;

    test_case("F13 a way longer than the window");
    open_room(1, 40, 10, 0.0f);
    for (i = 0; i <= 75; i++)
        wall(i, 11);
    frames = go(48, 12);
    check_at(48, 12);
    CHECK(frames > 300);
    test_case("F13 no way: the nearest point, once");
    open_room(1, 40, 10, 0.0f);
    for (i = 0; i < W; i++)
        wall(i, 11);
    frames = go(48, 12);
    check_at(48, 10);
    CHECK(frames < 120);
}

static void cancels(void)
{
    int k;

    test_case("F10 what ends a walk");
    for (k = 0; k < 6; k++) {
        open_room(1, 30, 30, 0.0f);
        at_cell(40, 30);
        press(HOST_POINTER_LEFT);
        for (off_way = 0; off_way < 10; off_way++)
            frame(0);
        off_way = 0;
        CHECK(me()->anim == 1 && cell_x() > 30);
        switch (k) {
        case 0:
            frame(0x10);
            CHECK(me()->anim == 1);
            break;
        case 1:
            stick = 0xFF;
            frame(0);
            CHECK(me()->anim == 1);
            stick = 0x80;
            break;
        case 2:
            field_scene.x88 = 5;                          /* a menu */
            frame(0);
            field_scene.x88 = 1;
            field_player.lock = 1;
            break;
        case 3:
            field_bg_state.id = 2;                        /* another room */
            break;
        case 4:
            field_player.busy = 1;                        /* a script walks the player */
            field_player.padac[0] = cell_x();
            field_player.padac[1] = cell_z();
            frame(0);
            field_player.busy = 0;
            break;
        case 5:
            fld_player_setup(20.25f, 15.25f, 0);
            break;
        }
        frame(0);
        frame(0);
        EQUAL(me()->anim, 0);
    }
    test_case("a new click changes the way");
    open_room(1, 30, 30, 0.0f);
    at_cell(40, 30);
    press(HOST_POINTER_LEFT);
    for (k = 0; k < 10; k++)
        frame(0);
    go(30, 36);
    check_at(30, 36);
    test_case("the right button opens the menu");
    open_room(1, 30, 30, 0.0f);
    at_cell(40, 30);
    press(HOST_POINTER_LEFT);
    frame(0);
    frame(0);
    press(HOST_POINTER_RIGHT);
    frame(0);
    CHECK(field_scene.x88 == 5 && !me()->run);
}

static void people(void)
{
    static int counter[12] = { 0 };
    FieldNpc *n;
    int k, x, z, frames;

    test_case("F11 walks to a person, then the menu, or with the right button the talk, once");
    for (k = 0; k < 8; k++) {
        static const signed char from[4][2] = { { 6, 0 }, { 0, 6 }, { -5, -5 }, { 1, 0 } };

        open_room(1, 30 + from[k % 4][0], 30 + from[k % 4][1], 0.0f);
        person(0, 77, 5, 30, 30);
        at_cell(30, 30);
        frame(0);
        frame(0);
        EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
        EQUAL(field_scene.x88, 1);
        press(k < 4 ? HOST_POINTER_LEFT : HOST_POINTER_RIGHT);
        walk(600);
        CHECK(field_scene.pad8c[0] == 77);
        CHECK(k < 4 ? field_scene.x88 == 5 : field_scene.x88 == 23 && field_scene.bg == 2);
        field_scene.x88 = 1;
        field_player.lock = 1;
        walk(60);
        EQUAL(field_scene.x88, 1);
    }
    test_case("Q1 anywhere on the figure");
    for (k = 0; k < 3; k++) {
        static const struct { int id, left, right, up, down; } f[3] = { { 5, 25, 24, 74, 8 }, { 120, 24, 24, 67, 11 }, { 0x3A, 127, 126, 157, 12 } };
        static const signed char corner[4][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 1 } };
        int c, px, py;

        for (c = 0; c < 4; c++) {
            open_room(1, 30, 30, 0.0f);
            memset(room.a, 0, sizeof(room.a));            /* no floor that could be clicked */
            person(0, 77, f[k].id, 30, 30);
            px = 240 + (corner[c][0] ? f[k].right : -f[k].left);
            py = 136 + (corner[c][1] ? f[k].down : -f[k].up);
            if (py < 0)
                py = 0;
            host_pointer_post_move(px, py, 480, 272);
            frame(0);
            frame(0);
            EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
            host_pointer_post_move(px + (corner[c][0] ? 3 : -3), py, 480, 272);
            frame(0);
            frame(0);
            EQUAL(host_pointer_shown(), HOST_HINT_NORMAL);
            if (py > 3) {
                host_pointer_post_move(px, py + (corner[c][1] ? 3 : -3), 480, 272);
                frame(0);
                frame(0);
                EQUAL(host_pointer_shown(), HOST_HINT_NORMAL);
            }
        }
    }
    test_case("two figures: the one in front");
    open_room(1, 33, 33, 0.0f);
    person(0, 70, 5, 30, 30);
    person(1, 71, 5, 31, 31);
    at_point(15.25f, 0.6f, 15.25f);
    press(HOST_POINTER_LEFT);
    walk(600);
    EQUAL(field_scene.pad8c[0], 71);
    test_case("another person stands nearer");
    open_room(1, 34, 30, 0.0f);
    person(0, 70, 5, 30, 30);
    person(1, 71, 5, 31, 31);
    at_point(15.0f, 1.1f, 15.0f);                         /* the head of the one behind */
    press(HOST_POINTER_LEFT);
    walk(600);
    EQUAL(field_scene.pad8c[0], 70);
    test_case("a person behind a counter");
    open_room(1, 30, 36, 0.0f);
    n = person(0, 77, 5, 30, 28);
    for (x = 20; x < 40; x++) {
        wall(x, 29);
        wall(x, 30);
    }
    counter[0] = 30;
    counter[1] = 30;                                      /* the game talks over this cell */
    n->path = counter;
    n->n_path = 1;
    at_cell(30, 28);
    press(HOST_POINTER_LEFT);
    walk(600);
    CHECK(field_scene.x88 == 5 && field_scene.pad8c[0] == 77 && cell_z() >= 31);
    test_case("a person who walks away");
    open_room(1, 40, 30, 0.0f);
    n = person(0, 77, 5, 30, 30);
    at_cell(30, 30);
    press(HOST_POINTER_LEFT);
    for (k = 0; k < 20; k++)
        frame(0);
    fld_cell_mark(30, 30, 0);
    fld_pos_set(&n->m.c.pos, 30, 26);
    fld_cell_mark(30, 26, 3);
    walk(600);
    CHECK(field_scene.x88 == 5 && field_scene.pad8c[0] == 77 && cell_z() < 29);
    test_case("a person who leaves the room");
    open_room(1, 40, 30, 0.0f);
    n = person(0, 77, 5, 30, 30);
    at_cell(30, 30);
    press(HOST_POINTER_LEFT);
    for (k = 0; k < 10; k++)
        frame(0);
    n->m.c.visible = 0;
    walk(100);
    CHECK(field_scene.x88 == 1 && cell_x() > 35);
    test_case("F12 around a person without waiting");
    open_room(1, 40, 30, 0.0f);
    for (k = 0; k < W * H; k++) {                         /* two corridors that meet at both ends */
        x = k % W;
        z = k / W;
        if (!((z == 30 || z == 26) && x >= 28 && x <= 44) && !((x == 28 || x == 44) && z >= 26 && z <= 30))
            wall(x, z);
    }
    person(0, 77, 5, 35, 30);
    k = go(31, 30);
    check_at(31, 30);
    CHECK(k > 130 && k < 165);
    test_case("F12 somebody steps in the way");
    open_room(1, 40, 30, 0.0f);
    for (x = 28; x < 44; x++) {
        for (z = 27; z < 34; z++) {
            if (z != 30 && !(x >= 34 && x <= 36))
                wall(x, z);
        }
    }
    at_cell(30, 30);
    press(HOST_POINTER_LEFT);
    for (k = 0; k < 6; k++)
        frame(0);
    person(0, 77, 5, 35, 30);                             /* there is room to go around */
    frames = walk(600);
    check_at(30, 30);
    CHECK(frames > 40);
    open_room(1, 40, 30, 0.0f);
    for (k = 0; k < W * H; k++) {
        if (k / W != 30)
            wall(k % W, k / W);
    }
    at_cell(30, 30);
    press(HOST_POINTER_LEFT);
    for (k = 0; k < 6; k++)
        frame(0);
    person(0, 77, 5, 35, 30);                             /* here there is none */
    frames = walk(900);
    CHECK(me()->anim == 0 && cell_x() == 36 && frames < 200);
}

static void events_and_exits(void)
{
    int k;

    test_case("F11 an event cell");
    open_room(20, 30, 30, 0.0f);
    event_x = 34;
    event_z = 33;
    event_kind = 1;
    person(0, 77, 5, 34, 34);                             /* somebody beside it: the event was clicked, not the person */
    at_point(17.2f, 0.0f, 16.7f);
    fld_npc_find(77)->m.c.visible = 0;
    press(HOST_POINTER_LEFT);
    frame(0);
    fld_npc_find(77)->m.c.visible = 1;
    walk(600);
    CHECK(field_scene.x88 == 17);
    test_case("R08 exits");
    open_room(1, 30, 30, 0.0f);
    field_bg_state.n_cells = 2;
    exits[0].x = 32;
    exits[0].z = 30;
    exits[1].x = 32;
    exits[1].z = 31;
    go(35, 30);
    check_at(35, 30);                                     /* around it */
    EQUAL(field_scene.x88, 1);
    at_cell(32, 30);
    frame(0);
    frame(0);
    EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
    press(HOST_POINTER_LEFT);
    walk(600);
    CHECK(field_scene.x88 == 23 && field_scene.bg == 0 && cell_x() == 32);
    test_case("the side of the hostel that the game closes");
    open_room(12, 12, 17, 0.0f);
    for (k = 0; k < H; k++) {
        if (k != 17)
            wall(15, k);
    }
    k = go(16, 17);
    CHECK(cell_x() == 14 && field_scene.x88 == 1 && k < 30);           /* without waiting at the barrier */
}

/* ---- the PDA and the tips ---- */

extern int item_x, item_z, rects, rect[64][4], texts, text_at[4][2], layers;
extern char written[64];
void fld_scene_draw(void);
void *fld_hud_panel_draw(void *list);

static void pda(void)
{
    static const struct { int x, y, on; } at[] = { { 10, 220, 1 }, { 39, 259, 1 }, { 45, 215, 1 }, { 40, 230, 0 }, { 9, 230, 0 }, { 20, 215, 0 } };
    static int list[8];
    int k, shown;

    test_case("a click on the PDA of the HUD opens it, while it is there");
    for (shown = 0; shown < 2; shown++) {
        for (k = 0; k < 6; k++) {
            open_room(1, 30, 30, 0.0f);
            field_hud.panel.state = shown ? 2 : 0;
            field_hud.panel.pos.x = 10.0f;
            field_hud.panel.pos.y = 220.0f;
            person(0, 77, 5, 30, 44);                     /* somebody stands behind it */
            fld_hud_panel_draw(list);
            host_pointer_post_move(at[k].x, at[k].y, 480, 272);
            press(HOST_POINTER_LEFT);
            frame(0);
            EQUAL(field_scene.x88 == 11, shown && at[k].on);
        }
    }
    test_case("the right button on it opens the menu, also with somebody behind it");
    open_room(1, 30, 30, 0.0f);
    memset(room.a, 0, sizeof(room.a));
    for (k = 0; k < 10; k++)
        frame(0);                                         /* the PDA of before is gone */
    for (k = 0, shown = 0; k < W * H && !shown; k++) {
        person(0, 77, 5, k % W, k / W);
        host_pointer_post_move(20, 230, 480, 272);
        frame(0);
        frame(0);
        shown = host_pointer_shown() == HOST_HINT_CLICKABLE;
    }
    CHECK(shown);
    field_hud.panel.state = 2;
    field_hud.panel.pos.x = 10.0f;
    field_hud.panel.pos.y = 220.0f;
    fld_hud_panel_draw(list);
    CHECK(field_scene.x88 == 1);
    press(HOST_POINTER_RIGHT);
    frame(0);
    EQUAL(field_scene.x88, 5);
    test_case("the PDA ends a walk");
    open_room(1, 30, 30, 0.0f);
    at_cell(40, 30);
    press(HOST_POINTER_LEFT);
    frame(0);
    frame(0);
    field_hud.panel.state = 2;
    field_hud.panel.pos.x = 10.0f;
    field_hud.panel.pos.y = 220.0f;
    fld_hud_panel_draw(list);
    host_pointer_post_move(15, 225, 480, 272);
    press(HOST_POINTER_LEFT);
    frame(0);
    CHECK(field_scene.x88 == 11);
    field_scene.x88 = 1;
    field_player.lock = 1;
    frame(0);
    frame(0);
    EQUAL(me()->anim, 0);
}

static int says(const char *text)
{
    int i;

    rects = texts = layers = written[0] = 0;
    fld_scene_draw();
    for (i = 0; text[i] && text[i] == written[i]; i++)
        ;
    return text[i] == written[i];
}

static void look_at_cell(int x, int z)
{
    at_cell(x, z);
    frame(0);
}

static void tips(void)
{
    static int list[8];
    int k, i, x, y;

    test_case("what the buttons do, for what is under the pointer");
    open_room(1, 30, 30, 0.0f);
    frame(0);
    CHECK(says("") && layers == 0);                       /* no mouse yet */
    look_at_cell(33, 30);
    CHECK(says("Go here|Menu") && layers == 4);
    wall(33, 30);
    look_at_cell(33, 31);
    look_at_cell(33, 30);
    CHECK(says(""));
    field_bg_state.n_cells = 1;
    exits[0].x = 33;
    exits[0].z = 28;
    look_at_cell(33, 28);
    CHECK(says("Exit"));
    item_x = 28;
    item_z = 32;
    look_at_cell(28, 32);
    CHECK(says("Pick up"));
    item_x = -1;
    person(0, 77, 5, 26, 30);
    look_at_cell(26, 30);
    CHECK(says("Menu|#b"));                               /* 1: Talk, in the language of the game */
    event_x = 30;
    event_z = 34;
    for (event_kind = 1; event_kind < 5; event_kind++) {
        static const char *const label[4] = { "#i", "#j", "Use", "#l" };

        look_at_cell(30, 34);
        CHECK(says(label[event_kind - 1]));               /* 8 to 11; a missing text has a word instead */
    }
    event_kind = 0;
    field_hud.panel.state = 2;
    field_hud.panel.pos.x = 10.0f;
    field_hud.panel.pos.y = 220.0f;
    fld_hud_panel_draw(list);
    host_pointer_post_move(20, 230, 480, 272);
    frame(0);
    CHECK(says("PDA"));
    open_room(12, 14, 20, 0.0f);
    look_at_cell(13, 20);
    CHECK(says("Enter"));
    test_case("not in a menu, not with the pad, not with the bar of R");
    open_room(1, 30, 30, 0.0f);
    look_at_cell(33, 30);
    field_scene.x88 = 9;
    CHECK(says(""));
    field_scene.x88 = 1;
    CHECK(says("Go here|Menu"));
    pad[0] |= 0x200;
    CHECK(says(""));
    frame(0x10);
    CHECK(says(""));
    look_at_cell(33, 30);
    CHECK(says("Go here|Menu"));
    host_pointer_post_leave();
    frame(0);
    CHECK(says(""));
    test_case("the floor falls silent under a pointer that rests, an exit does not");
    for (k = 0; k < 2; k++) {
        open_room(1, 30, 30, 0.0f);
        field_bg_state.n_cells = k;
        exits[0].x = 33;
        exits[0].z = 30;
        look_at_cell(33, 30);
        for (i = 0; i < 50; i++)
            frame(0);
        CHECK(says(k ? "Exit" : "Go here|Menu"));
        for (i = 0; i < 20; i++)
            frame(0);
        CHECK(says(k ? "Exit" : ""));
        look_at_cell(33, 31);
        CHECK(says("Go here|Menu"));
    }
    test_case("the tip stays on the screen and off the pointer");
    for (y = 0; y < 272; y += 15) {
        for (x = 0; x < 480; x += 15) {
            open_room(1, 30, 30, 0.0f);
            host_pointer_post_move(x, y, 480, 272);
            frame(0);
            if (says(""))
                continue;                                 /* out of the room */
            for (i = 0; i < rects; i++) {
                int *r = rect[i];

                CHECK(r[0] >= 0 && r[1] >= 0 && r[0] + r[2] <= 480 && r[1] + r[3] <= 272);
                CHECK(r[0] >= rect[0][0] && r[1] >= rect[0][1] && r[0] + r[2] <= rect[0][0] + rect[0][2] && r[1] + r[3] <= rect[0][1] + rect[0][3]);
            }
            CHECK(!(x >= rect[0][0] && x < rect[0][0] + rect[0][2] && y >= rect[0][1] && y < rect[0][1] + rect[0][3]));
            CHECK(text_at[1][0] >= text_at[0][0] + 7 * 6 && text_at[1][0] + 4 * 6 <= rect[0][0] + rect[0][2]);
        }
    }
}

/* What the menu says becomes the reason that ends the walk (docs/features/F489). */
int menu_says, hud, menu_gone;
int fcal_update(void) { return menu_says; }
int fld_hud_hidden(void) { return 1; }
void fld_hud_show(void) { hud++; }
void fcal_free(void) { menu_gone++; }

static void menu(void)
{
    static const int reason[][3] = { { 3, 8, 1 }, { 4, 9, 1 }, { 5, 20, 0 }, { 6, 23, 1 }, { 7, 11, 0 } };
    int i;

    test_case("menu: each result ends the walk with its reason");
    for (i = 0; i < 5; i++) {
        host_pointer_post_leave();
        field_scene.saving = 1;
        field_scene.x88 = 12;
        menu_says = 0;
        frame(0);
        EQUAL(field_scene.x88, 12);
        menu_says = reason[i][0];
        hud = menu_gone = 0;
        frame(0);
        CHECK(field_scene.x88 == 23 && field_scene.bg == reason[i][1] && field_scene.xa8 == reason[i][2]);
        EQUAL(menu_gone, menu_says == 7);
        EQUAL(hud, menu_says == 7);
        frame(0);
        EQUAL(field_scene.saving, 0);
    }
    field_scene.xa8 = 0;
}

void suite(void)
{
    places();
    long_way();
    cancels();
    people();
    events_and_exits();
    pda();
    tips();
    menu();
}
