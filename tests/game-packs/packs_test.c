/* Runs platform/pc/packs.c on files that test_game_packs.py writes. packs_test COMMAND: file in $TAGFORCE_PACKS, answers on stdout. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "host_cards.h"
#include "host_packs.h"

/* The cards of this program: numbers of the game that end in 9 are not on the disc, 4500 is a Token. $OWN: the slots of the player that
   are there, as "3,7"; slot n has the number 4019 + 10 n. */
static int own(int slot)
{
    const char *p = getenv("OWN");

    for (; p && *p; p = strchr(p, ',') ? strchr(p, ',') + 1 : 0)
        if (atoi(p) == slot)
            return 1;
    return 0;
}
int host_card_number(int slot) { return own(slot) ? 4019 + 10 * slot : 0; }
int card_get_flag31(int id) { return id % 10 != 9 || own((id - 4019) / 10); }
int card_id_remap(int id) { return id == 4867 ? 4837 : id == 4837 ? 4867 : id; }
int card_is_attribute9(int id) { return id == 4500; }
/* what lies after the file is a list of a good card, 0x1010 = 4112, so that reading past the end is noticed */
void *__libc_malloc(size_t n) { void *p = malloc(n); return p ? memset(p, 0x10, n) : 0; }
void __libc_free(void *p) { free(p); }

static unsigned int state = 1, asked;
static unsigned int rnd(void) { asked++; state = state * 1664525u + 1013904223u; return state >> 8; }
static int owns_even(unsigned short id, int skin) { (void)skin; return id % 2 == 0; }
static int owns_none(unsigned short id, int skin) { return id * skin * 0; }
static int owns_common(unsigned short id, int skin) { return id != 0 && skin == 0; }

static void text(unsigned short *t)
{
    putchar(' ');
    for (; *t; t++)
        printf("%04x", *t);
}

int main(int argc, char **argv)
{
    int n = host_packs(), i, k;
    unsigned short out[HOST_PACK_CARDS_MAX + 2];
    unsigned char skins[HOST_PACK_CARDS_MAX];

    if (argc > 1 && strcmp(argv[1], "again") == 0) {      /* a patch comes back while the program runs */
        printf("%d", n);
        setenv("OWN", argv[2], 1);
        printf(" %d", host_packs());
        setenv("OWN", "", 1);
        printf(" %d\n", host_packs());
        return 0;
    }
    if (argc > 2 && strcmp(argv[1], "open") == 0) {       /* open N: every pack N times */
        for (i = 0; i < n; i++)
            for (k = 0; k < atoi(argv[2]); k++) {
                int m, size;

                out[0] = out[HOST_PACK_CARDS_MAX + 1] = 0xBEEF;
                asked = 0;
                size = host_pack_open(i, out + 1, skins, rnd);
                if (out[0] != 0xBEEF || out[HOST_PACK_CARDS_MAX + 1] != 0xBEEF || asked > 2u * size)
                    return 3;
                for (m = 1; m <= size; m++)
                    printf("%d ", out[m]);
                printf("\n");
            }
        return 0;
    }
    if (argc > 2 && strcmp(argv[1], "skins") == 0) {      /* skins N: the first pack N times, card:rarity, and how complete it is with the Common ones alone */
        printf("%d\n", host_pack_complete(0, owns_common));
        for (k = 0; k < atoi(argv[2]); k++) {
            int m, size = host_pack_open(0, out, skins, rnd);

            for (m = 0; m < size; m++)
                printf("%d:%d ", out[m], skins[m]);
            printf("\n");
        }
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "instead") == 0) {    /* how many are on his page and the first of them, then those in the place of the game's */
        for (k = -1; k <= 48; k++) {
            i = k < 0 ? n > 0 ? 0 : -1 : host_pack_instead(k);
            if (k < 0)
                printf("%d ", n);
            else if (i < 0)
                continue;
            else
                printf("%d ", k);
            if (i < 0)
                putchar('-');
            else
                for (int m = 0; host_pack_name(i)[m] != 0; m++)
                    putchar(host_pack_name(i)[m]);
            putchar('\n');
        }
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "pictures") == 0) {   /* of every pack: width, height and first and last pixel of the four */
        for (i = 0; i < n; i++) {
            for (k = -1; k <= HOST_PACK_PICTURES; k++) {
                const unsigned short *g = host_pack_picture(i, k);

                if (g != 0 && ((size_t)g & 15) != 0)
                    return 5;
                if (g == 0)
                    printf("- ");
                else
                    printf("%dx%d:%04x:%04x ", g[0x24], g[0x25], g[0x40], g[0x40 + g[0x24] * g[0x25] - 1]);
            }
            putchar('\n');
        }
        return host_pack_picture(n, 0) != 0 || host_pack_picture(-1, 0) != 0;
    }
    printf("%d\n", n);
    for (i = 0; i < n; i++) {
        printf("%d %d %d %d %d", host_pack_price(i), host_pack_size(i), host_pack_look(i), host_pack_complete(i, owns_even), host_pack_complete(i, owns_none));
        text(host_pack_name(i));
        text(host_pack_message(i));
        putchar('\n');
        host_pack_open(i, out, skins, rnd);
    }
    if (host_pack_name(96) || host_pack_name(-1) || host_pack_message(96) || host_pack_price(96) || host_pack_size(-1) || host_pack_look(96)
        || host_pack_complete(96, owns_even) || host_pack_open(96, out, skins, rnd) || host_pack_open(-1, out, skins, rnd))
        return 4;
    return 0;
}
