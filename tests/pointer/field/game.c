/* The game around a room. */
unsigned int pad[20];
extern int event_x, event_z, event_kind;
static int list[64];

unsigned int *pad_get(void) { return pad; }
int region_get(void) { return 1; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
int fld_bg_event(int bg, int x, int z) { (void)bg; return x == event_x && z == event_z ? event_kind : 0; }
void *fld_ctx_get(void) { static int ctx[64]; ctx[1] = 1; return ctx; }
void *fld_light_dir(void) { static float v[4]; return v; }
void *fld_gim_get(int i) { (void)i; return list; }

float fld_stick_axis(int v)
{
    int d = v > 0x80 ? v - 0x98 : v - 0x68;

    return (v > 0x80 ? d > 0 : d < 0) ? d / 103.0f : 0.0f;
}

float fld_vec3_len(float *v) { return __builtin_sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
float fabsf_vfpu(float x) { return x < 0.0f ? -x : x; }
float sqrtf_vfpu(float x) { return __builtin_sqrtf(x); }

/* good for the angles of the field, up to 90 degrees */
float sinf(float x)
{
    float q = x * x;

    return x * (1.0f - q / 6.0f * (1.0f - q / 20.0f * (1.0f - q / 42.0f * (1.0f - q / 72.0f))));
}

float cosf(float x)
{
    float q = x * x;

    return 1.0f - q / 2.0f * (1.0f - q / 12.0f * (1.0f - q / 30.0f * (1.0f - q / 56.0f * (1.0f - q / 90.0f))));
}
int fld_item_take_a() { return 0; }
int fld_item_take_b() { return 0; }
int fld_story_flag() { return 0; }
int fpt_update() { return 0; }
int fld_hud_box_close() { return 0; }
int fld_hud_update() { return 0; }
int fget_update() { return 0; }
int fget_done() { return 0; }
int fpt_ready() { return 0; }
int fld_sctab_open() { return 0; }
int fld_chr_kind(int id) { return id == 0x3A ? 2 : id >= 100 && id < 450; }       /* as in f_chrdraw.c */
int fld_load_chr() { return 0; }
int fld_sctab_state() { return 0; }
int charmap_lookup() { return 0; }
int fld_hud_box_open() { return 0; }
int fld_fx_attach() { return 0; }
int fld_fx_kind() { return 0; }
