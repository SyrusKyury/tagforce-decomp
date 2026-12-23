/* D01 to D04 of the plan. The camera is a made-up one, a little above the player as in the game; its numbers are not the game's. */
#include "check.h"
#include "host_pointer_duel.h"

static float mvp[16];
static const float flat[4] = { 0, 0, 0, 1 };
static const float sideways[4] = { 0, 0.70710678f, 0, 0.70710678f }; /* defense position: a quarter turn around Y */
static const float standing[4] = { 0.70710678f, 0, 0, 0.70710678f }; /* a quarter turn around X */
static const float turned_over[4] = { 0, 0, 1, 0 };

static float absolute(float v)
{
    return v < 0 ? -v : v;
}

/* out = b * a in the order of the game's mat4_mul(out, a, b): a first */
static void multiply(float out[16], const float a[16], const float b[16])
{
    int c, r, k;

    for (c = 0; c < 4; c++)
        for (r = 0; r < 4; r++) {
            float v = 0;

            for (k = 0; k < 4; k++)
                v += b[k * 4 + r] * a[c * 4 + k];
            out[c * 4 + r] = v;
        }
}

/* camera at `height` over z = `back`, looking down by the angle with this cosine and sine */
static void camera(float height, float back, float cosine, float sine)
{
    float view[16] = { 0 }, projection[16] = { 0 };

    view[0] = 1;
    view[5] = cosine;
    view[6] = sine;
    view[9] = -sine;
    view[10] = cosine;
    view[13] = -height * cosine + back * sine;
    view[14] = -height * sine - back * cosine;
    view[15] = 1;
    projection[0] = 1.4f;
    projection[5] = 1.4f * 480.0f / 272.0f;
    projection[10] = -1.02f;
    projection[11] = -1;
    projection[14] = -20;
    multiply(mvp, view, projection);
}

static HostDuelTarget target(float x, float y, float z, const float rot[4], int layer)
{
    HostDuelTarget t;
    int i;

    t.pos[0] = x;
    t.pos[1] = y;
    t.pos[2] = z;
    for (i = 0; i < 4; i++)
        t.rot[i] = rot[i];
    t.layer = layer;
    t.location = 0;
    return t;
}

static int pick(const HostDuelTarget *t, int n, float x, float y, float z)
{
    float p[3], s[2];

    p[0] = x;
    p[1] = y;
    p[2] = z;
    if (!host_duel_project(mvp, p, s))
        return -2;
    return host_duel_pick(mvp, t, n, s[0], s[1]);
}

/* the action window's own steps, from func_088215A0 */
static void action_window(const float m[16], const float p[3], float out[2])
{
    float x = m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12], y = m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13];
    float w = m[3] * p[0] + m[7] * p[1] + m[11] * p[2] + m[15];

    x = 480.0f * x / w;
    y = -272.0f * y / w;
    x += 2122.0f;
    y += 2044.0f;
    x -= 1808.0f;
    y -= 1912.0f;
    out[0] = x;
    out[1] = y;
}

static void d01_projection(void)
{
    float p[3], got[2], want[2];
    int i;

    test_case("D01 projection");
    camera(700, 800, 0.75f, 0.6614378f);
    for (i = 0; i < 300; i++) {
        p[0] = (float)(i * 37 % 700) - 350;
        p[1] = (float)(i * 11 % 200);
        p[2] = (float)(i * 53 % 800) - 350;
        got[0] = got[1] = -1;
        CHECK(host_duel_project(mvp, p, got));
        action_window(mvp, p, want);
        if (absolute(got[0] - want[0]) > 0.01f || absolute(got[1] - want[1]) > 0.01f) {
            CHECK(!"differs from the action window");
            return;
        }
    }
    /* behind the camera, and matrices that are none */
    p[0] = p[1] = 0;
    p[2] = 5000;
    got[0] = 7;
    EQUAL(host_duel_project(mvp, p, got), 0);
    EQUAL((int)got[0], 7);
    EQUAL(host_duel_project(0, p, got), 0);
    for (i = 0; i < 16; i++)
        mvp[i] = 0;
    EQUAL(host_duel_project(mvp, p, got), 0);
    mvp[15] = 1;
    mvp[12] = 1e30f;
    EQUAL(host_duel_project(mvp, p, got), 0);
    mvp[12] = 0;
    mvp[15] = __builtin_nanf("");
    EQUAL(host_duel_project(mvp, p, got), 0);
}

static void d02_field(void)
{
    /* the player's monster zones, a card in defense position in the middle one */
    HostDuelTarget t[5];
    int i;

    test_case("D02 cards on the field");
    camera(700, 800, 0.75f, 0.6614378f);
    for (i = 0; i < 5; i++)
        t[i] = target((float)(i - 2) * 105, 0, 85, i == 2 ? sideways : flat, HOST_DUEL_FIELD);
    for (i = 0; i < 5; i++)
        EQUAL(pick(t, 5, (float)(i - 2) * 105, 0, 85), i);
    /* the edges: 31 x 44 upright, 44 x 31 sideways */
    EQUAL(pick(t, 5, 105 + 30, 0, 85 + 43), 3);
    EQUAL(pick(t, 5, 105 + 32, 0, 85), -1);
    EQUAL(pick(t, 5, 105, 0, 85 - 45), -1);
    EQUAL(pick(t, 5, 105, 0, 85 + 45), -1);
    EQUAL(pick(t, 5, 43, 0, 85 - 30), 2);
    EQUAL(pick(t, 5, -43, 0, 85 + 30), 2);
    EQUAL(pick(t, 5, 0, 0, 85 + 33), -1);
    /* face down is the same place */
    t[1] = target(-105, 0, 85, turned_over, HOST_DUEL_FIELD);
    EQUAL(pick(t, 5, -105 - 30, 0, 85 - 43), 1);
    EQUAL(host_duel_pick(mvp, t, 5, -50, -50), -1);
    EQUAL(host_duel_pick(mvp, t, 0, 314, 132), -1);
    EQUAL(host_duel_pick(mvp, 0, 5, 314, 132), -1);
    EQUAL(host_duel_pick(0, t, 5, 314, 132), -1);
}

static void d03_overlap(void)
{
    HostDuelTarget t[4];
    float s[2], p[3] = { 0, 200, 440 };

    test_case("D03 overlap");
    camera(700, 800, 0.75f, 0.6614378f);
    /* a stack: the upper card is nearer */
    t[0] = target(0, 0, 85, flat, HOST_DUEL_FIELD);
    t[1] = target(0, 20, 85, flat, HOST_DUEL_FIELD);
    EQUAL(pick(t, 2, 0, 20, 85), 1);
    t[2] = t[1];
    EQUAL(pick(t, 3, 0, 20, 85), 1);

    /* a hand card before a field card at the same pixel, in both orders and even when it is farther away */
    host_duel_project(mvp, p, s);
    t[0] = target(0, 200, 440, standing, HOST_DUEL_HAND);
    EQUAL(host_duel_pick(mvp, t, 1, s[0], s[1]), 0);
    t[1] = target(0, 230, 470, standing, HOST_DUEL_FIELD);
    EQUAL(host_duel_pick(mvp, t + 1, 1, s[0], s[1]), 0);
    EQUAL(host_duel_pick(mvp, t, 2, s[0], s[1]), 0);
    t[2] = t[0];
    EQUAL(host_duel_pick(mvp, t + 1, 2, s[0], s[1]), 1);

    /* a full hand: 65 units apart, cards overlap by nothing; then 400 / 9 apart, where the nearer or first one wins */
    t[0] = target(-33, 200, 440, standing, HOST_DUEL_HAND);
    t[1] = target(0, 201, 441, standing, HOST_DUEL_HAND);
    EQUAL(pick(t, 2, -10, 200, 440), 1);
    EQUAL(pick(t, 2, -50, 200, 440), 0);
}

static void d04_behind(void)
{
    HostDuelTarget t[2];

    test_case("D04 behind the camera");
    /* a low camera in the middle of the field: one card behind it, one half behind */
    camera(60, 0, 1, 0);
    t[0] = target(0, 60, 300, standing, HOST_DUEL_FIELD);
    t[1] = target(0, 0, 10, flat, HOST_DUEL_FIELD);
    EQUAL(host_duel_pick(mvp, t, 2, 314, 132), -1);
    EQUAL(host_duel_pick(mvp, t, 2, 314, 250), -1);
    t[1] = target(0, 60, -300, standing, HOST_DUEL_FIELD);
    EQUAL(host_duel_pick(mvp, t, 2, 314, 132), 1);
    /* edge on, a card has no surface */
    t[1] = target(0, 60, -300, flat, HOST_DUEL_FIELD);
    EQUAL(host_duel_pick(mvp, t, 2, 314, 132), -1);
}

void suite(void)
{
    d01_projection();
    d02_field();
    d03_overlap();
    d04_behind();
}
