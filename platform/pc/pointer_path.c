/* Contract in include/host_pointer_path.h. No game header and no state but the work area of the search. */
#include "host_pointer_path.h"

#define PIXELS_PER_UNIT 64.0f
#define SQRT_2 1.41421356f
#define SQRT_6 2.44948974f

/* the straight steps first: of two equally short paths the one with fewer diagonals at its start is taken, always the same */
static const signed char step_x[8] = { 0, 1, 0, -1, 1, 1, -1, -1 };
static const signed char step_z[8] = { 1, 0, -1, 0, 1, -1, -1, 1 };

#define NOT_SEEN 0xFFFF
static unsigned short came_from[HOST_PATH_CELLS];
static unsigned short queue[HOST_PATH_CELLS];

static int good_window(const HostPathMap *map)
{
    return map && map->cells && map->w > 0 && map->w <= HOST_PATH_SIDE && map->h > 0 && map->h <= HOST_PATH_SIDE;
}

static int in_window(const HostPathMap *map, int cell)
{
    return cell >= 0 && cell < map->w * map->h;
}

void host_path_project(const float player[3], const float point[3], float out[2])
{
    float dx = point[0] - player[0], dy = point[1] - player[1], dz = point[2] - player[2];

    out[0] = 240.0f + PIXELS_PER_UNIT * (dx - dz) / SQRT_2;
    out[1] = 136.0f - PIXELS_PER_UNIT * (2.0f * dy - dx - dz) / SQRT_6;
}

/* the side of the line a-b where p is; 0 on it */
static float side(const float a[2], const float b[2], float x, float y)
{
    return (b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0]);
}

static int in_triangle(const float a[2], const float b[2], const float c[2], float x, float y)
{
    float p = side(a, b, x, y), q = side(b, c, x, y), r = side(c, a, x, y);

    return (p >= 0.0f && q >= 0.0f && r >= 0.0f) || (p <= 0.0f && q <= 0.0f && r <= 0.0f);
}

int host_path_pick(const HostPathMap *map, const float player[3], float sx, float sy)
{
    int x, z, i, best = -1;
    float best_depth = 0.0f;

    if (!good_window(map) || !map->heights || !player || map->vertex_w <= 0 || map->vertex_h <= 0)
        return -1;
    for (z = 0; z < map->h; z++) {
        for (x = 0; x < map->w; x++) {
            int vx = map->x0 + x, vz = map->z0 + z;
            const float *corner[4];
            float at[4][2], depth = 0.0f;

            if (vx < 0 || vz < 0 || vx + 1 >= map->vertex_w || vz + 1 >= map->vertex_h)
                continue;
            corner[0] = map->heights + 3 * (vx + vz * map->vertex_w);
            corner[1] = corner[0] + 3;
            corner[2] = corner[1] + 3 * map->vertex_w;
            corner[3] = corner[0] + 3 * map->vertex_w;
            for (i = 0; i < 4; i++) {
                host_path_project(player, corner[i], at[i]);
                depth += corner[i][0] + corner[i][1] + corner[i][2];
            }
            /* the game splits a cell on the diagonal from its first corner (fld_map_height) */
            if (!in_triangle(at[0], at[1], at[2], sx, sy) && !in_triangle(at[0], at[2], at[3], sx, sy))
                continue;
            if (best < 0 || depth > best_depth) {
                best = x + z * map->w;
                best_depth = depth;
            }
        }
    }
    return best;
}

/* whether the walk may go from (x, z) one step in direction d */
static int can_step(const HostPathMap *map, int x, int z, int d)
{
    int nx = x + step_x[d], nz = z + step_z[d];

    if (nx < 0 || nz < 0 || nx >= map->w || nz >= map->h || map->cells[nx + nz * map->w] == HOST_PATH_BLOCKED)
        return 0;
    return d < 4 || (map->cells[nx + z * map->w] == HOST_PATH_FREE && map->cells[x + nz * map->w] == HOST_PATH_FREE);
}

/* Breadth first from `from`. With goals, stops at the first one and returns it, -1 if there is none; without, fills came_from. */
static int search(const HostPathMap *map, int from, const int *goals, int n_goals)
{
    int head = 0, tail = 0, i;

    for (i = 0; i < map->w * map->h; i++)
        came_from[i] = NOT_SEEN;
    came_from[from] = (unsigned short)from;
    queue[tail++] = (unsigned short)from;
    while (head < tail) {
        int cell = queue[head++], d;

        for (i = 0; i < n_goals; i++) {
            if (goals[i] == cell)
                return cell;
        }
        /* an exit is the end of a walk; the player can start on one, in the frame a room opens */
        if (cell != from && map->cells[cell] == HOST_PATH_EXIT)
            continue;
        for (d = 0; d < 8; d++) {
            int x = cell % map->w, z = cell / map->w, next;

            if (!can_step(map, x, z, d))
                continue;
            next = cell + step_x[d] + step_z[d] * map->w;
            if (came_from[next] != NOT_SEEN)
                continue;
            came_from[next] = (unsigned short)cell;
            queue[tail++] = (unsigned short)next;
        }
    }
    return -1;
}

int host_path_find(const HostPathMap *map, int from, const int *goals, int n_goals, unsigned short *path, int capacity)
{
    int cell, i, n = 0;

    if (!good_window(map) || !in_window(map, from) || !goals || n_goals <= 0 || !path || capacity < 0)
        return -1;
    for (i = 0; i < n_goals; i++) {
        if (!in_window(map, goals[i]))
            return -1;
    }
    cell = search(map, from, goals, n_goals);
    if (cell < 0)
        return -1;
    for (i = cell; i != from; i = came_from[i])
        n++;
    if (n > capacity)
        return -1;
    for (i = n; cell != from; cell = came_from[cell])
        path[--i] = (unsigned short)cell;
    return n;
}

int host_path_nearest(const HostPathMap *map, int from, int goal)
{
    int cell, best, best_distance;

    if (!good_window(map) || !in_window(map, from) || !in_window(map, goal))
        return -1;
    search(map, from, 0, 0);
    best = from;
    best_distance = HOST_PATH_SIDE * HOST_PATH_SIDE * 2;
    for (cell = -1; cell < map->w * map->h; cell++) {
        int c = cell < 0 ? from : cell; /* the start first: another cell has to be closer */
        int dx = c % map->w - goal % map->w, dz = c / map->w - goal / map->w;

        if (c != from && (came_from[c] == NOT_SEEN || map->cells[c] != HOST_PATH_FREE))
            continue;
        if (dx * dx + dz * dz < best_distance) {
            best_distance = dx * dx + dz * dz;
            best = c;
        }
    }
    return best;
}
