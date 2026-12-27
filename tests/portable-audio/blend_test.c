/* Every blend of the PSP against what the shader and OpenGL make of it together (platform/pc/video/ge_blend.h). */
#include "video/ge_blend.h"
#include <math.h>
#include <stdio.h>

static float one(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

/* the factor as the PSP has it; other: the color of the other side */
static float psp(int f, float other, float sa, float da, float fix)
{
    switch (f) {
    case 0: return other;
    case 1: return 1 - other;
    case 2: return sa;
    case 3: return 1 - sa;
    case 4: return da;
    case 5: return 1 - da;
    case 6: return one(2 * sa);
    case 7: return 1 - one(2 * sa);
    default: return fix;
    }
}

static float gl(int f, float other, float sa, float da, float constant)
{
    float v[] = { 1, 0, other, 1 - other, sa, 1 - sa, da, 1 - da, constant };
    return v[f];
}

static float mix(int op, float s, float a, float d, float b)
{
    switch (op) {
    case 0: return one(s * a + d * b);
    case 1: return one(s * a - d * b);
    case 2: return one(d * b - s * a);
    case 3: return s < d ? s : d;
    default: return s > d ? s : d;
    }
}

int main(void)
{
    static const float v[] = { 0, 0.2f, 0.5f, 0.75f, 1 }, fixes[] = { 0, 64 / 255.0f, 128 / 255.0f, 1 };
    int op, a, b, i, j, k, l, m, n = 0;

    for (op = 0; op < 5; op++)
        for (a = 0; a <= 10; a++)
            for (b = 0; b <= 10; b++)
                for (i = 0; i < 5; i++)
                    for (j = 0; j < 5; j++)
                        for (k = 0; k < 5; k++)
                            for (l = 0; l < 4; l++)
                                for (m = 0; m < 4; m++) {
                                    float s = v[i], d = v[j], sa = v[k], da = 1, c = s, out;
                                    unsigned int fb = (unsigned int)(fixes[m] * 255 + 0.5f) * 0x10101;
                                    GeBlend g = ge_blend(op << 8 | b << 4 | a, fb);
                                    float want, got, a2 = one(2 * sa);

                                    if (a == 8 || a == 9 || b == 8 || b == 9)
                                        continue;              /* the alpha of the target, doubled: a target of the port has it as 1 */
                                    c *= g.shader == GE_SRC_ALPHA ? sa : g.shader == GE_SRC_INV_ALPHA ? 1 - sa : g.shader == GE_SRC_DOUBLE ? a2
                                        : g.shader == GE_SRC_INV_DOUBLE ? 1 - a2 : g.shader == GE_SRC_FIXED ? fixes[l] : 1;
                                    out = g.double_alpha ? a2 : sa;
                                    want = mix(op, s, psp(a, d, sa, da, fixes[l]), d, psp(b, s, sa, da, fixes[m]));
                                    got = mix(g.op, c, gl(g.src, d, out, da, fixes[g.fixed_a ? l : m]), d, gl(g.dst, c, out, da, fixes[g.fixed_a ? l : m]));
                                    n++;
                                    if (fabsf(want - got) > 0.003f) {
                                        printf("op %d, factors %d and %d: %f, not %f\n", op, a, b, got, want);
                                        return 1;
                                    }
                                }
    printf("%d blends\n", n);
    return n > 100000 ? 0 : 1;
}
