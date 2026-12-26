/* ModuleMgrForUser on the host (port step 4b): every gmodule is already linked in, so loading one only records its
   name and gives it back the data of a fresh load (below); starting it calls its entry (module_start / module_entry,
   renamed <module>_<name> by tools/host_link.py and listed in host_mod_syms). Sony modules (USRDIR/module/*.prx:
   libfont, sceATRAC...) load and start as no-ops.

   On the PSP every load of a gmodule maps its .data and .bss anew, and the game relies on it: libfield keeps the
   PDA cover model in a global "loaded once" (field_pda_cover) that the next load must see as 0, or it points into
   a field heap that was rebuilt in between (the crash in fpda_cover_draw / fcal_free). So the initial .data of
   every gmodule is copied at start-up and put back, with .bss cleared, on each load (host_mod_data, modules.c). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void *__libc_malloc(unsigned int);   /* the game defines malloc */

typedef struct { const char *module, *name; void *addr; } HostModSym;
extern const HostModSym host_mod_syms[];
#ifdef __EMSCRIPTEN__
#define HOST_MOD_C 1   /* the wasm link also resets the globals of the src/*.c objects (tools/wasm_link.py cranges) */
typedef struct { const char *module; char *data, *data_end, *bss, *bss_end; char *cdata, *cdata_end, *cbss, *cbss_end; } HostModData;
#else
typedef struct { const char *module; char *data, *data_end, *bss, *bss_end; } HostModData;
#endif
extern const HostModData host_mod_data[];
static char *mod_init[64];    /* initial .data of host_mod_data[i] */
static char *mod_cinit[64];   /* initial C-defined .data of host_mod_data[i] (wasm: the src/*.c globals, host_mod_data cdata) */

__attribute__((constructor)) static void mod_snapshot(void)
{
    int i;

    for (i = 0; host_mod_data[i].module && i < 64; i++) {
        const HostModData *d = &host_mod_data[i];
        if (d->data && d->data_end > d->data && (mod_init[i] = __libc_malloc(d->data_end - d->data)))
            memcpy(mod_init[i], d->data, d->data_end - d->data);
#ifdef HOST_MOD_C
        if (d->cdata && d->cdata_end > d->cdata && (mod_cinit[i] = __libc_malloc(d->cdata_end - d->cdata)))
            memcpy(mod_cinit[i], d->cdata, d->cdata_end - d->cdata);
#endif
    }
}

static void mod_reset(const char *name)
{
    int i;

    for (i = 0; host_mod_data[i].module && i < 64; i++) {
        const HostModData *d = &host_mod_data[i];
        if (strcmp(d->module, name))
            continue;
        if (mod_init[i])
            memcpy(d->data, mod_init[i], d->data_end - d->data);
        if (d->bss && d->bss_end > d->bss)
            memset(d->bss, 0, d->bss_end - d->bss);
#ifdef HOST_MOD_C
        if (mod_cinit[i])
            memcpy(d->cdata, mod_cinit[i], d->cdata_end - d->cdata);
        if (d->cbss && d->cbss_end > d->cbss)
            memset(d->cbss, 0, d->cbss_end - d->cbss);
#endif
        return;
    }
}

#define NMOD 64
static char mods[NMOD][32];

int sceKernelLoadModule(const char *path, int flags, void *opt)
{
    const char *b = strrchr(path, '/');
    int i, n;

    if (getenv("TAGFORCE_TRACE_IO"))
        fprintf(stderr, "module: sceKernelLoadModule(%s)\n", path);

    b = b ? b + 1 : path;
    n = strlen(b);
    if (n > 4 && !strcmp(b + n - 4, ".prx"))
        n -= 4;
    for (i = 1; i < NMOD; i++) {
        if (!mods[i][0]) {
            memcpy(mods[i], b, n < 31 ? n : 31);
            mods[i][n < 31 ? n : 31] = 0;
            mod_reset(mods[i]);
            fprintf(stderr, "module: load %s = %d\n", path, i);
            return i;
        }
    }
    return 0x80020001;
}

int sceKernelStartModule(int uid, unsigned int args, void *argp, int *status, void *opt)
{
    const HostModSym *s;
    int r = 0;

    if (uid <= 0 || uid >= NMOD || !mods[uid][0])
        return 0x8002012E;
    for (s = host_mod_syms; s->module; s++) {
        if (!strcmp(s->module, mods[uid]) && (!strcmp(s->name, "module_start") || !strcmp(s->name, "module_entry"))) {
            fprintf(stderr, "module: start %s (%s)\n", mods[uid], s->name);
            r = ((int (*)(unsigned int, void *))s->addr)(args, argp);
            break;
        }
    }
    /* *status is not written: dmgr_load_draw passes locals of a frame that is gone when the ehfile thread starts the
       module (harmless dead stack on the PSP, a live frame of the scene thread here); nothing reads it */
    (void)status;
    (void)r;
    return uid;
}

int sceKernelStopModule(int uid, unsigned int args, void *argp, int *status, void *opt)
{
    if (status)
        *status = 0;
    return 0;
}

int sceKernelUnloadModule(int uid)
{
    if (uid > 0 && uid < NMOD) {
        fprintf(stderr, "module: unload %s\n", mods[uid]);
        mods[uid][0] = 0;
    }
    return 0;
}

/* ---- for include/host_think.h: the computer player copies the duel, tries a move and puts it back. What the duel is made of is the writable data of
   its module. A link that does not say where the data of the C files is (host_link.py) gives nothing: the computer then plays as it did. */
int host_duel_memory(int part, void **at, unsigned int *size)
{
#ifdef HOST_MOD_C
    int i;

    for (i = 0; host_mod_data[i].module; i++) {
        const HostModData *d = &host_mod_data[i];
        char *lo[4] = { d->data, d->bss, d->cdata, d->cbss }, *hi[4] = { d->data_end, d->bss_end, d->cdata_end, d->cbss_end };

        if (strcmp(d->module, "libduel_eng"))
            continue;
        if (d->cbss_end <= d->cbss || part < 0 || part > 3)
            return 0;
        *at = lo[part];
        *size = hi[part] > lo[part] ? hi[part] - lo[part] : 0;
        return 1;
    }
#else
    (void)part; (void)at; (void)size;
#endif
    return 0;
}

void *host_duel_copy(int part, unsigned int size)
{
    static void *room[4];
    static unsigned int room_size[4];

    if (size > room_size[part] || room[part] == 0) {
        room[part] = __libc_malloc(size + 1);
        room_size[part] = room[part] ? size : 0;
    }
    return room[part];
}

unsigned int host_duel_clock(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (unsigned int)t.tv_sec * 1000u + (unsigned int)(t.tv_nsec / 1000000);
}
