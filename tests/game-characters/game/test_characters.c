/* Characters of the player in the game's own code. made.h is the file as the page makes it (../make.js): 47 "Kai", like 50, Obelisk Blue, with a picture;
   Monday to Saturday from 8:00 (slot 10) in room 9, every day from 12:00 (26) in room 5, from 18:00 (50) nowhere; from 1 June to 10 September, parts 1 and 2. 135 "Teo", like the teacher 41, not known from the start. */
#include "check.h"
#include "game.h"
#include "card_db.h"
#include "libstory.h"
#include "duel_setup.h"
#include "host_recipes.h"
#include "host_characters.h"
#include "host_styles.h"
#include "made.h"

int charmap_lookup(int ch, int *kind_out);
int charmap_lookup3(int ch);
unsigned short *chara_get_name(int i, int j);
int value_to_tier(int v);
DeckSlot *deck_slot_get(int i);
int st_pl_x14_get(void) { return 0; }      /* somebody goes around with the player: no way of his own to become the partner */
int st_chr_deck_find(int i);
void st_chr_update(int i, int mode);
int st_msg_load_all(void);
int st_id_to_chr(int id);
int st_id_to_rec(int id);
void scal_bind(ScalDate *date, int *state, unsigned int *flags);
int st_msg_open(int route);
void *tpt_draw_chr(void *list, unsigned short kind, int x, int y, int scale, void *face, void *body);

/* ---- the two files: that of the characters, and one recipe for 47 in June of the first part (0x163) and one for 135 (0x164) */
static unsigned char file[sizeof made], recipes[12 + 2 * 330], *now;
static int size, at;
char *getenv(const char *name) { return name[9] == 'C' ? "c" : name[9] == 'R' ? "r" : 0; }
int open(const char *path, int mode, ...) { (void)mode; at = 0; now = path[0] == 'c' ? file : recipes; size = path[0] == 'c' ? (int)sizeof made : (int)sizeof recipes; return 3; }
int read(int fd, void *out, unsigned long n) { int i; (void)fd; for (i = 0; i < (int)n && at < size; i++) ((unsigned char *)out)[i] = now[at++]; return i; }
int close(int fd) { return fd; }
int memcmp(const void *a, const void *b, unsigned long n) { const unsigned char *x = a, *y = b; for (; n; n--, x++, y++) if (*x != *y) return *x - *y; return 0; }
static void deck_of(int k, int who, int month)
{
    unsigned char *r = recipes + 12 + k * 330;
    int i;

    r[0] = 0x63 + k; r[1] = 1; r[2] = who; r[3] = 1; r[4] = r[6] = month; r[5] = 1; r[7] = 30; r[10] = 40; r[14] = 'D';
    for (i = 0; i < 40; i++) { r[78 + 2 * i] = (4100 + i % 20) & 0xFF; r[79 + 2 * i] = (4100 + i % 20) >> 8; }
}

static CardProp prop[3000];
static unsigned short int_id[3000];
static struct CardDb db;
extern struct CardDb *card_db_ptr;
int host_card_number(int slot) { (void)slot; return 0; }
int host_card_slot(int id) { (void)id; return -1; }
int host_card_copies(int id) { (void)id; return 3; }
int host_card_found(int id) { (void)id; return 0; }
void *host_card_text(int id) { (void)id; return 0; }
int host_in_family(int id, int n) { (void)id; (void)n; return 0; }
void host_cards_install(struct CardDb *d) { (void)d; }

extern int st_req[3];                              /* s_ev.c: the part of the story is the third */
#define part st_req[2]
void se_play_delta(int d) { (void)d; }
unsigned short *wcscpy(unsigned short *d, const unsigned short *s) { int i = -1; do { i++; d[i] = s[i]; } while (s[i]); return d; }
unsigned short *table_get_entry(void *t, int i) { static unsigned short name[2] = { 'G' }; (void)t; (void)i; return name; }
unsigned short *stext_get(int i) { static unsigned short name[2] = { '?' }; (void)i; return name; }
int sprintf(char *out, const char *format, ...)       /* "%03d" is all that is asked for here */
{
    __builtin_va_list more;
    int n, i;

    __builtin_va_start(more, format);
    n = __builtin_va_arg(more, int);
    __builtin_va_end(more);
    if (format[0] != '%') { for (i = 0; format[i]; i++) out[i] = format[i]; out[i] = 0; return i; }
    out[0] = '0' + n / 100; out[1] = '0' + n / 10 % 10; out[2] = '0' + n % 10; out[3] = 0;
    return 3;
}
char *strcpy(char *d, const char *s) { int i = -1; do { i++; d[i] = s[i]; } while (s[i]); return d; }
char *strcat(char *d, const char *s) { int i = 0; while (d[i]) i++; strcpy(d + i, s); return d; }

/* the pack of the story: the timetable that is asked for says whose it is */
static int asked[152];
static unsigned short sche[152][25 * 8], none[64], step[] = { 1, 1000, 0, 0 };
void *ehp_find(void *pack, const char *name, int *n)
{
    int who = (name[3] - '0') * 100 + (name[4] - '0') * 10 + name[5] - '0';

    (void)pack; (void)n;
    if (name[0] != 'S' || name[1] != 'c')
        return none;
    if (name[6] == 'S' && name[7] == 'c') { asked[who]++; return sche[who]; }
    return name[6] == 'S' ? step : none;
}
void *st_file_load(const char *path, int kind) { (void)path; (void)kind; return none; }
static int drawn_u, drawn_h, drawn_y; static void *shown;
void *gim_set_texture(void *list, void *gim) { shown = gim; return list; }
void *gim_set_texture_sub(void *list, void *gim, int a, int b, int c, int d) { (void)a; (void)b; (void)c; (void)d; shown = gim; return list; }
void *draw_set_offsets(void *list, int tw, int th, int w, int h) { (void)tw; (void)th; (void)w; drawn_h = h; return list; }
void *draw_sprite(void *list, int x, int y, int z, int u, int v, int a, int b) { (void)x; (void)z; (void)v; (void)a; (void)b; drawn_u = u; drawn_y = y; return list; }

/* ---- the talk: what is said and asked, in letters */
void st_event_start(int kind, int chr, int ev);
void vm_step(void);
static char heard[200];
static int reply;
static void hear(const unsigned short *t) { int n = 0; while (heard[n]) n++; heard[n++] = '['; while (*t && n < 190) { heard[n++] = *t == 0x300A ? '<' : *t == 0x300B ? '>' : (char)*t; t++; } heard[n++] = ']'; heard[n] = 0; }
void stalk_say(int id, int anim, int no_speaker, int pos, unsigned short *text) { (void)id; (void)anim; (void)no_speaker; (void)pos; hear(text); }
void stalk_show(unsigned short *text, int id) { (void)id; hear(text); }
int fld_cmd_start(int cmd, void *arg) { (void)cmd; (void)arg; return 1; }
int fld_cmd_poll(int cmd, void *res) { (void)cmd; *(int *)res = reply; return 1; }
unsigned int rand_next(void) { return (unsigned int)reply; }
void stext_split(unsigned short *text, unsigned short **lines, int *count) { (void)text; (void)lines; *count = 2; }
void *game_state2_get(void);
int st_pl_points_get(void) { return 0; }
static int sandwich, life, eaten;
int st_pl_x20_get(void) { return sandwich; }
int st_pl_x154_get(void) { return life; }
void st_pl_card_dec(int n) { eaten = n; }
int st_chr_affinity(int i);
void st_chr_affinity_set(int i, int v);
int st_chr_best(void);
static int gives(int n) { int before = st_chr_affinity(47); sandwich = n; eaten = 0; host_talk_begin(47, 2, 40000); return st_chr_affinity(47) - before; }
int st_sv_alt(void) { return 0; }
int st_free_state0(void) { return 0; }
int st_ev2_get_0(void) { return 0; }
static int rival = 45;
int st_duel_param0(void) { return rival; }
/* a script of the lender (his number in scripts is 49), as the real ones are: a phrase, another one, a question, its answers, the phrases for both, one after a
   condition that holds, and one of the game. The same for each event. */
#define EVENT(n) { n, 0, 0, 0, 0 }, { 0xC352, 49, 1, 0, 0 }, { 0xC352, 49, 1, 0, 1 }, { 0xC352, 49, 1, 0, 5 }, { 0xC35B, 0, 0, 0, 6 }, { 0xC35C, 1, 0, 0, 0 }, { 0xC352, 49, 1, 0, 2 }, \
    { 0xC35C, 2, 0, 0, 0 }, { 0xC352, 49, 1, 0, 3 }, { 0xC352, 49, 1, 0, 3 }, { 0xC35C, 11, 0, 0, 0 }, { 0xC374, 1, 4, 0, 0 }, { 0xC352, 49, 1, 0, 7 }, { 0xC358, 0, 0, 0, 4 }, { 0, 0, 0, 0, 0 }
static StoryCmd script[] = { EVENT(1), EVENT(2), EVENT(31000), EVENT(32000), EVENT(35000) };
static unsigned short letters[] = { 'a', 0, 'b', 0, 'y', 0, 'n', 0, 'g', 0, '?', 0, '1', '2', 0, 'm', 0 };
static int places_of[] = { 0, 2, 4, 6, 8, 10, 12, 15 };
static const char *talk_of(int chr, int kind, int ev, int answer, int result)
{
    int i;

    st_chr[chr].es = (unsigned short *)script; st_chr[chr].ei = places_of; st_chr[chr].el = letters;
    reply = answer; ((DuelResults *)game_state2_get())->result = result; heard[0] = 0;
    st_event_start(kind, chr, ev);
    for (i = 0; i < 40 && story_vm.script; i++) vm_step();
    return heard;
}
static int same(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static const char *talk(int chr, int kind, int answer, int result) { return talk_of(chr, kind, 32000, answer, result); }
static void know(int chr, int on) { st_chr_flags->named[chr / 32] = on ? 1u << chr % 32 : 0; }
/* what 49 says at this friendship, hour and month */
static const char *ami(int points, int slot, int month);

static ScalDate date;
static int state_now[4];
static unsigned int flags_now[16];
static StoryChrSave saved[150];
static StoryChrFlags seen;
enum { KAI = 45, LIKE = 48 };                         /* 47 and 50 as the story counts them */
static StoryChrSave *at_hour(int day, int slot) { date.day = day; date.slot = slot; st_chr_update(KAI, 0); return &saved[KAI]; }

static const char *ami(int points, int slot, int month) { st_chr_affinity_set(47, points); date.month = month; date.slot = slot; know(47, 1); st_chr_update(47, 0); return talk(47, 0, 0, 0); }

void suite(void)
{
    static int slot;
    StoryChrSave *s;
    HostPlace p;
    static const HostWhen when = { 1, 2, 3, 10, 0, 0 };
    int kind = 0, i, sunday, monday;

    for (i = 0; i < (int)sizeof made; i++) file[i] = made[i];
    file[12 + 3 * 660] = 50;                          /* the fourth one wants a number of the game */
    recipes[0] = 'T'; recipes[1] = 'F'; recipes[2] = 'R'; recipes[3] = 'C'; recipes[4] = 1; recipes[8] = 2;
    deck_of(0, 47, 2); deck_of(1, 135, 2);
    for (i = 0; i < 3000; i++) { int_id[i] = i; prop[i].in_game = 1; prop[i].attribute = 1; }
    card_db_ptr = &db; db.prop = prop; db.int_id = int_id; db.sort = int_id;
    st_chr_save = saved; st_chr_flags = &seen; story_vm_slot = &slot;
    scal_bind(&date, state_now, flags_now);

    part = 1;
    test_case("who he is: a name and a rank of his own, the model and the voice of the other");
    EQUAL(charmap_lookup(47, &kind), charmap_lookup(50, 0)); EQUAL(kind, 3); EQUAL(charmap_lookup3(47), charmap_lookup3(50));
    EQUAL(charmap_lookup(135, &kind), 1000); EQUAL(kind, 6);
    CHECK(chara_get_name(0, 47)[0] == 'K' && chara_get_name(0, 47)[3] == 0 && chara_get_name(0, 135)[0] == 'T');
    EQUAL(value_to_tier(47), 3);
    test_case("the others are as they were");
    charmap_lookup(48, &kind); EQUAL(kind, 0); charmap_lookup(50, &kind); EQUAL(kind, 1);
    CHECK(chara_get_name(0, 50)[0] == 'G' && !host_character(50) && !host_character(48) && host_character_base(9) == 9 && !host_character_place(50, &when, &p));

    test_case("his picture");
    tpt_draw_chr(none, 47, 10, 50, 100, none, none);
    CHECK(shown == host_character_portrait(47) && shown != 0 && drawn_h == 64 && drawn_y == 71 && drawn_u == 0);       /* his face fills the 64 x 64 that this screen shows */
    tpt_draw_chr(none, 135, 10, 50, 100, none, step);
    CHECK(shown == step && host_character_portrait(135) == 0);

    test_case("the tables of the other");
    for (i = 0; i < 152; i++) { sche[i][0] = 0; sche[i][1] = 1; sche[i][2] = 77; sche[i][8] = i; sche[i][25 + 1] = 0; }
    /* the lender: at school until slot 30, then nowhere and without a word */
    sche[LIKE + 1][25] = 0; sche[LIKE + 1][25 + 1] = 30; sche[LIKE + 1][25 + 2] = 0; sche[LIKE + 1][25 + 8] = 0; sche[LIKE + 1][50 + 1] = 0;
    st_msg_open(1);
    CHECK(st_msg_load_all());
    EQUAL(asked[LIKE + 1], 3); EQUAL(asked[KAI + 1], 0); EQUAL(asked[KAI], 1);

    test_case("where he is at each hour");
    date.month = 2;
    for (i = 1, sunday = monday = 0; i < 15; i++) { date.day = i; if (sdate_weekday_flag(0)) sunday = i; else monday = i; }
    CHECK(sunday && monday);
    s = at_hour(monday, 9); EQUAL(s->look, 0);
    s = at_hour(monday, 10); CHECK(s->look == 9 && s->x0c == 12 && s->x10 == 7 && s->attr == 3 && s->x16 == 2);
    s = at_hour(monday, 25); EQUAL(s->look, 9);
    s = at_hour(monday, 26); CHECK(s->look == 5 && s->x0c == 4 && s->x10 == 30 && s->attr == 7 && s->x16 == 0);
    s = at_hour(monday, 50); EQUAL(s->look, 0);
    s = at_hour(sunday, 12); EQUAL(s->look, 0);
    s = at_hour(sunday, 27); EQUAL(s->look, 5);
    test_case("only in his days and his parts");
    date.month = 1; date.day = 31; s = at_hour(31, 27); EQUAL(s->look, 0);
    date.month = 2; s = at_hour(1, 27); EQUAL(s->look, 5);
    date.month = 5; s = at_hour(10, 27); EQUAL(s->look, 5);
    s = at_hour(11, 27); EQUAL(s->look, 0);
    date.month = 4; part = 2; s = at_hour(20, 27); EQUAL(s->look, 5);
    part = 3; s = at_hour(20, 27); EQUAL(s->look, 0);
    part = 1; date.month = 2;
    test_case("the other stays where he was");
    date.slot = 12; st_chr_update(LIKE, 0); EQUAL(saved[LIKE].look, 77);
    st_chr_update(KAI + 1, 0); EQUAL(saved[KAI + 1].look, 77);

    test_case("his words mean him, not the other");
    slot = KAI; story_vm.script = 0;
    EQUAL(st_id_to_chr(LIKE + 1), LIKE);
    story_vm.script = (void *)none;
    EQUAL(st_id_to_chr(LIKE + 1), KAI); EQUAL(st_id_to_rec(LIKE + 1), 47); EQUAL(st_id_to_chr(1), 0); EQUAL(st_id_to_rec(1), 2);
    slot = LIKE; EQUAL(st_id_to_chr(LIKE + 1), LIKE);
    story_vm.script = 0;

    test_case("what he says: by place, by moment, else the words he borrows; the questions stay");
    know(KAI, 1);
    at_hour(monday, 11);
    CHECK(same(talk(KAI, 0, 0, 0), "[In class][?][m][g]"));
    at_hour(monday, 30); CHECK(same(talk(KAI, 0, 0, 0), "[Anywhere][?][m][g]"));
    CHECK(same(talk(KAI, 0, 1, 0), "[Anywhere][?][Partners?][m][g]"));
    CHECK(same(talk(KAI, 3, 0, 0), "[Duel?][?][Go][m][g]"));
    CHECK(same(talk(KAI, 3, 1, 0), "[Duel?][?][n][n][m][g]"));     /* no phrase of his for a refusal */
    CHECK(same(talk(KAI, 1, 0, 0), "[a][b][?][y][m][g]"));
    CHECK(same(talk(KAI, 6, 0, 1), "[Argh][?][m][g]"));
    CHECK(same(talk_of(KAI, 6, 2, 0, 1), "[We are][?][m][g]"));
    CHECK(same(talk(KAI, 6, 0, 2), "[a][b][?][y][m][g]"));
    test_case("one of the phrases by chance");
    at_hour(monday, 11); reply = 1; { static const HostWhen w = { 1, 2, 3, 11, 0, 0 }; CHECK(host_character_says(47, 0, &w, 1)[0] == 'H' && host_character_says(47, 0, &w, 2)[0] == 'I'); }
    test_case("the first time");
    know(KAI, 0);
    CHECK(same(talk(KAI, 0, 0, 0), "[I am Kai][?][m][g]"));
    CHECK(same(talk(KAI, 3, 0, 0), "[I am Kai][?][Go][m][g]"));
    test_case("he talks and duels at every hour, also when the other one is nowhere");
    at_hour(monday, 11); at_hour(monday, 40);
    CHECK(saved[KAI].pick_a[0] == 1 && saved[KAI].x38 == 31000 && saved[KAI].x30 == 35000 && saved[KAI].x32 == 40000);
    part = 2; at_hour(monday, 40); EQUAL(saved[KAI].x32, 49999); part = 1;
    test_case("the other one still says his own");
    saved[LIKE].x38 = 31000;
    CHECK(same(talk(LIKE, 3, 0, 0), "[a][b][?][y][m][g]"));
    test_case("the recipe he gives is his own");
    story_vm.script = script; host_talk_begin(KAI, 6, 32000);
    EQUAL(host_talk_recipe(250), 0x163);
    host_talk_begin(LIKE, 6, 32000); EQUAL(host_talk_recipe(250), 250);
    story_vm.script = 0;

    st_chr_update(47, 0); EQUAL(saved[47].x32, 35000);
    test_case("page 1: a figure, a text, no borrowed page");
    CHECK(host_character_figure(49) != 0 && host_character_figure(47) == 0 && host_character_profile(49)[0] == 'W' && host_character_profile(47) == 0 && value_to_tier(49) == 1);
    test_case("what he says: the line of the timetable, the place, the friendship, the days, the rest");
    part = 1; date.day = 3;
    CHECK(same(ami(0, 30, 2), "[Stranger][?][m][g]"));
    CHECK(same(ami(2999, 30, 2), "[Stranger][?][m][g]"));
    CHECK(same(ami(3000, 30, 2), "[Friend][?][m][g]"));
    CHECK(same(ami(8000, 30, 2), "[Friend][?][m][g]"));
    CHECK(same(ami(8000, 30, 3), "[Late][?][m][g]"));
    CHECK(same(ami(8000, 12, 2), "[Eat][?][m][g]"));
    CHECK(same(ami(0, 12, 2), "[Room][?][m][g]"));
    CHECK(same(ami(8000, 55, 3), "[Line][?][m][g]"));
    { HostLook look; host_style_give(52); CHECK(same(ami(8000, 12, 2), "[Eat][?][m][g]"));      /* his, and not worn */
      host_look_with(&look, 52); host_look_set(&look); CHECK(same(ami(8000, 12, 2), "[Yellow][?][m][g]")); look.clothes = 51; host_look_set(&look); }
    { static const HostWhen two = { 2, 4, 3, 30, 0, 0 }; CHECK(host_character_says(49, 0, &two, 0)[0] == 'T'); }
    test_case("a sandwich: as many points as he likes it, and it is gone");
    saved[47].level = 1;                              /* the other one could not go above 1000 here */
    st_chr_affinity_set(47, 2000);
    EQUAL(gives(10), 500); EQUAL(eaten, 10); EQUAL(gives(1), 100); EQUAL(gives(21), -500); EQUAL(gives(50), 1000);
    st_chr_affinity_set(47, 7900); EQUAL(gives(50), 100); st_chr_affinity_set(47, 100); EQUAL(gives(21), -100);
    EQUAL(gives(0), 0); EQUAL(eaten, 0);
    know(47, 1); sandwich = 10; CHECK(same(talk(47, 2, 0, 0), "[Steak!][?][m][g]"));
    sandwich = 21; CHECK(talk(47, 2, 0, 0)[1] == 'U');            /* one that the author left empty has an answer too */
    test_case("only in the first part, and only on page 1");
    part = 2; EQUAL(gives(10), 0); EQUAL(eaten, 0); part = 1;
    sandwich = 10; host_talk_begin(KAI, 2, 40000); EQUAL(eaten, 0); EQUAL(st_chr_affinity(KAI), 0);
    test_case("a duel");
    rival = 47; st_chr_affinity_set(47, 0); life = 8000; CHECK(same(talk(47, 6, 0, 1), "[Rematch][?][m][g]")); EQUAL(st_chr_affinity(47), 300);
    life = 4000; talk(47, 6, 0, 1); EQUAL(st_chr_affinity(47), 450); life = 100; talk(47, 6, 0, 1); EQUAL(st_chr_affinity(47), 500);
    talk(47, 6, 0, 2); EQUAL(st_chr_affinity(47), 505); talk(47, 6, 0, 3); EQUAL(st_chr_affinity(47), 505);
    talk(47, 0, 0, 1); EQUAL(st_chr_affinity(47), 505);
    test_case("the best friend of the story's scenes stays one of the game");
    rival = 45; EQUAL(st_chr_best(), 0); st_chr_affinity_set(47, 0);

    test_case("one of the game that the player has changed is still one of the game");
    CHECK(!host_character(11) && host_character_changed(11) && host_character_base(11) == 11 && host_character_page(11) == 0 && host_character_rank(11) == 0 && value_to_tier(11) == 2 && !host_character_open(11));
    CHECK(!host_character_changed(47) && !host_character_changed(12) && !host_character_friend(11) && host_character_likes(11, 10) == 0);
    CHECK(chara_get_name(0, 11)[0] == 'L' && host_character_profile(11)[0] == 'N' && host_character_portrait(11) != 0 && host_character_figure(11) != 0);
    CHECK(host_character_changed(51) && host_character_name(51) == 0 && chara_get_name(0, 51)[0] == 'G' && host_character_portrait(51) == 0);
    test_case("his places, but not in a scene of the story");
    {
        enum { ELEVEN = 9 };                          /* 11 as the story counts */
        unsigned short *r = sche[ELEVEN + 1];
        r[8] = 1; r[20] = 7;
        r[25] = 0; r[26] = 20; r[27] = 78; r[33] = 60;             /* from slot 20 a scene, from 30 nowhere, from 40 at school */
        r[50] = 0; r[51] = 30; r[52] = 0; r[58] = 49999;
        r[75] = 0; r[76] = 40; r[77] = 79; r[83] = 2; r[101] = 0;
        date.month = 2; date.day = 3; saved[ELEVEN].look_id = 0;
        date.slot = 9; st_chr_update(ELEVEN, 1); EQUAL(saved[ELEVEN].look, 77);          /* his own table has no hour yet */
        date.slot = 12; st_chr_update(ELEVEN, 1); s = &saved[ELEVEN];
        CHECK(s->look == 6 && s->x0c == 3 && s->x10 == 4 && s->attr == 3 /* 2 has no picture */ && s->x16 == 1 && s->pick_a[0] == 1 && s->x30 == 7);      /* what he answers stays */
        date.slot = 25; st_chr_update(ELEVEN, 1); CHECK(s->look == 78 && s->pick_a[0] == 60);
        date.slot = 35; st_chr_update(ELEVEN, 1); CHECK(s->look == 6 && s->pick_a[0] == 1 && s->x38 == 31000);
        part = 2; st_chr_update(ELEVEN, 1); EQUAL(s->look, 0); part = 1;                 /* the second part has no talk of his */
        date.slot = 45; st_chr_update(ELEVEN, 1); CHECK(s->look == 6 && s->pick_a[0] == 2);
        date.slot = 60; st_chr_update(ELEVEN, 1); EQUAL(s->look, 79);
        date.month = 7; date.slot = 45; st_chr_update(ELEVEN, 1); EQUAL(s->look, 79); date.month = 2;
    }
    test_case("his phrases on ordinary days only");
    {
        enum { FIFTYONE = 49 };                       /* number 51: 49 is what the scripts call the one before him, so a script of his own */
        int i;
        for (i = 0; i < (int)(sizeof script / sizeof *script); i++) if (script[i].op == 0xC352) script[i].a = 50;
        saved[FIFTYONE].pick_a[0] = 1;
        know(FIFTYONE, 1);
        CHECK(host_character_says(51, 0, &when, 0)[0] == 'H' && host_character_said_face() == 0);
        CHECK(host_character_says(11, 0, &when, 0)[0] == 'M' && host_character_said_face() == 4);      /* {sad} */
        story_vm.script = script + 1; story_vm.pc = 1;
        host_talk_begin(FIFTYONE, 0, 1); CHECK(host_talk_words(51) != 0);
        host_talk_begin(FIFTYONE, 0, 60); CHECK(host_talk_words(51) == 0);
        host_talk_begin(9, 6, 32000); ((DuelResults *)game_state2_get())->result = 1; CHECK(host_talk_words(11) != 0);
        host_talk_begin(9, 6, 32017); CHECK(host_talk_words(11) == 0);
        host_talk_begin(9, 3, 31000); know(9, 1); CHECK(host_talk_words(11) != 0);
        host_talk_begin(9, 2, 40000); CHECK(host_talk_words(11) == 0);
        story_vm.script = 0;
    }

    test_case("his deck, on its days and on the others");
    date.month = 2; date.day = 3; EQUAL(st_chr_deck_find(KAI), 0x163);
    date.month = 5; EQUAL(st_chr_deck_find(KAI), 0x163); EQUAL(st_chr_deck_find(LIKE), 0);
    test_case("in Free Duel from the start with a deck, but for one who is to be met first");
    EQUAL(deck_slot_get(47)->count, 0);
    host_recipes_unlock();
    CHECK(deck_slot_get(47)->count == 1 && deck_slot_get(47)->cards[0] == 0x163 && deck_slot_get(47)->level == 2);
    CHECK(deck_slot_get(135)->count == 0 && deck_slot_get(135)->level == 0);
}
