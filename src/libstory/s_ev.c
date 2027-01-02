// @range 0x08816890-0x088171F4
// @data 0x0881D15C-0x0881D194
/* Story requests and character lookups: the getters of the character records that pick the field
   or the alternate (school vacation) version of each value, the start of a character event script
   by kind, the story mode, the requests to the field (lesson, exit, night) and the field fade. */
#include "libstory.h"

typedef struct StReq {                 /* 0x08ACBAC4, 0xC */
    int night;                         /* +0x0 */
    int fade;                          /* +0x4 field faded out */
    int mode;                          /* +0x8 story mode 1..4 */
} StReq;

typedef struct StReqSave {             /* *st_req_save, 0x10 */
    int lesson;                        /* +0x0 */
    int exit;                          /* +0x4 */
    int x8;                            /* +0x8 */
    unsigned short xc;                 /* +0xC */
} StReqSave;

extern StReqSave *st_req_save;         /* 0x08ACBAC0 */
extern StReq st_req;

int st_sv_alt(void);
int charmap_lookup(int ch, int *kind_out);
void sysflag_apply(unsigned int which, int v);
int st_id_to_item(int id);
int st_chr_best(void);
void st_chr_x1c_set(int i, int v);
int vm_script_id(void);
void vm_start(int id, StoryCmd *script);
StoryCmd *st_iso_find_es(int id);
StoryCmd *st_scr_find_es(int i, unsigned int key);
int st_duel_param0(void);
StoryCmd *st_free_today(void);
StoryCmd *st_free_entry(int id);
int st_free_state2(void);
StoryCmd *st_ev_lesson_script(void);
StoryCmd *st_ev_script_174ac(int n);
int st_mod_loaded(int id);
int st_chr_attr(int chr);
int st_chr_look(int chr);
int st_chr_pick(int chr);
int st_chr_x04(int chr);
int st_chr_x08(int chr);
int st_chr_x0c(int chr);
int st_chr_x10(int chr);
int st_chr_x14(int chr);
int st_chr_x16(int chr);
int st_chr_x17(int chr);
int st_chr_x24(int chr);
int st_chr_x28(int chr);
int st_chr_x30(int chr);
int st_chr_x32(int chr);
int st_chr_x34(int chr);
int st_chr_x36(int chr);
int st_chr_x38(int chr);
int st_chr_x52(int chr);
int st_chr_x54(int chr);
int st_chr_x58(int chr);
int st_chr_x5c(int chr);
int st_chr_x60(int chr);
int st_chr_x64(int chr);
int st_chr_x65(int chr);
int st_chr_x66(int chr);
int st_chr_x67(int chr);
int st_chr_x68(int chr);
int st_chr_x6c(int chr);
int st_chr_x70(int chr);
int st_chr_x72(int chr);
int st_chr_x74(int chr);
int st_chr_x76(int chr);
int st_chr_x78(int chr);
int st_chr_x7a_rand(int chr);

void st_init_816890(void)
{
    memset(&st_req, 0, sizeof(StReq));
}

void st_term_8168a4(void)
{
    memset(&st_req, 0, sizeof(StReq));
}

void st_req_set_save(StReqSave *p)
{
    st_req_save = p;
}

void st_req_clear_save(void)
{
    memset(st_req_save, 0, sizeof(StReqSave));
}

#ifndef __MWERKS__
/* Where an event of the player has him now: 0 nowhere in particular, else host_event_calls. */
static int host_called(int chr, int *out);
#endif

int st_chr_place(int chr)
{
#ifndef __MWERKS__
    int at[4];
#endif
    if (st_sv_alt())
        return st_chr_x52(chr);
#ifndef __MWERKS__
    switch (host_called(chr, at)) {
    case 1:
        return at[0];
    case 2:
        return 0;
    }
#endif
    return st_chr_look(chr);
}

/* sound group of a character: its model, or the BOOT table when it has none */
int st_chr_model(int chr)
{
    int item = st_id_to_item(chr);
    int r;

    if (item > 0x28)
        return charmap_lookup(item, 0);
    if (st_sv_alt()) {
        r = st_chr_x68(chr);
        if (r < 0)
            r = st_chr_x24(chr);
    } else
        r = st_chr_x24(chr);
    if (r < 1)
        r = charmap_lookup(item, 0);
    return r;
}

int st_chr_costume(int chr)
{
    int r;

    if (st_sv_alt()) {
        r = st_chr_x6c(chr);
        if (r < 0)
            r = st_chr_x28(chr);
    } else
        r = st_chr_x28(chr);
    if (r < 1)
        return -1;
    return r;
}

int st_chr_x(int chr)
{
    if (st_sv_alt())
        return st_chr_x5c(chr);
#ifndef __MWERKS__
    {
        int at[4];

        if (host_called(chr, at) == 1)
            return at[1];
    }
#endif
    return st_chr_x0c(chr);
}

int st_chr_y(int chr)
{
    if (st_sv_alt())
        return st_chr_x60(chr);
#ifndef __MWERKS__
    {
        int at[4];

        if (host_called(chr, at) == 1)
            return at[2];
    }
#endif
    return st_chr_x10(chr);
}

int st_chr_x_b(int chr)
{
    if (st_sv_alt())
        return st_chr_x54(chr);
    return st_chr_x04(chr);
}

int st_chr_y_b(int chr)
{
    if (st_sv_alt())
        return st_chr_x58(chr);
    return st_chr_x08(chr);
}

int st_chr_dir(int chr)
{
    if (st_sv_alt())
        return st_chr_x65(chr);
#ifndef __MWERKS__
    {
        int at[4];

        if (host_called(chr, at) == 1)
            return at[3];
    }
#endif
    return st_chr_attr(chr);
}

int st_chr_dir_b(int chr)
{
    if (st_sv_alt())
        return st_chr_x64(chr);
    return st_chr_x14(chr);
}

int st_chr_flag_a(int chr)
{
    if (st_sv_alt())
        return st_chr_x66(chr);
#ifndef __MWERKS__
    {
        int at[4];

        if (host_called(chr, at) == 1)
            return 0;                  /* he waits there */
    }
#endif
    return st_chr_x16(chr);
}

int st_chr_flag_b(int chr)
{
    if (st_sv_alt())
        return st_chr_x67(chr);
    return st_chr_x17(chr);
}

#ifndef __MWERKS__
#include "duel_setup.h"
#include "host_characters.h"
int scal_get_month(void);
int scal_get_day(void);
int sdate_get_0c(void);
int sdate_weekday_flag(int n);
unsigned int rand_next(void);
void *game_state2_get(void);

int st_chr_named(int chr);
int story_mode_get(void);
enum { HOST_TALK_SANDWICH = 2, HOST_TALK_DUEL = 6 };        /* kinds of st_event_start */
int host_recipe_today(int type, int month, int day, int part);
int st_chr_affinity(int i);
void st_chr_affinity_add(int i, int d);
int st_pl_x20_get(void);
int st_pl_x154_get(void);
void st_pl_card_dec(int n);

/* A sandwich or a duel makes him a friend, as with those of the game: more the better he likes it, or the more Life Points you have left. */
static void host_befriend(int chr, int item, int kind)
{
    int result = ((DuelResults *)game_state2_get())->result, left = st_pl_x154_get(), sandwich = st_pl_x20_get(), d;

    if (!host_character_friend(item) || story_mode_get() != 1)
        return;
    if (kind == HOST_TALK_SANDWICH) {
        d = host_character_likes(item, sandwich);
        if (d != 0) {
            st_pl_card_dec(sandwich);
            st_chr_affinity_add(chr, d);
        }
    } else if (kind == HOST_TALK_DUEL && result != 0) {
        d = result == 1 ? left >= 8000 ? 300 : left >= 4000 ? 150 : 50 : result == 2 ? 5 : 0;
        if (d != 0)
            st_chr_affinity_add(chr, d);
    }
}

/* The talk of a character of the player: the script is that of another one and keeps its questions, duels and presents; the words are his, one phrase for each moment. */
static struct { int item, kind, ev, answers, answer, said; } host_talk;

#include "host_events.h"
#include "host_styles.h"
int st_pl_room_get(void);
int st_free_state0(void);
int st_ev2_get_0(void);
void st_pl_x18_set(int v);
#define EVENT_BYTES st_chr_save[0].pad8d, sizeof(StoryChrSave)

static int host_friendship(int item) { return 1 + st_chr_affinity(st_id_to_deck(item)) / 1000; }

int st_pl_x14_get(void);
int st_pl_points_get(void);
int sysstate_get_u32_54(int i);
int st_chr_level(int i);
int st_chr_named(int n);
int inv_get_count(unsigned short id);
int *st_pl_cards_get(void);
int st_id_to_rec(int id);
unsigned short sysstate2_rec_get_u16(int which, int i);

int host_event_value(int kind, int who)
{
    switch (kind) {
    case HOST_EVENT_IF_FRIENDSHIP: return host_friendship(who);
    case HOST_EVENT_IF_STORY: return st_chr_level(st_id_to_deck(who));
    case HOST_EVENT_IF_EVENT: return st_chr_save[who].pad8d[0];
    case HOST_EVENT_IF_DATE: return scal_get_month() * 100 + scal_get_day();
    case HOST_EVENT_IF_TIME: return sdate_get_0c();
    case HOST_EVENT_IF_MONEY: return sysstate_get_u32_54(0);
    case HOST_EVENT_IF_MEDALS: return st_pl_points_get();
    case HOST_EVENT_IF_RANK_WON: {
        int i, rank, n = 0;

        for (i = 2; i <= 151; i++) {
            rank = host_character_rank(i);
            if (rank == 0)
                charmap_lookup(i, &rank);
            if (rank == who)
                n += sysstate2_rec_get_u16(0, i);
        }
        return n;
    }
    case HOST_EVENT_IF_STYLE: return host_style_open(who);
    case HOST_EVENT_IF_WORN: return host_style_worn(who);
    case HOST_EVENT_IF_CARD: return inv_get_count((unsigned short)who);
    case HOST_EVENT_IF_SANDWICH: return st_pl_cards_get()[who];
    case HOST_EVENT_IF_WON: return sysstate2_rec_get_u16(0, who);
    case HOST_EVENT_IF_LOST: return sysstate2_rec_get_u16(1, who);
    case HOST_EVENT_IF_PARTNER: return st_pl_x14_get() == st_id_to_deck(who);
    case HOST_EVENT_IF_KNOWN: return st_chr_named(st_id_to_deck(who));
    case HOST_EVENT_IF_CHANCE: return 1 + (int)(rand_next() % 100);
    }
    return 0;
}

unsigned short *host_event_on_day(int month, int day, int n) { return host_event_calendar(story_mode_get(), month, day, n); }

/* The n-th event of today that is in the calendar: its name for the date of a new day (src/libfield/f_date.c). */
unsigned short *host_event_today(int n) { return st_sv_alt() ? 0 : host_event_on_day(scal_get_month(), scal_get_day(), n); }

/* The event of the player that begins now: item, whom he talks to, 0 when he walks around. */
static int host_event_look(HostEventNow *out, int item, int x, int z)
{
    HostEventNow now = { story_mode_get(), scal_get_month(), scal_get_day(), sdate_get_0c(), sdate_weekday_flag(0), st_pl_room_get(), x, z, item, EVENT_BYTES, host_friendship };

    *out = now;
    return !(st_sv_alt() || st_free_state0() || st_ev2_get_0());     /* a chapter, a day off or a morning of the game's own */
}

static int host_called(int chr, int *out)
{
    HostEventNow now;

    return host_event_look(&now, 0, -1, -1) ? host_event_calls(&now, st_id_to_item(chr), out) : 0;
}

/* A scene of the player runs: src/libfield/f_fx.c hides the bubbles over the heads. */
int host_event_playing(void) { return story_vm_slot != 0 && story_vm.script != 0 && host_event_texts(story_vm.script, 0, 0); }

static StoryCmd *host_event_begin(int item, int x, int z)
{
    HostEventNow now;

    return host_event_look(&now, item, x, z) ? host_event_now(&now) : 0;
}

/* Where the player has stepped when an event begins there; x -1 after it has begun. */
static int host_stepped[2] = { -1, -1 };

/* Asked in each frame of the walk, but the answer can only change in another cell. */
int host_event_step(int x, int z)
{
    static int last[3];
    HostEventNow now;

    if (last[0] == x && last[1] == z && last[2] == st_pl_room_get())
        return 0;
    last[0] = x;
    last[1] = z;
    last[2] = st_pl_room_get();
    host_event_left(x, z);
    if (!host_event_look(&now, 0, x, z) || !host_event_here(&now))
        return 0;
    host_stepped[0] = x;
    host_stepped[1] = z;
    last[2] = -1;                      /* another one can wait in the same cell */
    return 1;
}

int st_room_to_bg(int room);
int host_room_open(int room);          /* src/libstory/s_fldset.c */

/* The room where somebody is now; the partner is beside the player. */
static int host_room_of(int item)
{
    int chr = st_id_to_deck(item);

    return st_pl_x14_get() == chr ? 0 : st_chr_place(chr);
}

/* The map of the island: where the n-th event waits, as the number of a background, or -1. */
int host_event_bg(int n)
{
    HostEventNow now;
    int room = host_event_look(&now, 0, -1, -1) ? host_event_place(&now, n, host_room_of) : 0;

    return room != 0 ? st_room_to_bg(room) : -1;
}

/* The same map: where the n-th character of the player is now, or -1. Only those of page 1, as the game marks only its own friends. */
int host_people_bg(int n, int *item)
{
    int i, place;

    for (i = 0; i < 150; i++) {
        *item = st_id_to_item(i);
        if (!host_character_friend(*item) || host_character_portrait(*item) == 0 || st_chr_is_away(i) || st_pl_x14_get() == i || (place = st_chr_place(i)) == 0)
            continue;
        if (n-- == 0)
            return st_room_to_bg(place);
    }
    return -1;
}

/* Whether the player can come to the one he has to talk to, or into the room. */
static int host_reach(int item, int room)
{
    int at;

    if (item == 0)
        return room == 0 || host_room_open(room);
    if (st_pl_x14_get() == st_id_to_deck(item))
        return room == 0 || host_room_open(room);
    at = st_chr_place(st_id_to_deck(item));
    return at != 0 && (room == 0 || at == room) && host_room_open(at);
}

static const unsigned short *host_first;      /* the name of an event that kept the day from ending, until the player has read it */

/* An event that has to happen waits now. */
int host_event_stops(void)
{
    HostEventNow now;
    const unsigned short *name;

    return host_event_look(&now, 0, -1, -1) && host_event_must(&now, now.slot, host_reach, &name) != 0;
}

/* The time moves on (st_fld_setup): not past an event that has to happen today. Returns what to do instead. */
int host_event_clock(int kind, int *arg)
{
    HostEventNow now;
    const unsigned short *name = 0;
    int to, at;

    switch (kind) {
    case 2: to = sdate_get_0c() + 1; break;
    case 3: to = sdate_get_0c() + *arg; break;
    case 4: to = *arg; break;
    case 5: case 6: case 7: case 11: to = 74; break;
    default: return kind;
    }
    if (!host_event_look(&now, 0, -1, -1) || to <= now.slot)
        return kind;
    at = host_event_must(&now, to > 73 ? 73 : to, host_reach, &name);
    if (at == 0 || to == at)
        return kind;
    if (kind != 2 && kind != 3)
        host_first = name;
    *arg = at;
    return at > now.slot ? 4 : 1;
}

/* Before the player walks: 1 when an event has begun by itself. */
int host_event_walk(void)
{
    static int room;
    StoryCmd *script;

    if (room != st_pl_room_get())
        host_event_left(-1, -1);
    room = st_pl_room_get();
    script = host_event_begin(0, host_stepped[0], host_stepped[1]);
    host_stepped[0] = -1;
    host_styles_check();
    if (script == 0 && host_first != 0)
        script = host_event_notice(host_first);
    host_first = 0;
    if (script == 0)
        return 0;
    memset(&host_talk, 0, sizeof host_talk);
    st_pl_x18_set(-1);
    vm_start(0, script);
    return 1;
}

void host_talk_begin(int chr, int kind, int ev)
{
    memset(&host_talk, 0, sizeof host_talk);
    host_talk.item = chr >= 0 ? st_id_to_item(chr) : 0;
    host_talk.kind = kind;
    host_talk.ev = ev;
    if (host_talk.item != 0)
        host_befriend(chr, host_talk.item, kind);
}

int host_talk_answer(int n)
{
    if (host_event_texts(story_vm.script, 0, 0)) {
        host_event_answer(story_vm.script, n, EVENT_BYTES);
        return 0;
    }
    host_talk.answers++;
    host_talk.answer = n;
    /* "Ask to be partners.", to a character of the player: his own way to become one, when the patch has it and the player is alone. */
    if (host_talk.kind == 0 && host_talk.answers == 1 && n == 2 && host_character(host_talk.item) && st_pl_x14_get() == -1) {
        HostEventNow now;
        StoryCmd *script = host_event_look(&now, host_talk.item + HOST_EVENT_PARTNER, -1, -1) ? host_event_now(&now) : 0;

        if (script != 0) {
            memset(&host_talk, 0, sizeof host_talk);
            story_vm.script = script;
            story_vm.pc = 0;           /* its first instruction is not carried out: vm_run goes on with the one after it */
            return 1;
        }
    }
    return 0;
}

/* The moment of what the script says now, -1 to leave it as it is. */
static int host_talk_moment(void)
{
    const StoryCmd *now = &story_vm.script[story_vm.pc];
    int result;

    /* A question stands right before its answers. How many medals he wants, or that the player has none, stands right after a condition. */
    if (now[1].op == 0xC35B || now[-1].op == 0xC369 || now[-1].op == 0xC374 || host_talk.answers > 1)
        return -1;
    switch (host_talk.kind) {
    case 0:                            /* "Have a chat. / Ask to be partners." */
        if (host_talk.answer > 1)
            return host_talk.answer == 2 ? HOST_SAYS_PARTNER : -1;
        return st_chr_named(st_id_to_deck(host_talk.item)) ? HOST_SAYS_TALK : HOST_SAYS_FIRST;
    case 1:
        return HOST_SAYS_GIFT;
    case HOST_TALK_SANDWICH:
        return host_character_friend(host_talk.item) ? HOST_SAYS_FAVOURITE + host_character_taste(host_talk.item, st_pl_x20_get()) : HOST_SAYS_GIFT;
    case 3:                            /* in the second part of the story he asks for medals: yes or no */
        if (host_talk.answer != 0)
            return host_talk.answer == 1 ? HOST_SAYS_ACCEPT : HOST_SAYS_REFUSE;
        return st_chr_named(st_id_to_deck(host_talk.item)) ? HOST_SAYS_CHALLENGE : HOST_SAYS_FIRST;
    case HOST_TALK_DUEL:
        result = ((DuelResults *)game_state2_get())->result;
        if (result == 1)
            return host_talk.ev == 2 ? HOST_SAYS_JOINED : HOST_SAYS_BEATEN;      /* 2: the duel to become partners */
        return result == 2 ? HOST_SAYS_WON : HOST_SAYS_DRAW;
    }
    return -1;
}

/* A changed character of the game says phrases of the player on ordinary days only: the scenes of the story, what he thinks of a sandwich, and those with an errand (docs/characters.md) are left alone. */
static int host_talk_free(int item)
{
    int ev = host_talk.ev;

    if (host_character(item))
        return 1;
    if (!host_character_changed(item) || item == 45 || item == 46 || (item >= 58 && item <= 60) || item == 85)
        return 0;
    switch (host_talk.kind) {
    case 0:
        return ev <= HOST_TALK_ORDINARY;
    case 1:
        return ev == 35000;
    case 3:
        return ev == 31000 || ev == 2;
    case HOST_TALK_DUEL:
        return ev == 32000 || ev == 2;
    }
    return 0;
}

unsigned short *host_talk_words(int item)
{
    HostWhen when = { story_mode_get(), scal_get_month(), scal_get_day(), sdate_get_0c(), sdate_weekday_flag(0), 0 };
    unsigned short *text;
    int moment;

    if (item != host_talk.item || !host_talk_free(item) || (moment = host_talk_moment()) < 0)
        return 0;
    when.friendship = 1 + st_chr_affinity(st_id_to_deck(item)) / 1000;
    text = host_character_says(item, moment, &when, rand_next());
    if (text != 0 && host_talk.said == moment + 1)
        return HOST_TALK_SILENT;
    host_talk.said = moment + 1;
    return text;
}

int host_talk_recipe(int recipe)
{
    int own = story_vm.script != 0 && host_talk.item != 0 && host_character(host_talk.item) ? host_recipe_today(host_talk.item, 0, 0, 0) : 0;

    return own != 0 ? own : recipe;
}
#endif

/* starts the event script of a character; kind picks which event (0 random, 1..5 by slot, 6..8 the
   lesson duel, 9 the best partner, 10..13 fixed scripts) */
void st_event_start(int kind, int chr, int ev)
{
    StoryCmd *script;

#ifndef __MWERKS__
    script = kind == 0 && chr >= 0 ? host_event_begin(st_id_to_item(chr), -1, -1) : kind == 6 && ev >= HOST_EVENT_AFTER ? host_event_after(ev, ((DuelResults *)game_state2_get())->result, EVENT_BYTES) : 0;
    if (script != 0) {
        memset(&host_talk, 0, sizeof host_talk);
        vm_start(kind == 6 ? st_duel_param0() : chr, script);
        return;
    }
#endif
    switch (kind) {
    case 0:
    default:
        if (st_sv_alt()) {
            ev = st_chr_x7a_rand(chr);
            script = st_iso_find_es(ev);
        } else {
            ev = st_chr_pick(chr);
            script = st_scr_find_es(chr, ev);
        }
        break;
    case 1:
        if (st_sv_alt()) {
            ev = st_chr_x70(chr);
            if (ev < 0)
                script = 0;
            else
                script = st_iso_find_es(ev);
        } else {
            ev = st_chr_x30(chr);
            script = st_scr_find_es(chr, ev);
        }
        break;
    case 2:
        if (st_sv_alt()) {
            ev = st_chr_x72(chr);
            if (ev < 0)
                script = 0;
            else
                script = st_iso_find_es(ev);
        } else {
            ev = st_chr_x32(chr);
            script = st_scr_find_es(chr, ev);
        }
        break;
    case 3:
        if (st_sv_alt()) {
            ev = st_chr_x78(chr);
            if (ev < 0)
                script = 0;
            else
                script = st_iso_find_es(ev);
        } else {
            ev = st_chr_x38(chr);
            script = st_scr_find_es(chr, ev);
        }
        break;
    case 4:
        if (st_sv_alt()) {
            ev = st_chr_x74(chr);
            if (ev < 0) {
                ev = st_chr_x34(chr);
                script = st_scr_find_es(chr, ev);
            } else
                script = st_iso_find_es(ev);
        } else {
            ev = st_chr_x34(chr);
            script = st_scr_find_es(chr, ev);
        }
        break;
    case 5:
        if (st_sv_alt()) {
            ev = st_chr_x76(chr);
            if (ev < 0) {
                ev = st_chr_x36(chr);
                script = st_scr_find_es(chr, ev);
            } else
                script = st_iso_find_es(ev);
        } else {
            ev = st_chr_x36(chr);
            script = st_scr_find_es(chr, ev);
        }
        break;
    case 6:
    case 7:
    case 8:
        chr = st_duel_param0();
        if (st_sv_alt())
            script = st_iso_find_es(ev);
        else
            script = st_scr_find_es(chr, ev);
        break;
    case 9:
        chr = st_chr_best();
        script = st_ev_lesson_script();
        break;
    case 10:
        chr = 0;
        script = st_ev_script_174ac(1);
        break;
    case 11:
        chr = vm_script_id();
        script = st_iso_find_es(2);
        break;
    case 12:
        chr = 0;
        script = st_free_today();
        break;
    case 13:
        chr = 0;
        if (st_free_state2() <= 0)
            script = st_free_today();
        else
            script = st_free_entry(st_free_state2());
        break;
    }
#ifndef __MWERKS__
    host_talk_begin(chr, kind, ev);
#endif
    if (chr > 0 || ev > 0)
        st_chr_x1c_set(chr, ev);
    vm_start(chr, script);
}

/* story mode 1..4; any other value goes back to mode 1 */
int story_mode_set(int m)
{
    StReq *s = &st_req;
    int r;

    switch (m) {
    case 0:
    default:
        sysflag_apply(1, 0);
        m = 1;
        r = 0;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
        r = 1;
        break;
    }
    s->mode = m;
    return r;
}

int story_mode_get(void)
{
    return st_req.mode;
}

int story_mode_is1(void)
{
    return st_req.mode == 1;
}

void st_req_set_lesson(int v)
{
    StReqSave *p = st_req_save;

    if (v >= 0 || v < 0x18)
        p->lesson = v;
}

int st_req_lesson(void)
{
    return st_req_save->lesson;
}

void st_req_set_night(int v)
{
    st_req.night = v;
}

int st_req_is_night(void)
{
    return st_req.night != 0;
}

void st_req_set_exit(int v)
{
    st_req_save->exit = v;
}

int st_req_exit(void)
{
    return st_req_save->exit;
}

void st_req_set_c(int v)
{
    st_req_save->xc = v;
}

int st_req_c(void)
{
    return st_req_save->xc;
}

void st_req_set_8(int v)
{
    st_req_save->x8 = v;
}

int st_req_get_8(void)
{
    return st_req_save->x8;
}

/* fades the field out (out != 0) or in over `frames` frames (15 by default), waiting if asked */
void st_fade(int out, int wait, int frames)
{
    StReq *s = &st_req;
    int arg[3];
    int r;

    arg[0] = out;
    if (frames == 0)
        arg[1] = 15;
    else
        arg[1] = frames;
    arg[2] = 0;
    if (s->fade != 0 && out != 0)
        return;
    if (s->fade == 0 && out == 0)
        return;
    if (!st_mod_loaded(0))
        return;
    s->fade = out;
    fld_cmd_start(0x18, arg);
    if (wait) {
        while (!fld_cmd_poll(0x18, &r))
            sys_frame_wait();
    }
}

void st_req_set_x10(int v)
{
    st_req.fade = v;
}
