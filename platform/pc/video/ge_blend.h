/* Blending of the PSP on an OpenGL that has one constant color and no doubled alpha (command 0xDF and the two fixed colors 0xE0, 0xE1).
   result = source * A op target * B. What A needs from the source or from a fixed color is multiplied in the shader; the constant color of GL is then free for B. */
#ifndef TFGX_GE_BLEND_H
#define TFGX_GE_BLEND_H

enum { GE_SRC_NONE, GE_SRC_ALPHA, GE_SRC_INV_ALPHA, GE_SRC_DOUBLE, GE_SRC_INV_DOUBLE, GE_SRC_FIXED };         /* u_srcf of the shader */
/* what is left for GL */
enum { GE_F_ONE, GE_F_ZERO, GE_F_COLOR, GE_F_INV_COLOR, GE_F_SRC_ALPHA, GE_F_INV_SRC_ALPHA, GE_F_DST_ALPHA, GE_F_INV_DST_ALPHA, GE_F_CONSTANT };

typedef struct {
    int shader;                        /* GE_SRC_*: the source color times this */
    int double_alpha;                  /* the alpha that leaves the shader is twice the one of the source, 1 at most: for B */
    int src, dst;                      /* GE_F_*; COLOR is the one of the other side */
    int fixed_a;                       /* the constant color of GL is the first fixed color, not the second */
    int op;                            /* 0 add, 1 source - target, 2 target - source, 3 min, 4 max */
} GeBlend;

static GeBlend ge_blend(unsigned int cmd, unsigned int fixb)
{
    static const signed char side[8] = { GE_F_COLOR, GE_F_INV_COLOR, GE_F_SRC_ALPHA, GE_F_INV_SRC_ALPHA, GE_F_DST_ALPHA, GE_F_INV_DST_ALPHA, GE_F_SRC_ALPHA, GE_F_INV_SRC_ALPHA };
    int a = cmd & 15, b = cmd >> 4 & 15;
    int by_color = b < 2;              /* B is the source color: then the shader has to leave that alone, and GL does A */
    GeBlend r = { GE_SRC_NONE, 0, GE_F_ONE, GE_F_ONE, 0, 0 };

    r.op = (cmd >> 8 & 7) < 5 ? (int)(cmd >> 8 & 7) : 0;
    if (r.op >= 3)                     /* min and max know no factors */
        return r;
    switch (a) {
    case 0: r.src = GE_F_COLOR; break;
    case 1: r.src = GE_F_INV_COLOR; break;
    case 2: if (by_color) r.src = GE_F_SRC_ALPHA; else r.shader = GE_SRC_ALPHA; break;
    case 3: if (by_color) r.src = GE_F_INV_SRC_ALPHA; else r.shader = GE_SRC_INV_ALPHA; break;
    case 4: case 8: r.src = GE_F_DST_ALPHA; break;
    case 5: case 9: r.src = GE_F_INV_DST_ALPHA; break;
    case 6: if (by_color) r.src = GE_F_SRC_ALPHA; else r.shader = GE_SRC_DOUBLE; break;
    case 7: if (by_color) r.src = GE_F_INV_SRC_ALPHA; else r.shader = GE_SRC_INV_DOUBLE; break;
    default: if (by_color) r.src = GE_F_CONSTANT; else r.shader = GE_SRC_FIXED; break;
    }
    r.fixed_a = by_color;
    r.double_alpha = b == 6 || b == 7 || (by_color && (a == 6 || a == 7));
    if (b < 8)
        r.dst = side[b];
    else if (b < 10)
        r.dst = b == 8 ? GE_F_DST_ALPHA : GE_F_INV_DST_ALPHA;
    else
        r.dst = (fixb & 0xFFFFFF) == 0xFFFFFF ? GE_F_ONE : (fixb & 0xFFFFFF) == 0 ? GE_F_ZERO : GE_F_CONSTANT;
    return r;
}
#endif
