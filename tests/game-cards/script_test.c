/* The examples of the Lua reference (duel/lua/api/lua_api.json) in the Lua of the game, platform/pc/card_script.c: for each one what the game
   understood, or why it cannot run it, and what its functions answer in a small made-up duel. Built by script_test.py, also with emcc.
   usage: script_test KIND FILE...      KIND: 0 monster, 3 Spell, 4 Trap for the files that follow it */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host_script.h"

int card_is_monster(int id) { return 1; }
unsigned int card_get_atk(int id) { return 1000; }
unsigned int card_get_def(int id) { return 1000; }
unsigned int card_get_kind(int id) { return 1; }
unsigned int card_get_level(int id) { return 4; }
unsigned int card_get_type(int id) { return 1; }

static int find(int uid, HostPlace *out, int stats)
{
    HostPlace at = { 4000 + uid, uid >> 3 & 1, uid & 3, 1, 0, 1000, 1000 };

    *out = at;
    return 1;
}
static int zone(unsigned int p, int zones, unsigned short *uids, int room)
{
    if (uids != NULL && room > 1) { uids[0] = p << 3 | 1; uids[1] = p << 3 | 2; }
    return 2;
}
static int fits(unsigned int p, int self, int uid, const unsigned char *filter, int printed) { return 1; }

static unsigned char *blob(const char *path, int kind)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b = calloc(1, 1 << 16);
    const char *name = strrchr(path, '/');
    int n = fread(b + 72, 1, (1 << 16) - 73, f);

    fclose(f);
    b[0] = HOST_WHEN_SCRIPT; b[1] = kind; b[4] = n; b[5] = n >> 8;
    strncpy((char *)b + 8, name != NULL ? name + 1 : path, 63);
    return b;
}

int main(int argc, char **argv)
{
    static const HostWorld world = { find, zone, fits, { 8000, 7000 }, 1, 0 };
    int i, kind = 0, wrong = 0;

    for (i = 1; i < argc; i++) {
        HostScriptCall call = { &world, 0, 1, 0, 0, 1, 1, { 9 }, { 2 } };
        HostScriptOp ops[HOST_SCRIPT_OPS];
        const unsigned char *g;
        int n;

        if (argv[i][1] == 0) { kind = argv[i][0] - '0'; continue; }
        g = host_script_load(0, 0, blob(argv[i], kind), 1);
        fflush(stderr);
        if (g == NULL) { printf("refused %s\n", argv[i]); fflush(stdout); continue; }
        call.event = strstr(argv[i], "noevent") ? 0 : 10; call.event_side = 1;
        n = host_script_condition(g, &call);
        if (g[0] == 0) { printf("%s nothing\n", argv[i]); wrong = 1; continue; }
        printf("loaded %s when=%d steps=%d condition=%d", argv[i], g[0], g[2], n);
        n = 0;
        if (g[64] == HOST_VERB_SCRIPT) n = host_script_resolve(g, &call, ops);
        else { int atk = 0, def = 0; host_script_aura(g, &call, &atk, &def); printf(" aura=%d/%d", atk, def); }
        printf(" operations=%d\n", n);
        fflush(stdout);
        if (n < 0) wrong = 1;
    }
    return wrong;
}
