/* The big figure of a character of the player: in a talk (src/libfield/f_bustup.c) and on his page of the list of duelists (src/libcharalist). */
#include "check.h"
#include "game.h"
#include "libfield.h"
#include "host_characters.h"

enum { AMI = 49 };
static int picture[4], small[4], loads, pictures, at_x, at_y;
static unsigned int colour;
static void *shown;
static unsigned short profile[] = { 'H', 'i', 0 };
FieldBu field_bu;
int field_bu_xpos[3] = { -120, 0, 120 };
int fld_bu_index(int x) { (void)x; return 0; }
static FieldCtx ctx;
FieldCtx *fld_ctx_get(void) { return &ctx; }
void fld_load(int id, void (*cb)(int *, void *), void *arg, int flag) { (void)id; (void)cb; (void)arg; (void)flag; loads++; }

int host_character(int id) { return id == AMI; }
int host_character_base(int id) { return id; }
int host_character_page(int id) { return id == AMI; }
int host_character_rank(int id) { return id == AMI ? 2 : 0; }
static int angry[1];                                   /* his only expression: 3 */
void *host_look_face(int id, int face) { return id == AMI && face == 3 ? angry : 0; }
void *host_character_figure(int id) { return id == AMI ? picture : 0; }
void *host_character_portrait(int id) { return id == AMI ? small : 0; }
unsigned short *host_character_profile(int id) { return id == AMI ? profile : 0; }
void *gim_set_texture(void *list, void *gim) { shown = gim; return list; }
void *dl_ambient_color(void *list, unsigned int c) { colour = c; return list; }
void *draw_sprite(void *list, int x, int y, int z, int u, int v, int a, int b) { (void)z; (void)u; (void)v; (void)a; (void)b; if (shown == picture) { pictures++; at_x = x; at_y = y; } return list; }

void fld_bu_init(void);
void fld_bu_update(void);
void fld_bu_draw(void);
void fld_bu_cmd_open(FieldList *l);
int fld_bu_open_done(void);
void fld_bu_cmd_anim(FieldList *l);
void fld_bu_cmd_close(FieldList *l);
int fld_bu_close_done(void);
void list_suite(void);                                 /* list_test.c */
void shown_now(int *n, int *x, int *y) { *n = pictures; *x = at_x; *y = at_y; pictures = 0; }

void suite(void)
{
    static FieldBuOpen who[1];
    static FieldBuAnim face[1];
    static int slot[1];
    FieldList list;
    int i;

    test_case("he comes in with nothing to read, and fades in on the lower edge");
    fld_bu_init();
    ctx.speaker = -1;
    who[0].index = 2; who[0].chara = HOST_FIGURE + AMI; who[0].anim = 1;
    list.n = 1; list.items = who;
    fld_bu_cmd_open(&list);
    EQUAL(loads, 0);
    fld_bu_update(); fld_bu_draw();
    EQUAL(pictures, 1); EQUAL(at_x, 232); EQUAL(at_y, 16); EQUAL(colour, 0x11FFFFFF);
    for (i = 0; i < 20; i++) fld_bu_update();
    CHECK(fld_bu_open_done());
    pictures = 0; ctx.speaker = 2; fld_bu_update(); fld_bu_draw(); EQUAL(pictures, 1); EQUAL(colour, 0xFFFFFFFF);
    test_case("another face: his own picture for it, or the figure when there is none");
    face[0].index = 2; face[0].anim = 3; list.items = face;
    fld_bu_cmd_anim(&list); fld_bu_update(); pictures = 0; fld_bu_draw(); CHECK(shown == angry && pictures == 0);
    face[0].anim = 4; fld_bu_cmd_anim(&list); fld_bu_update(); fld_bu_draw(); CHECK(pictures == 1);
    test_case("he goes out");
    slot[0] = 2; list.items = slot;
    fld_bu_cmd_close(&list);
    for (i = 0; i < 20; i++) fld_bu_update();
    CHECK(fld_bu_close_done());
    pictures = 0; fld_bu_draw(); EQUAL(pictures, 0);
    test_case("those of the game are still read");
    who[0].chara = 3; list.items = who; fld_bu_cmd_open(&list); EQUAL(loads, 1);
    list_suite();
}
