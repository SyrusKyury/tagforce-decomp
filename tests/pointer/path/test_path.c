/* Rooms drawn as text: '#' blocked, '.' free, 'E' exit. F01 to F07 and the search part of F13 of the plan. */
#include "check.h"
#include "host_pointer_path.h"

#define MAX_VERTICES (72 * 72)

static unsigned char cells[HOST_PATH_CELLS + 1];
static float grid[MAX_VERTICES * 3];
static HostPathMap map;
static unsigned short path[HOST_PATH_CELLS];

static float absolute(float v)
{
    return v < 0 ? -v : v;
}

/* a room of w x h cells; the floor is flat until a test bends it */
static void floor_of(int w, int h)
{
    int x, z;

    for (z = 0; z <= h; z++) {
        for (x = 0; x <= w; x++) {
            float *v = grid + 3 * (x + z * (w + 1));

            v[0] = 0.5f * (float)x;
            v[1] = 0.0f;
            v[2] = 0.5f * (float)z;
        }
    }
    map.heights = grid;
    map.vertex_w = w + 1;
    map.vertex_h = h + 1;
}

static void room(const char *const *rows, int h)
{
    int w = 0, x, z;

    while (rows[0][w])
        w++;
    for (z = 0; z < h; z++)
        for (x = 0; x < w; x++)
            cells[x + z * w] = rows[z][x] == '#' ? HOST_PATH_BLOCKED : rows[z][x] == 'E' ? HOST_PATH_EXIT : HOST_PATH_FREE;
    map.x0 = map.z0 = 0;
    map.w = w;
    map.h = h;
    map.cells = cells;
    floor_of(w, h);
}

static int at(int x, int z)
{
    return x + z * map.w;
}

static int walk(int from, int to)
{
    return host_path_find(&map, from, &to, 1, path, HOST_PATH_CELLS);
}

/* every step goes to a neighbour, over free cells, without cutting a corner; only the end may be an exit */
static void check_steps(int from, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        int to = path[i], x = from % map.w, z = from / map.w, dx = to % map.w - x, dz = to / map.w - z;

        CHECK(dx >= -1 && dx <= 1 && dz >= -1 && dz <= 1 && (dx || dz));
        CHECK(cells[to] == HOST_PATH_FREE || (cells[to] == HOST_PATH_EXIT && i == n - 1));
        if (dx && dz)
            CHECK(cells[at(x + dx, z)] == HOST_PATH_FREE && cells[at(x, z + dz)] == HOST_PATH_FREE);
        from = to;
    }
}

/* the same by the matrices: look-at from (+4, +4, +4), then an orthographic view of 480 x 272 at 64 pixels a unit */
static void reference(const float player[3], const float p[3], float out[2])
{
    static const float right[3] = { 0.70710678f, 0.0f, -0.70710678f }, up[3] = { -0.40824829f, 0.81649658f, -0.40824829f };
    float r = 0, u = 0;
    int i;

    for (i = 0; i < 3; i++) {
        r += right[i] * (p[i] - player[i]);
        u += up[i] * (p[i] - player[i]);
    }
    out[0] = 240.0f + 64.0f * r;
    out[1] = 136.0f - 64.0f * u;
}

static void f01_projection(void)
{
    float player[3] = { 3.25f, 0.5f, 7.75f }, p[3], got[2], want[2];
    int i;

    test_case("F01 projection");
    host_path_project(player, player, got);
    CHECK(absolute(got[0] - 240) < 0.001f && absolute(got[1] - 136) < 0.001f);
    for (i = 0; i < 500; i++) {
        p[0] = (float)(i * 7 % 101) * 0.1f;
        p[1] = (float)(i * 13 % 37) * 0.1f - 1.0f;
        p[2] = (float)(i * 29 % 97) * 0.1f;
        host_path_project(player, p, got);
        reference(player, p, want);
        if (absolute(got[0] - want[0]) > 0.02f || absolute(got[1] - want[1]) > 0.02f) {
            CHECK(!"differs from the camera");
            return;
        }
    }
}

static void centre(int cell, float out[3])
{
    int x = map.x0 + cell % map.w, z = map.z0 + cell / map.w;
    const float *a = grid + 3 * (x + z * map.vertex_w), *b = a + 3 * (map.vertex_w + 1);

    out[0] = (a[0] + b[0]) / 2;
    out[1] = (a[1] + b[1]) / 2;
    out[2] = (a[2] + b[2]) / 2;
}

static int pick_at(const float player[3], const float p[3])
{
    float s[2];

    host_path_project(player, p, s);
    return host_path_pick(&map, player, s[0], s[1]);
}

static void f02_pick(void)
{
    static const char *const rows[] = { "....#...", "........", "..##....", "......E.", "........" };
    float player[3] = { 1.25f, 0, 1.25f }, p[3];
    int i, wrong = 0;

    test_case("F02 pick");
    room(rows, 5);
    for (i = 0; i < map.w * map.h; i++) {
        centre(i, p);
        wrong += pick_at(player, p) != i;
        /* and near the corners on both sides of the diagonal */
        p[0] += 0.24f;
        p[2] -= 0.24f;
        wrong += pick_at(player, p) != i;
        p[0] -= 0.48f;
        p[2] += 0.48f;
        wrong += pick_at(player, p) != i;
    }
    EQUAL(wrong, 0);
    p[0] = -0.1f;
    p[1] = 0;
    p[2] = 1;
    EQUAL(pick_at(player, p), -1);
    p[0] = 4.1f;
    EQUAL(pick_at(player, p), -1);

    test_case("F02 window in a larger room");
    floor_of(60, 60);
    map.x0 = 40;
    map.z0 = 50;
    centre(at(3, 2), p);
    EQUAL(pick_at(p, p), at(3, 2));
    /* a window over the edge of the room */
    map.x0 = 56;
    map.z0 = 57;
    centre(at(3, 2), p);
    EQUAL(pick_at(p, p), at(3, 2));
    p[0] = 30.2f;
    EQUAL(pick_at(p, p), -1);
    map.x0 = map.z0 = -2;
    centre(at(4, 3), p);
    EQUAL(pick_at(p, p), at(4, 3));
}

static void f03_overlap(void)
{
    static const char *const rows[] = { "......", "......", "......", "......", "......", "......" };
    float player[3] = { 1.5f, 0, 1.5f }, p[3], s[2], q[2];
    int i, cell;

    test_case("F03 height");
    room(rows, 6);
    /* a step up of 1 unit: cells from x = 3 are high */
    for (i = 0; i < 49; i++)
        if (i % 7 >= 3)
            grid[3 * i + 1] = 1.0f;
    centre(at(4, 2), p);
    EQUAL(pick_at(player, p), at(4, 2));
    /* the high floor hides a low cell behind it: the pixel shows both, the high one is nearer to the camera */
    centre(at(1, 0), p);
    host_path_project(player, p, s);
    for (cell = 0; cell < 36; cell++) {
        centre(cell, p);
        host_path_project(player, p, q);
        if (cell % 6 >= 3 && absolute(q[0] - s[0]) < 12 && absolute(q[1] - s[1]) < 7)
            break;
    }
    CHECK(cell < 36);
    EQUAL(host_path_pick(&map, player, q[0], q[1]), cell);
}

static void f04_shortest(void)
{
    static const char *const open[] = { "......", "......", "......", "......" };
    static const char *const wall[] = { "...#...", ".#.#.#.", ".#...#.", ".#####.", "......." };
    unsigned short first[HOST_PATH_CELLS];
    int goals[3], n, i;

    test_case("F04 shortest path");
    room(open, 4);
    EQUAL(walk(at(0, 0), at(0, 0)), 0);
    EQUAL(walk(at(0, 0), at(3, 3)), 3);
    EQUAL(path[0], at(1, 1));
    EQUAL(path[2], at(3, 3));
    EQUAL(walk(at(5, 0), at(0, 3)), 5);
    check_steps(at(5, 0), 5);
    goals[0] = at(5, 3);
    goals[1] = at(2, 0);
    goals[2] = at(0, 3);
    EQUAL(host_path_find(&map, at(0, 0), goals, 3, path, 99), 2);
    EQUAL(path[1], at(2, 0));

    room(wall, 5);
    n = walk(at(0, 0), at(6, 0));
    check_steps(at(0, 0), n);
    /* 2 right, 2 down, 2 right, 2 up, 2 right */
    EQUAL(n, 10);
    EQUAL(path[n - 1], at(6, 0));
    for (i = 0; i < n; i++)
        first[i] = path[i];
    EQUAL(walk(at(0, 0), at(6, 0)), n);
    for (i = 0; i < n; i++)
        EQUAL(path[i], first[i]);
}

static void f05_corners(void)
{
    static const char *const rows[] = { ".#.", "...", "..." };
    static const char *const diagonal[] = { ".#", "#." };

    test_case("F05 corners");
    room(rows, 3);
    EQUAL(walk(at(0, 0), at(2, 0)), 4);
    check_steps(at(0, 0), 4);
    EQUAL(walk(at(0, 0), at(1, 1)), 2);
    room(diagonal, 2);
    EQUAL(walk(at(0, 0), at(1, 1)), -1);
}

static void f06_exits(void)
{
    static const char *const rows[] = { "..E..", "##E##", "..E.." };
    static const char *const around[] = { "..E..", "....." };
    static const char *const start[] = { "E...", "####" };

    test_case("F06 exits");
    room(rows, 3);
    EQUAL(walk(at(0, 0), at(4, 0)), -1);
    EQUAL(walk(at(0, 0), at(2, 0)), 2);
    check_steps(at(0, 0), 2);
    /* one exit does not lead to the next */
    EQUAL(walk(at(0, 0), at(2, 1)), -1);
    room(around, 2);
    EQUAL(walk(at(0, 0), at(4, 0)), 4);
    check_steps(at(0, 0), 4);
    /* nor is one a corner to pass by */
    EQUAL(walk(at(1, 0), at(2, 1)), 2);
    room(start, 2);
    EQUAL(walk(at(0, 0), at(3, 0)), 3);
}

static void f07_limits(void)
{
    static const char *const rows[] = { "....", "####", "...." };
    int goal = 0, goals[2], i;
    HostPathMap bad;

    test_case("F07 limits");
    room(rows, 3);
    EQUAL(walk(at(0, 0), at(0, 2)), -1);
    EQUAL(walk(at(0, 0), at(1, 1)), -1);
    EQUAL(walk(-1, 0), -1);
    EQUAL(walk(12, 0), -1);
    EQUAL(walk(0, 12), -1);
    goals[0] = at(1, 0);
    goals[1] = -1;
    EQUAL(host_path_find(&map, 0, goals, 2, path, 9), -1);
    EQUAL(host_path_find(&map, 0, 0, 1, path, 9), -1);
    EQUAL(host_path_find(&map, 0, &goal, 0, path, 9), -1);
    EQUAL(host_path_find(&map, 0, &goal, 1, 0, 9), -1);
    EQUAL(host_path_find(0, 0, &goal, 1, path, 9), -1);
    goal = at(3, 0);
    path[0] = 77;
    EQUAL(host_path_find(&map, 0, &goal, 1, path, 2), -1);
    EQUAL(path[0], 77);
    EQUAL(host_path_find(&map, 0, &goal, 1, path, 3), 3);
    EQUAL(host_path_nearest(&map, 0, 12), -1);
    EQUAL(host_path_nearest(0, 0, 0), -1);
    bad = map;
    bad.w = HOST_PATH_SIDE + 1;
    EQUAL(host_path_find(&bad, 0, &goal, 1, path, 9), -1);
    EQUAL(host_path_pick(&bad, grid, 240, 136), -1);
    bad = map;
    bad.heights = 0;
    EQUAL(host_path_pick(&bad, grid, 240, 136), -1);
    bad = map;
    bad.cells = 0;
    EQUAL(host_path_nearest(&bad, 0, 0), -1);

    /* the largest window, from corner to corner around long walls */
    for (i = 0; i < HOST_PATH_CELLS; i++) {
        int x = i % HOST_PATH_SIDE, z = i / HOST_PATH_SIDE;

        cells[i] = z % 2 && x != (z % 4 == 1 ? HOST_PATH_SIDE - 1 : 0) ? HOST_PATH_BLOCKED : HOST_PATH_FREE;
    }
    map.w = map.h = HOST_PATH_SIDE;
    floor_of(64, 64);
    i = walk(0, at(0, HOST_PATH_SIDE - 2));
    CHECK(i > 1900);
    check_steps(0, i);
}

static void f13_nearest(void)
{
    static const char *const rows[] = { ".....#..", ".....#..", ".....#..", "######..", "E......." };
    static const char *const block[] = { "...", ".#.", "..." };

    test_case("F13 nearest");
    room(rows, 5);
    EQUAL(host_path_nearest(&map, at(0, 0), at(7, 1)), at(4, 1));
    EQUAL(host_path_nearest(&map, at(0, 0), at(2, 2)), at(2, 2));
    EQUAL(host_path_nearest(&map, at(4, 1), at(7, 1)), at(4, 1));
    /* never an exit */
    EQUAL(host_path_nearest(&map, at(6, 0), at(0, 4)), at(1, 4));
    /* a wall: ties to the lower index, unless the player already stands as close */
    room(block, 3);
    EQUAL(host_path_nearest(&map, at(2, 2), at(1, 1)), at(1, 0));
    EQUAL(host_path_nearest(&map, at(1, 2), at(1, 1)), at(1, 2));
}

void suite(void)
{
    f01_projection();
    f02_pick();
    f03_overlap();
    f04_shortest();
    f05_corners();
    f06_exits();
    f07_limits();
    f13_nearest();
}
