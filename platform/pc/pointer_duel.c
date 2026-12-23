/* Contract in include/host_pointer_duel.h. No game header, no state. */
#include "host_pointer_duel.h"

/* The field is drawn around (314, 132), not in the middle of the screen: the card information panel is on the left. The numbers are
   those of func_088215A0: 2122 - 1808 and 2044 - 1912. */
#define CENTRE_X 314.0f
#define CENTRE_Y 132.0f
#define HALF_CARD_X 31.0f
#define HALF_CARD_Z 44.0f
#define FAR_AWAY 100000.0f        /* pixels; beyond it the matrix is broken, and so are comparisons with "not a number" */

/* projects p; the distance from the camera, or 0 */
static float project(const float m[16], const float p[3], float out[2])
{
    float w = m[3] * p[0] + m[7] * p[1] + m[11] * p[2] + m[15], x, y;

    if (!(w > 0.0f))
        return 0.0f;
    x = CENTRE_X + 480.0f * (m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12]) / w;
    y = CENTRE_Y - 272.0f * (m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13]) / w;
    if (!(x > -FAR_AWAY && x < FAR_AWAY && y > -FAR_AWAY && y < FAR_AWAY))
        return 0.0f;
    out[0] = x;
    out[1] = y;
    return w;
}

int host_duel_project(const float mvp[16], const float p[3], float out[2])
{
    return mvp && project(mvp, p, out) > 0.0f;
}

/* the X and Z axes of a rotated card (quat_to_mat4) */
static void card_axes(const float q[4], float right[3], float down[3])
{
    float x = q[0], y = q[1], z = q[2], w = q[3];

    right[0] = w * w + x * x - y * y - z * z;
    right[1] = 2.0f * (x * y + w * z);
    right[2] = 2.0f * (x * z - w * y);
    down[0] = 2.0f * (x * z + w * y);
    down[1] = 2.0f * (y * z - w * x);
    down[2] = w * w - x * x - y * y + z * z;
}

/* whether the pixel is on the drawn card, seen from either side */
static int covers(const float mvp[16], const HostDuelTarget *t, float x, float y)
{
    static const signed char corner_x[4] = { -1, 1, 1, -1 }, corner_z[4] = { -1, -1, 1, 1 };
    float right[3], down[3], at[4][2];
    int i, k, left = 0, other = 0;

    card_axes(t->rot, right, down);
    for (i = 0; i < 4; i++) {
        float p[3];

        for (k = 0; k < 3; k++)
            p[k] = t->pos[k] + (float)corner_x[i] * HALF_CARD_X * right[k] + (float)corner_z[i] * HALF_CARD_Z * down[k];
        if (!(project(mvp, p, at[i]) > 0.0f))
            return 0;
    }
    for (i = 0; i < 4; i++) {
        const float *a = at[i], *b = at[(i + 1) & 3];
        float side = (b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0]);

        left += side >= 0.0f;
        other += side <= 0.0f;
    }
    /* a card seen exactly edge on has no inside */
    return (left == 4) != (other == 4);
}

int host_duel_pick(const float mvp[16], const HostDuelTarget *targets, int n, float x, float y)
{
    int i, best = -1;
    float best_distance = 0.0f;

    if (!mvp || !targets)
        return -1;
    for (i = 0; i < n; i++) {
        const HostDuelTarget *t = &targets[i];
        float unused[2], distance;

        if (best >= 0 && t->layer < targets[best].layer)
            continue;
        distance = project(mvp, t->pos, unused);
        if (!(distance > 0.0f) || !covers(mvp, t, x, y))
            continue;
        if (best < 0 || t->layer > targets[best].layer || distance < best_distance) {
            best = i;
            best_distance = distance;
        }
    }
    return best;
}
