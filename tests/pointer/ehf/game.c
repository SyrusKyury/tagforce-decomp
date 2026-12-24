/* The matrices of the game, and a graphics chip that only remembers where things are drawn. */
float drawn[4];
int meshes;
static float view[16];

void drawn_clear(void);
void drawn_clear(void) { drawn[0] = drawn[1] = 1e9f; drawn[2] = drawn[3] = -1e9f; meshes = 0; }

void mat4_identity(float *m) { int i; for (i = 0; i < 16; i++) m[i] = i % 5 == 0; }

void mat4_mul(float *out, const float *a, const float *b)
{
    float r[16];
    int i, k, n;

    for (i = 0; i < 4; i++) {
        for (k = 0; k < 4; k++) {
            r[i * 4 + k] = 0;
            for (n = 0; n < 4; n++)
                r[i * 4 + k] += a[n * 4 + k] * b[i * 4 + n];
        }
    }
    for (i = 0; i < 16; i++)
        out[i] = r[i];
}

unsigned int *gfx_get_state(void) { static unsigned int s[4] = { 0, 30 }; return s; }

void *dl_set_matrix(void *list, int type, const float *m)
{
    int i;

    for (i = 0; i < 16 && type == 1; i++)
        view[i] = m[i];
    return list;
}

/* The position of a vertex for the four formats of the test. */
void *dl_draw_array(void *list, int prim, unsigned int type, int n, void *indices, char *verts)
{
    int i, size = 0, at = 0, k;

    (void)prim;
    (void)indices;
    meshes++;
    switch (type) {
    case 0x102: size = 10; at = 4; break;
    case 0x183: size = 20; at = 8; break;
    case 0x11E: size = 16; at = 8; break;
    case 0x40122: size = 28; at = 8; break;
    }
    for (i = 0; i < n; i++) {
        char *v = verts + i * size + at;
        float x = type == 0x183 ? ((float *)v)[0] * 32768.0f : ((short *)v)[0];
        float y = type == 0x183 ? ((float *)v)[1] * 32768.0f : ((short *)v)[1];
        float p[2];

        p[0] = view[0] * x + view[4] * y + view[12];
        p[1] = view[1] * x + view[5] * y + view[13];
        for (k = 0; k < 2; k++) {
            if (p[k] < drawn[k])
                drawn[k] = p[k];
            if (p[k] > drawn[k + 2])
                drawn[k + 2] = p[k];
        }
    }
    return list;
}
