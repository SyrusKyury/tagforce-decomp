/* The people of the map that a scene moves (include/host_stage_field.h), in rooms made by the test. */
#include "check.h"
#include "libfield.h"
#include "host_pointer.h"
#include "host_pointer_path.h"
#include "host_pointer_field.h"
#include "host_stage.h"

#define CHECK_EQ(a, b) CHECK((a) == (b))
#define W 100
#define H 60

extern unsigned int pad[20];           /* game.c: down, trig, release, rep, stick x and y */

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

unsigned int rand(void) { return 0; }
void fld_npc_update(void);
void fld_player_update(void);

static int ask(int what, int who, int x, int z, int dir, int run)
{
    HostStage s = { what, who, x, z, dir, run, 7 };

    host_stage_start(&s);
    return s.there;
}
static int arrived(int who) { HostStage s = { HOST_STAGE_WAIT, who, 0, 0, 0, 0, 0 }; return host_stage_done(&s); }
static int frames(int who)                              /* until he has arrived */
{
    int n = 0;

    while (!arrived(who) && n < 2000) {
        fld_npc_update();
        fld_player_update();
        n++;
    }
    return n;
}
static int near(float a, float b) { return a - b < 0.01f && b - a < 0.01f; }
static int in_cell(FieldChr *c, int x, int z) { return near(c->pos.x, 0.25f + 0.5f * x) && near(c->pos.z, 0.25f + 0.5f * z); }

void suite(void)
{
    FieldNpc *a, *b;
    int n, run, i;

    test_case("walks");
    open_room(3, 20, 20, 0.0f);
    field_player.lock = 0;
    a = person(0, 5, 7, 10, 10);
    a->xa4 = 2;
    a->xa8 = 100000;                                    /* he waits before he walks around by himself */
    ask(HOST_STAGE_WALK, 5, 14, 10, -1, 0);
    CHECK_EQ(arrived(5), 0);
    CHECK_EQ(arrived(1), 1);
    fld_npc_update();
    CHECK_EQ(a->m.c.anim, 1);
    CHECK_EQ(a->m.c.dir, 7);                            /* +x */
    n = frames(5);
    CHECK(in_cell(&a->m.c, 14, 10));
    CHECK_EQ(a->m.c.anim, 0);
    CHECK_EQ(a->xac, 14);
    CHECK_EQ(a->xa4, 2);
    CHECK_EQ(marks[10 + 10 * W], 0);
    fld_npc_update();
    CHECK_EQ(marks[14 + 10 * W], 3);
    ask(HOST_STAGE_WALK, 5, 10, 10, 1, 1);
    run = frames(5);
    CHECK(run < n * 2 / 3);
    CHECK_EQ(a->m.c.dir, 1);                            /* as asked for the end */
    CHECK_EQ(a->m.c.run, 0);

    test_case("around a wall");
    for (i = 5; i < 16; i++)
        wall(12, i);
    ask(HOST_STAGE_WALK, 5, 14, 10, -1, 0);
    for (n = 0; !arrived(5) && n < 2000; n++) {
        int x = (int)(a->m.c.pos.x / 0.5f), z = (int)(a->m.c.pos.z / 0.5f);

        fld_npc_update();
        CHECK(x != 12 || z < 5 || z > 15);
    }
    CHECK(in_cell(&a->m.c, 14, 10));
    for (i = 0; i < H; i++)                             /* no way: straight there, the scene goes on */
        wall(12, i);
    ask(HOST_STAGE_WALK, 5, 10, 10, -1, 0);
    CHECK(frames(5) < 200);
    CHECK(in_cell(&a->m.c, 10, 10));
    ask(HOST_STAGE_WALK, 5, 10, 10, 3, 0);              /* he is there already */
    CHECK_EQ(arrived(5), 1);
    CHECK_EQ(a->m.c.dir, 3);

    test_case("the player");
    open_room(3, 20, 20, 0.0f);
    field_player.lock = 0;
    ask(HOST_STAGE_WALK, HOST_STAGE_PLAYER, 24, 24, -1, 0);
    fld_npc_update();
    fld_player_update();
    CHECK_EQ(me()->anim, 1);
    CHECK_EQ(me()->dir, 0);                             /* down on the screen */
    frames(HOST_STAGE_PLAYER);
    CHECK_EQ(cell_x(), 24);
    CHECK_EQ(cell_z(), 24);
    fld_player_update();
    CHECK_EQ(me()->anim, 0);
    ask(HOST_STAGE_PLACE, HOST_STAGE_PLAYER, 30, 12, 4, 0);
    CHECK(in_cell(me(), 30, 12));
    CHECK_EQ(me()->dir, 4);

    test_case("turns and places");
    a = person(0, 5, 7, 10, 10);
    b = person(1, 6, 7, 10, 20);
    ask(HOST_STAGE_TURN, 5, 6, 0, 8, 0);
    CHECK_EQ(a->m.c.dir, 1);                            /* +z */
    ask(HOST_STAGE_TURN, 6, 5, 0, 8, 0);
    CHECK_EQ(b->m.c.dir, 5);
    ask(HOST_STAGE_TURN, 5, 0, 0, 2, 0);
    CHECK_EQ(a->m.c.dir, 3);                            /* 2 has no picture */
    b->m.c.visible = 0;
    ask(HOST_STAGE_PLACE, 6, 11, 21, 7, 0);
    CHECK_EQ(b->m.c.visible, 1);
    CHECK(in_cell(&b->m.c, 11, 21));
    ask(HOST_STAGE_PLACE, 6, 200, 21, 7, 0);            /* not in this room */
    CHECK(in_cell(&b->m.c, 11, 21));

    test_case("who comes with the scene goes with it");
    field_npcs.talk_id = 5; field_npcs.talking = 1; field_npcs.talk_dir = 3; a->turned = 1; a->saved_dir = 7;
    CHECK_EQ(ask(HOST_STAGE_LOOK, 5, 0, 0, 0, 0), 1);
    CHECK_EQ(ask(HOST_STAGE_LOOK, 9, 0, 0, 0, 0), 0);
    b = person(2, 9, 7, 12, 12);
    field_npcs.talk_id = -1;                            /* as the command 8 leaves it */
    ask(HOST_STAGE_LOADED, 9, 0, 0, 0, 0);
    CHECK_EQ(field_npcs.talk_id, 5);
    ask(HOST_STAGE_WALK, 9, 30, 12, -1, 0);
    ask(HOST_STAGE_LEAVE, 0, 0, 0, 0, 0);
    CHECK_EQ(b->m.active, 0);
    CHECK_EQ(arrived(0), 1);
    CHECK_EQ(a->m.active, 1);
    ask(HOST_STAGE_TURN, 5, 0, 0, 5, 0);
    CHECK_EQ(a->saved_dir, 5);                          /* he does not turn back from there */
    ask(HOST_STAGE_LEAVE, 5, 0, 0, 0, 0);
    CHECK_EQ(a->m.active, 0);
    CHECK_EQ(field_npcs.talking, 0);
    ask(HOST_STAGE_WALK, 5, 1, 1, 0, 0);                /* nobody: nothing happens */
    CHECK_EQ(arrived(0), 1);
    for (i = 0; i < 32; i++)
        person(i, 40 + i, 7, i, 30);
    CHECK_EQ(ask(HOST_STAGE_LOOK, 9, 0, 0, 0, 0), -1);
}
