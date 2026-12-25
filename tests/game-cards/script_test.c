/* The examples of the Lua reference (duel/lua/api/lua_api.json) in the Lua of the game, platform/pc/card_script.c: for each one what the game
   understood, or why it cannot run it, and what its functions answer in a small made-up duel. Built by script_test.py, also with emcc.
   usage: script_test KIND FILE... | --programs FILE      KIND: 0 monster, 3 Spell, 4 Trap for the files that follow it */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host_script.h"
#include "host_cards.h"

int card_is_monster(int id) { return 1; }
int host_program_good(const unsigned char *g, int bytes, int spell) { return 1; }
static const unsigned short *texts[16];
static int n_texts;
unsigned int host_text_offset(const unsigned short *text)
{
    if (n_texts == 0 || texts[n_texts - 1] != text) texts[n_texts++ & 15] = text;
    return n_texts;
}

/* The sets of a case, those the page wrote. A set that is not among them has no number. */
static const unsigned char *known_sets;
int host_set_add(unsigned int mask)
{
    int i;

    for (i = 1; known_sets != NULL && i < 128; i++)
        if (mask != 0 && memcmp(known_sets + 4 * i, &mask, 4) == 0) return HOST_SET + i;
    return 0;
}
int host_list_add(const unsigned short *cards, int n)
{
    unsigned short list[HOST_LIST_CARDS] = { 0 };
    int i;

    memcpy(list, cards, 2 * n);
    for (i = 0; known_sets != NULL && i < 64; i++)
        if (memcmp(known_sets + 512 + 16 * i, list, 16) == 0) return HOST_LIST + i;
    return 0;
}

/* The Lua of the card editor means the program the page makes from the same choices (program_cases.js). */
static int programs(const char *path)
{
    FILE *f = fopen(path, "rb");
    static unsigned char *kept[100];              /* a program points into its script: until its place is used again */
    unsigned int n[4];
    int cases = 0, wrong = 0, i, k, slot;

    while (fread(&n[0], 4, 1, f) == 1) {
        unsigned char *b[4];
        const unsigned char *g;
        const unsigned short *text;

        for (k = 0; k < 4; k++) {
            if (k > 0) fread(&n[k], 4, 1, f);
            b[k] = calloc(1, n[k] + 1);
            fread(b[k], 1, n[k], f);
        }
        n_texts = 0;
        known_sets = b[3];
        slot = cases % 100;
        g = host_script_load(slot, 0, b[0], 1);
        for (i = 0; g != NULL && i < (int)n[1] && g[i] == b[1][i]; i++) {}
        text = (const unsigned short *)b[2];
        for (k = 0; k < n_texts; k++) {
            int same = 0;

            while (texts[k][same] != 0 && texts[k][same] == text[same]) same++;
            if (texts[k][same] != text[same]) { i = -1; break; }
            text += same + 1;
        }
        if (g == NULL || i < (int)n[1] || (const unsigned char *)text != b[2] + n[2]) {
            if (wrong++ < 5) printf("DIFFERENT case %d at byte %d: %d, not %d\n", cases, i, g != NULL && i >= 0 ? g[i] : -1, i >= 0 ? b[1][i] : -1);
        }
        cases++;
        known_sets = NULL;
        for (k = 1; k < 4; k++) free(b[k]);
        free(kept[slot]);
        kept[slot] = b[0];
    }
    fclose(f);
    printf("%d programs, %d different\n", cases, wrong);
    return wrong != 0 || cases == 0;
}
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

    if (argc == 3 && strcmp(argv[1], "--programs") == 0) return programs(argv[2]);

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
