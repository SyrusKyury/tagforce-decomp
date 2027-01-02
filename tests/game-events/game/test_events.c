/* Events of the player in the game's own code. made.h: the events and a character, as the page makes them (../make.js).
   Number 0 begins by itself from 15 to 20 June before noon on weekdays, 1 when Jaden is spoken to in room 9 after a won 0, 2 on 21 June after its second answer, 3 without it. */
#include "check.h"
#include "game.h"
#include "card_db.h"
#include "libstory.h"
#include "duel_setup.h"
#include "host_recipes.h"
#include "host_events.h"
#include "host_styles.h"
#include "host_characters.h"
#include "host_stage.h"
#include "made.h"

static unsigned char files[3][(sizeof made > sizeof people ? sizeof made : sizeof people) + 1];
static int sizes[3] = { sizeof made, 12 + 2 * 330, sizeof people }, now, at;
char *getenv(const char *name) { return name[9] == 'E' ? "0" : name[9] == 'R' ? "1" : name[9] == 'C' && name[10] == 'H' ? "2" : 0; }
int open(const char *path, int mode, ...) { (void)mode; at = 0; now = path[0] - '0'; return 3; }
int read(int fd, void *out, unsigned long n) { int i; (void)fd; for (i = 0; i < (int)n && at < sizes[now]; i++) ((unsigned char *)out)[i] = files[now][at++]; return i; }
int close(int fd) { return fd; }
int memcmp(const void *a, const void *b, unsigned long n) { const unsigned char *x = a, *y = b; for (; n; n--, x++, y++) if (*x != *y) return *x - *y; return 0; }

static CardProp prop[3000];
static unsigned short int_id[3000];
static struct CardDb db;
extern struct CardDb *card_db_ptr;
static int mine = 6990;
int host_card_number(int slot) { return slot == 3 ? mine : 0; }
int host_card_slot(int id) { (void)id; return -1; }
int host_card_copies(int id) { (void)id; return 3; }
int host_card_found(int id) { (void)id; return 0; }
void *host_card_text(int id) { (void)id; return 0; }
int host_in_family(int id, int n) { (void)id; (void)n; return 0; }
void host_cards_install(struct CardDb *d) { (void)d; }

extern int st_req[3];
#define part st_req[2]
unsigned short *wcscpy(unsigned short *d, const unsigned short *s) { int i = -1; do { i++; d[i] = s[i]; } while (s[i]); return d; }
unsigned short *table_get_entry(void *t, int i) { static unsigned short name[2] = { 'G' }; (void)t; (void)i; return name; }
unsigned short *stext_get(int i) { static unsigned short name[2] = { '?' }; (void)i; return name; }
int sprintf(char *out, const char *format, ...) { (void)format; out[0] = 0; return 0; }
char *strcpy(char *d, const char *s) { int i = -1; do { i++; d[i] = s[i]; } while (s[i]); return d; }
char *strcat(char *d, const char *s) { int i = 0; while (d[i]) i++; strcpy(d + i, s); return d; }

/* ---- what happens on the screen, in letters */
static char heard[300];
static int reply;
static void letter(int c) { int n = 0; while (heard[n]) n++; heard[n] = (char)c; }
static void number(int v) { if (v < 0) { letter('-'); v = -v; } if (v >= 10) number(v / 10); letter('0' + v % 10); }
static void hear(const unsigned short *t) { letter('['); while (*t) { letter(*t == 0x300A ? '<' : *t == 0x300B ? '>' : *t); t++; } letter(']'); }
void stalk_say(int id, int anim, int no_speaker, int pos, unsigned short *text) { (void)no_speaker; number(id); letter(pos == 0xC351 ? 'l' : 'r'); number(anim); hear(text); }
void stalk_show(unsigned short *text, int id) { (void)id; hear(text); }
int stalk_msg_close(void) { letter('x'); return 0; }
int st_id_to_deck(int id); int st_chr_place(int i); int st_chr_look(int i); int st_chr_x(int i); int st_chr_y(int i); int st_chr_dir(int i);
static int asked;
/* people on the map: L looks for him, 8 he is loaded, M he belongs to the scene, P place, W walk, T turn, G gone, w wait; S the picture shakes */
static int there;
static int medals, partner = -1, copies, luck;
int st_pl_points_get(void) { return medals; }
int st_pl_x14_get(void) { return partner; }
void st_pl_x14_set(int v) { partner = v; }
static int bag[51]; int *st_pl_cards_get(void) { return bag; } void st_pl_card_dec(int n) { letter('s'); number(n); bag[n]--; }
int inv_get_count(unsigned short id) { return id == 4100 ? copies : 0; }
unsigned int rand_next(void) { return (unsigned int)luck; }
int host_wait_frames(int n) { return n; }
static void stage(HostStage *s) { letter("LMPWTGwp"[s->what]); number(s->who); if (s->what >= HOST_STAGE_PLACE && s->what <= HOST_STAGE_TURN) { letter(','); number(s->x); letter(','); number(s->z); letter(','); number(s->dir); if (s->run) letter('!'); } letter(' '); s->there = s->who == HOST_STAGE_PLAYER ? 1 : there; }
int fld_cmd_start(int cmd, void *arg) { if (cmd == HOST_STAGE_COMMAND) stage(arg); if (cmd == 0xB) { letter('J'); number(*(int *)arg); } if (cmd == 8) { int *e = *(int **)arg; letter('8'); number(e[0]); letter(','); number(e[3]); letter(','); number(e[4]); letter(','); number(e[10]); letter(' '); there = 1; } if (cmd == 0x16) { letter('S'); number(*(int *)arg); letter(' '); } if (cmd == 0x19) { letter('c'); number(*(int *)arg); } if (cmd == 0x1A) { letter('$'); number(*(int *)arg); } if (cmd == 0x14) asked++; return 1; }
int fld_cmd_poll(int cmd, void *res) { if (cmd == 0x14) *(int *)res = asked == 1 ? reply % 10 : reply / 10; return 1; }
void stext_split(unsigned short *text, unsigned short **lines, int *count) { (void)lines; hear(text); *count = 2; }
void inv_adjust_count(unsigned short id, int dir) { letter(dir ? '+' : '-'); number(id); }
void *game_state2_get(void);
int st_sv_alt(void) { return 0; }
static int off;
int st_free_state0(void) { return off; }
int st_ev2_get_0(void) { return 0; }
static int room = 5;
static float at_x, at_z;
void st_pl_pos_set(float x, float z, int dir) { at_x = x; at_z = z; (void)dir; }
/* m the music */
void host_event_music(int what, int track) { letter('m'); number(what * 100 + track); }
int host_scene_room(const StoryCmd *script, int pc) { letter('R'); number(script[pc].a); return pc; }
static int dressed; void fld_player_dress(void) { dressed++; }
static StoryPlayer me; StoryPlayer *st_pl = &me;
int st_chr_model(int i) { return i; }
int st_pl_room_get(void) { return room; }
int st_chr_affinity(int i);
void st_chr_affinity_set(int i, int v);

void stt_set_c();
int host_event_walk(void); int host_event_clock(int kind, int *arg); int host_event_bg(int n); int host_event_stops(void); int host_people_bg(int n, int *item); int st_room_to_bg(int room);
void money_add(int delta);
int sysstate_get_u32_54(int i);
void st_event_start(int kind, int chr, int ev);
void vm_step(void);
int st_duel_pending(void);
void st_duel_clear(void);
int st_duel_param0(void); int st_duel_param2(void); int st_duel_param3(void); int st_duel_param4(void);
void scal_bind(ScalDate *date, int *state, unsigned int *flags);
extern int *st_duel_params;
extern struct { char before[0x120]; PlayerSlot slot[4]; } st_duel;

static ScalDate date;
static int state_now[4];
static unsigned int flags_now[16];
static StoryChrSave saved[150];
static StoryChrFlags seen;
static unsigned short sche[25 * 8], none[64], step[] = { 1, 1000, 9, 8000, 0, 0 };
static StoryCmd plain[] = { { 1, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 } };
static int same(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static void run(void) { int i; for (i = 0; i < 90 && story_vm.script; i++) vm_step(); }
static const char *walk(int month, int day, int slot, int answers)
{
    int i;

    for (i = 0; i < (int)sizeof heard; i++) heard[i] = 0;
    date.month = month; date.day = day; date.slot = slot; reply = answers; asked = 0;
    if (!host_event_walk())
        return "nothing";
    run();
    return heard;
}
static const char *back(int kept, int result)
{
    int i;

    for (i = 0; i < (int)sizeof heard; i++) heard[i] = 0;
    ((DuelResults *)game_state2_get())->result = result;
    st_duel_clear();
    st_event_start(6, -1, kept);
    run();
    return heard;
}
static const char *talk(int chr)
{
    int i;

    for (i = 0; i < (int)sizeof heard; i++) heard[i] = 0;
    st_chr[chr].es = (unsigned short *)plain;
    st_event_start(0, chr, -1);
    run();
    return heard;
}
#define SEEN(n) saved[n].pad8d[0]

void suite(void)
{
    static int slot, params[8];
    int i, k, won, lost;

    for (i = 0; i < (int)sizeof made; i++) files[0][i] = made[i];
    for (i = 0; i < (int)sizeof people; i++) files[2][i] = people[i];
    { unsigned char *r = files[1]; r[0] = 'T'; r[1] = 'F'; r[2] = 'R'; r[3] = 'C'; r[4] = 1; r[8] = 2;
      for (k = 0, r += 12; k < 2; k++, r += 330) {        /* 0x163 on every day of the first part, 0x164 in no part: only for events */
          r[0] = 0x63 + k; r[1] = 1; r[2] = 47; r[3] = k == 0; r[4] = 1; r[5] = 1; r[6] = 8; r[7] = 31; r[10] = 40; r[14] = 'D';
          for (i = 0; i < 40; i++) { r[78 + 2 * i] = (4100 + i % 20) & 0xFF; r[79 + 2 * i] = (4100 + i % 20) >> 8; } } }
    for (i = 0; i < 3000; i++) { int_id[i] = i; prop[i].in_game = 1; prop[i].attribute = 1; }
    card_db_ptr = &db; db.prop = prop; db.int_id = int_id; db.sort = int_id;
    st_chr_save = saved; st_chr_flags = &seen; story_vm_slot = &slot; st_duel_params = params;
    for (i = 0; i < 150; i++) { st_chr[i].deck = none; st_chr[i].sche = sche; st_chr[i].step = step; saved[i].level = 9; }
    { static int zero[64]; stt_set_c((void *)none, (void *)zero); }
    scal_bind(&date, state_now, flags_now);
    part = 1;

    test_case("when it begins");
    date.month = 2;
    for (k = 0, i = 15; i <= 20; i++) { date.day = i; if (sdate_weekday_flag(0)) k = i; }
    CHECK(k != 0);
    CHECK(same(walk(2, 14, 1, 0), "nothing") && same(walk(2, 21, 1, 0), "[Not two]") == 0);
    SEEN(2) = SEEN(3) = 0;
    CHECK(same(walk(2, k, 1, 0), "nothing") && same(walk(2, k == 15 ? 16 : 15, 26, 0), "nothing"));      /* Sunday; noon */
    part = 2; CHECK(same(walk(2, k == 15 ? 16 : 15, 25, 0), "nothing")); part = 1;
    off = 1; CHECK(same(walk(2, k == 15 ? 16 : 15, 25, 0), "nothing")); off = 0;
    k = k == 15 ? 16 : 15;                                /* a weekday of its own */
    EQUAL(SEEN(0), 0);

    test_case("what is said, an answer inside an answer, and it is over");
    CHECK(same(walk(2, k, 25, 11), "46r0[Hi <PLAYER>]1l2[Kai?][Duel\nNo\nLater\n]46r0[Shame][Sorry\nGood\n][After]"));
    EQUAL(SEEN(0), HOST_EVENT_SEEN | 2 * HOST_EVENT_ANSWER);      /* the first question counts */
    CHECK(!st_duel_pending() && same(walk(2, k, 25, 0), "nothing"));
    SEEN(0) = 0; walk(2, k, 25, 2); CHECK(same(heard, "46r0[Hi <PLAYER>]1l2[Kai?][Duel\nNo\nLater\n][After]"));      /* an answer that goes nowhere */
    test_case("friendship less");
    st_chr_affinity_set(45, 900); SEEN(0) = 0; walk(2, k, 25, 11); EQUAL(st_chr_affinity(45), 400);
    st_chr_affinity_set(45, 900); SEEN(0) = 0; walk(2, k, 25, 1); EQUAL(st_chr_affinity(45), 900); EQUAL(SEEN(0), HOST_EVENT_SEEN | 2 * HOST_EVENT_ANSWER);

    test_case("a duel, with a deck that is only for this");
    SEEN(0) = 0; st_chr_affinity_set(45, 0);
    CHECK(same(walk(2, k, 25, 0), "46r0[Hi <PLAYER>]1l2[Kai?][Duel\nNo\nLater\n]46r0[Go]"));
    CHECK(st_duel_pending() && st_duel.slot[1].type == 47 && st_duel.slot[1].deck_id == 0x164 && st_duel.slot[0].type == 1);
    won = st_duel_param2(); lost = st_duel_param3();
    CHECK(won >= HOST_EVENT_AFTER && lost == won + 1 && st_duel_param4() == won + 2);
    EQUAL(host_recipe_today(47, 1, 2, k), 0x163); EQUAL(host_recipe_today(47, 2, 4, 1), 0x163);      /* never on another day */
    test_case("lost, and nobody won");
    CHECK(same(back(lost, 2), "46r0[Ha]")); EQUAL(SEEN(0), HOST_EVENT_SEEN | HOST_EVENT_LOST | HOST_EVENT_ANSWER);
    CHECK(same(back(won + 2, 3), "46r0[Ha]"));
    test_case("won: presents, and a second duel");
    SEEN(0) = HOST_EVENT_SEEN;
    CHECK(same(back(won, 1), "c4100+4100c4100+4100c6990+6990$300")); EQUAL(SEEN(0), HOST_EVENT_SEEN | HOST_EVENT_WON); EQUAL(st_chr_affinity(45), 2000);
    CHECK(st_duel_pending() && st_duel.slot[1].type == 10 && st_duel_param2() == won + 3);
    CHECK(same(back(won + 3, 1), "[Twice]") && !st_duel_pending());

    test_case("the next one: who is spoken to, where, how close they are, and how the first one ended");
    date.day = k; room = 9; st_chr_affinity_set(0, 2000);
    SEEN(1) = 0; CHECK(same(talk(1), "")); EQUAL(SEEN(1), 0);          /* somebody else says his own */
    room = 8; CHECK(same(talk(0), "")); room = 9;
    st_chr_affinity_set(0, 1999); CHECK(same(talk(0), "")); st_chr_affinity_set(0, 2000);
    SEEN(0) = HOST_EVENT_SEEN | HOST_EVENT_LOST; CHECK(same(talk(0), ""));
    SEEN(0) = HOST_EVENT_SEEN | HOST_EVENT_WON; CHECK(same(talk(0), "1r0[You won]x"));
    CHECK(same(talk(0), ""));                                          /* once */
    test_case("conditions: of a step, one in another, and the chance");
    money_add(1000 - sysstate_get_u32_54(0)); medals = 49; st_chr_affinity_set(45, 2000); luck = 0; SEEN(0) = HOST_EVENT_SEEN;
    CHECK(same(walk(3, 1, 30, 0), "[Rich][End]"));
    SEEN(5) = 0; SEEN(0) |= HOST_EVENT_WON; CHECK(same(walk(3, 1, 30, 0), "[Rich][Winner][End]"));
    SEEN(5) = 0; money_add(-1); partner = 0; copies = 4; CHECK(same(walk(3, 1, 30, 0), "[Two][End]"));      /* Jaden is the partner, and there are too many cards */
    SEEN(5) = 0; copies = 3; CHECK(same(walk(3, 1, 30, 0), "[Alone][End]"));
    SEEN(5) = 0; copies = 0; partner = 5; luck = 39; CHECK(same(walk(3, 1, 30, 0), "[Alone][End]"));
    SEEN(5) = 0; money_add(1); st_chr_affinity_set(45, 5000); luck = 40; CHECK(same(walk(3, 1, 30, 0), "[Alone][Luck][End]")); partner = -1;
    test_case("a Tag Duel that has to be won");
    CHECK(same(walk(4, 3, 30, 0), "") && st_duel_pending() && st_duel.slot[2].type == 1 && st_duel.slot[1].type == 47 && st_duel.slot[1].deck_id == 0x164 && st_duel.slot[3].type == 10 && st_duel.slot[3].deck_id == 9 && st_duel.slot[0].type == 2 && st_duel.slot[0].deck_id == 0x164);
    won = st_duel_param2(); lost = st_duel_param3();
    for (i = 0; i < 3; i++) {
        CHECK(same(back(i == 2 ? won + 2 : lost, i == 2 ? 3 : 2), "[Again]") && st_duel_pending() && st_duel.slot[3].type == 10 && st_duel_param2() == won && st_duel_param3() == lost); EQUAL(SEEN(8), HOST_EVENT_SEEN); }
    CHECK(same(back(won, 1), "[Yes]") && !st_duel_pending()); EQUAL(SEEN(8), HOST_EVENT_SEEN | HOST_EVENT_WON);
    test_case("a Tag Duel with the partner he has, and without one");
    partner = 5; walk(4, 4, 30, 0); CHECK(st_duel_pending() && st_duel.slot[0].type == 7 && st_duel.slot[2].type == 1 && st_duel.slot[3].deck_id == 9);
    st_duel_clear(); SEEN(9) = 0; partner = -1; walk(4, 4, 30, 0); CHECK(st_duel_pending() && st_duel.slot[0].type == 1 && st_duel.slot[1].type == 47 && st_duel.slot[2].type == 0 && st_duel.slot[3].type == 0);
    st_duel_clear();
    test_case("who waits where, the mark, and the music");
    { int kai = st_id_to_deck(47); st_chr_save[kai].look = 3; st_chr_save[kai].x0c = 1; st_chr_save[1].look = 3; st_chr_save[2].look = 3; room = 5;
      date.month = 4; date.day = 4; CHECK(st_chr_place(kai) == 3 && st_chr_place(0) == st_chr_look(0));
      date.day = 5; date.slot = 30; CHECK(st_chr_place(kai) == 12 && st_chr_x(kai) == 7 && st_chr_y(kai) == 8 && st_chr_dir(kai) == 3 && st_chr_place(1) == 3); st_chr_save[0].look = 3; EQUAL(st_chr_place(0), 0);      /* Jaden only speaks: he is nowhere */
      CHECK(same(walk(4, 5, 30, 0), "nothing")); EQUAL(host_people_bg(0, &i), -1); st_chr_save[st_id_to_deck(49)].look = 3; EQUAL(host_people_bg(0, &i), st_room_to_bg(st_chr_place(st_id_to_deck(49)))); CHECK(i == 49 && host_people_bg(1, &i) == -1); st_chr_save[st_id_to_deck(49)].look = 0; room = 12; CHECK(walk(4, 5, 30, 0)[0] != 'n'); EQUAL(st_chr_place(kai), 3);      /* it has begun: he is where he would be */
      for (i = 0; heard[i] && heard[i] != 'm'; i++) { } CHECK(heard[i] == 'm' && heard[i + 1] == '2' && heard[i + 3] == '4');
      CHECK(st_duel_pending() && same(back(st_duel_param2(), 1) + 0, heard) && heard[0] == 'm' && heard[1] == '2');
      for (i = 0; heard[i]; i++) { } CHECK(heard[i - 1] == '0' && heard[i - 2] == 'm');      /* the room has its own again */
      st_chr_save[0].look = 0; room = 5; SEEN(8) = 0; walk(4, 3, 30, 0); st_duel_clear(); }
    test_case("conditions of the event itself, one of them is enough");
    duel_records_get()->opp[5].count[0] = 2; CHECK(same(walk(4, 20, 30, 0), "nothing"));
    duel_records_get()->opp[5].count[0] = 3; CHECK(same(walk(4, 20, 30, 0), "[Seven]"));
    SEEN(6) = HOST_EVENT_SEEN; CHECK(!host_style_open(52) && !host_style_open(43) && same(walk(4, 2, 30, 0), "[Nice]") && host_style_open(52) && host_style_open(43) && host_style_worn(43) && !host_style_worn(52) && dressed == 1);
    SEEN(6) = 0; duel_records_get()->opp[5].count[0] = 0; saved[3].level = 6; CHECK(same(walk(4, 20, 30, 0), "[Seven]")); saved[3].level = 9;
    medals = 50; SEEN(6) = 0; CHECK(same(walk(4, 20, 30, 0), "[Seven]")); medals = 0;
    test_case("what a character says after an event");
    { static const HostWhen w = { 1, 2, 3, 11, 0, 5 }; SEEN(0) = HOST_EVENT_SEEN | HOST_EVENT_WON; CHECK(host_character_says(49, 0, &w, 0)[0] == 'Z'); SEEN(0) = HOST_EVENT_SEEN; CHECK(host_character_says(49, 0, &w, 0)[0] != 'Z'); }
    test_case("he asks him to be his partner: the way the author gave him");
    { static StoryCmd asks[] = { { 1, 0, 0, 0, 0 }, { 0xC35B, 0, 0, 0, 0 }, { 0xC35C, 1, 0, 0, 0 }, { 0xC35C, 2, 0, 0, 0 }, { 0xC3C2, 5, 1, 0, 0 }, { 0xC35C, 11, 0, 0, 0 }, { 0, 0, 0, 0, 0 } };
      int kai = st_id_to_deck(47);
      date.month = 5; date.day = 3; room = 5; partner = -1; copies = 0; bag[10] = 1;      /* no text of the game is here: only the choice */
#define ASK(chr, answers) ({ for (i = 0; i < (int)sizeof heard; i++) heard[i] = 0; reply = answers; asked = 0; st_chr[chr].es = (unsigned short *)asks; st_event_start(0, chr, -1); run(); (const char *)heard; })
      static int nil[8]; for (i = 0; i < 6; i++) saved[kai].pick_a[i] = saved[kai].pick_b[i] = 1;
       st_chr[kai].ei = (void *)nil; st_chr[kai].el = (void *)nil;
      CHECK(same(ASK(kai, 0), "[]"));                                    /* a talk: as always */
      CHECK(same(ASK(kai, 1), "[]46r0[Gifts?]") && !st_duel_pending());   /* he has no card */
      copies = 1; CHECK(same(ASK(kai, 11), "[]46r0[Gifts?][Here you are.\nNot now.\n]") && !st_duel_pending());
      partner = 3; CHECK(same(ASK(kai, 1), "[]S5 ")); partner = -1;       /* he has one: as the one he borrows from says it */
      CHECK(ASK(kai, 1) && st_duel_pending() && st_duel.slot[1].type == 47 && bag[10] == 1);      /* what he gives goes when he has won */
      won = st_duel_param2(); CHECK(same(back(st_duel_param3(), 2), "46r0[No]") && partner == -1 && bag[10] == 1);
      CHECK(same(back(won, 1), "-4100s1046r0[Team!]J47") && partner == kai && bag[10] == 0); partner = -1; copies = 0;
      CHECK(same(walk(5, 3, 30, 0), "nothing")); }      /* never by itself */
    test_case("the calendar");
    CHECK(host_event_calendar(1, 4, 1, 0)[0] == 'S' && host_event_calendar(1, 4, 1, 1) == 0 && host_event_calendar(1, 4, 2, 0) == 0);      /* a long one: its first day */
    CHECK(host_event_calendar(1, 3, 2, 0)[1] == 'i' && host_event_calendar(1, 3, 3, 0) == 0 && host_event_calendar(0, 3, 2, 0) == 0);
    for (i = 15, lost = 0; i <= 20; i++) { date.month = 2; date.day = i; EQUAL(host_event_calendar(1, 2, i, 0) == 0, sdate_weekday_flag(0)); }
    CHECK(host_event_calendar(1, 2, 21, 1)[0] == 'T' && host_event_calendar(1, 2, 21, 2) == 0 && host_event_on_day(2, 22, 0)[0] == 'F');
    CHECK(host_event_calendar(2, 2, 17, 0) == 0 && host_event_calendar(1, 2, 17, 0) != 0);

    test_case("people who come, walk and turn, where the player steps");
    SEEN(4) = 0; room = 9; there = 0;
    CHECK(same(walk(2, 22, 30, 0), "nothing"));                        /* he has not stepped there */
    CHECK(!host_event_step(2, 4) && !host_event_step(3, 7) && !host_event_step(6, 5));
    room = 8; CHECK(!host_event_step(4, 5)); room = 9;
    CHECK(host_event_step(3, 4)); EQUAL(SEEN(4), 0);
    CHECK(same(walk(2, 22, 30, 0), "L47 847,10,11,3 M47 W47,12,11,-1! W1,20,21,-1 w1 w0 T1,47,0,8 T47,0,0,5 S30 [Here]G0 "));
    EQUAL(SEEN(4), HOST_EVENT_SEEN); CHECK(!host_event_step(5, 6));
    CHECK(at_x == 10.25f && at_z == 10.75f);                           /* where he is after a duel */
    SEEN(4) = 0; CHECK(!host_event_step(9, 9) && host_event_step(5, 6)); CHECK(same(walk(2, 22, 30, 0), "L47 P47,10,11,2 W47,12,11,-1! W1,20,21,-1 w1 w0 T1,47,0,8 T47,0,0,5 S30 [Here]G0 "));
    test_case("again as long as its days last");
    room = 12; CHECK(same(walk(4, 6, 30, 0), "[Again]") && same(walk(4, 6, 31, 0), "nothing"));                  /* he is still there */
    room = 5; CHECK(same(walk(4, 6, 31, 0), "nothing")); room = 12; CHECK(same(walk(4, 6, 31, 0), "[Again]") && SEEN(11) == HOST_EVENT_SEEN);
    host_event_left(-1, -1); CHECK(same(walk(4, 7, 30, 0), "[Again]")); host_event_left(-1, -1); CHECK(same(walk(4, 8, 30, 0), "nothing"));      /* its last day */
    SEEN(11) |= HOST_EVENT_WON; host_event_left(-1, -1); walk(4, 7, 30, 0); EQUAL(SEEN(11), HOST_EVENT_SEEN | HOST_EVENT_WON);
    room = 9; date.month = 4; date.day = 8; CHECK(host_event_step(3, 4) && same(walk(4, 8, 30, 0), "[Cells]")); CHECK(!host_event_step(4, 4) && !host_event_step(2, 4) && host_event_step(3, 4) && same(walk(4, 8, 30, 0), "[Cells]"));
    test_case("the map of the island");
    date.day = 9; date.slot = 30; CHECK(host_event_bg(0) == 0x12 && host_event_bg(1) == -1); date.slot = 20; EQUAL(host_event_bg(0), -1);
    date.day = 11; CHECK(st_chr_place(0) == 0 && host_event_bg(0) == -1); st_chr_save[0].look = 3; CHECK(host_event_bg(0) == 3 && host_event_bg(1) == -1);
    test_case("what has to happen holds the clock");
    { int arg = 0, hold; date.day = 9; room = 5;
      for (date.slot = 20; date.slot <= 24; date.slot++) CHECK(host_event_clock(2, &arg) == 2);
      date.slot = 20; arg = 40; hold = host_event_clock(4, &arg); CHECK(hold == 4 && arg == 26); arg = 26; CHECK(host_event_clock(4, &arg) == 4 && arg == 26); arg = 22; CHECK(host_event_clock(4, &arg) == 4 && arg == 22);
      arg = 0; hold = host_event_clock(7, &arg); CHECK(hold == 4 && arg == 26 && !host_event_stops());
      CHECK(same(walk(4, 9, 26, 0), "[\"Must\" comes first.\nUntil then the clock stands still.]") && same(walk(4, 9, 26, 0), "nothing"));
      CHECK(host_event_stops() && host_event_clock(2, &arg) == 1 && host_event_clock(7, &arg) == 1 && host_event_clock(1, &arg) == 1 && host_event_clock(8, &arg) == 8);
      room = 12; CHECK(same(walk(4, 9, 26, 0), "[Must]") && !host_event_stops() && host_event_clock(2, &arg) == 2 && host_event_clock(7, &arg) == 7);
      SEEN(13) = 0; date.slot = 40; CHECK(!host_event_stops() && host_event_clock(7, &arg) == 7);      /* too late for it: nothing waits */
      date.day = 11; room = 5; CHECK(sdate_check(0) == 1 && !host_event_stops()); st_chr_save[0].look = 7; CHECK(host_event_stops()); st_chr_save[0].look = 0;      /* the classroom is closed in the holidays */
      CHECK(!host_event_stops());      /* nobody can be found */
      partner = 0; CHECK(host_event_stops()); partner = -1; }
    test_case("a picture, another room, and out of it");
    date.day = 10; CHECK(!host_event_stops());
    CHECK(same(walk(4, 10, 30, 0), "m204p5 [Look]p0 xp0 R3m204L47 P47,7,8,3 [There]xp0 G0 m0R0"));
    test_case("an answer, or any other one");
    SEEN(0) = 0; CHECK(same(walk(2, 21, 30, 0), "nothing"));
    SEEN(0) = HOST_EVENT_SEEN | 2 * HOST_EVENT_ANSWER; SEEN(2) = SEEN(3) = 0; CHECK(same(walk(2, 21, 30, 0), "[Two]")); CHECK(same(walk(2, 21, 30, 0), "nothing"));
    SEEN(0) = HOST_EVENT_SEEN | 1 * HOST_EVENT_ANSWER; SEEN(2) = SEEN(3) = 0; CHECK(same(walk(2, 21, 30, 0), "[Not two]")); CHECK(same(walk(2, 21, 30, 0), "nothing"));
}
