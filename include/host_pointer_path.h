/* Clicks on the floor of a room, for the port only (docs/features/F335/FEATURE.md, sections 4.4 and 6.2): which cell is under the
   pointer and how to walk there. Pure functions over numbers the caller copies from the game; game thread only.

   A map is a window of cells around the player, not the whole room: only cells on the screen can be clicked, and those are at most
   18 away. Rooms can then have any size at a constant cost. */
#ifndef HOST_POINTER_PATH_H
#define HOST_POINTER_PATH_H

#define HOST_PATH_SIDE 64                                 /* cells of a window on each axis, at most */
#define HOST_PATH_CELLS (HOST_PATH_SIDE * HOST_PATH_SIDE)

#define HOST_PATH_BLOCKED 0
#define HOST_PATH_FREE 1
#define HOST_PATH_EXIT 2                                  /* standing on it leaves the room: only as a destination */

/* Cells are numbered inside the window, by rows: x + z * w. */
typedef struct HostPathMap {
    int x0, z0;                  /* first cell of the window in the room */
    int w, h;                    /* cells of the window */
    const unsigned char *cells;  /* w * h values HOST_PATH_* */
    const float *heights;        /* the room's vertex grid: x, y, z of each vertex, by rows */
    int vertex_w, vertex_h;      /* vertices of the grid; cell (x, z) of the room has its corners at x..x + 1, z..z + 1 */
} HostPathMap;

/* Pixel of a point of the room, by the camera of f_cam.c that follows the player: orthographic, from (+4, +4, +4), 64 pixels a unit. */
void host_path_project(const float player[3], const float point[3], float out[2]);
/* The cell drawn at the pixel, blocked ones included; where the floor overlaps, the one nearest to the camera. -1: none, or a bad map. */
int host_path_pick(const HostPathMap *map, const float player[3], float sx, float sy);
/* The shortest walk from `from` to the nearest of the goals: its cells without `from`, in order, into path. Returns their number, 0 when
   `from` is a goal, -1 when there is no way, the input is bad or the path needs more than `capacity` cells. The same input gives the same
   path. Diagonal steps need both cells beside them free. */
int host_path_find(const HostPathMap *map, int from, const int *goals, int n_goals, unsigned short *path, int capacity);
/* The free cell that can be reached from `from` and is closest to `goal` in a straight line; `from` when nothing is closer, -1 for bad input. */
int host_path_nearest(const HostPathMap *map, int from, int goal);

#endif
