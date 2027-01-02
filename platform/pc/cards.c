/* Cards added by the player (optional): reads the file named by $TAGFORCE_CARDS and adds its cards to the game's card database.

   The file is made by the page (platform/web/ui/lib/game_cards.js, which describes the format) and never by hand, but it is
   checked here as a whole before anything uses it: a wrong file adds no card.

   A card keeps a slot, 0..119, given by the page and never reused. The slot decides two things that a save stores:
   - its number, the slot-th free number of the game. card_ids.h lists the numbers no rule of the game mentions, in an order that
     never changes; the ones the disc uses for its own cards are skipped, which gives the same answer for every start of one disc;
   - its row, right after the game's rows, which is also the index of its inventory record.
   So a deck still means the same cards after other cards are added or removed. A deck with a removed card names a number without a
   card, which the game treats as it treats every unknown number: row 0.

   The rows are copies: the tables of the game, which live in the mounted pack, stay as they are. A card without an effect
   word is a Normal Monster for the game; include/host_effects.h carries out the words. */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "card_db.h"
#include "host_cards.h"
#include "host_script.h"
#include "card_ids.h"

char *getenv(const char *);        /* not <stdlib.h>: the game has its own rand, with another type */
/* the game defines malloc and free itself (see texmod.c) */
void *__libc_malloc(size_t);
void __libc_free(void *);

#define ROWS HOST_CARDS_LIST
#define FIRST_ID 4000
#define ID_END 8192                /* a card number has 13 bits in the duel */
#define GAME_ID_END 6958           /* CARD_IntID ends here */
#define GIM_BYTES (0x80 + 4096)
#define MEDIUM_BYTES 2048
#define ATLAS_BYTES (0x80 + 512 * 256 * 2)    /* a page of the small pictures */
#define ATLAS_STEP ((ATLAS_BYTES + 15) & ~15)
#define HEADER_BYTES 16
#define RECORD_BYTES 172            /* at 24 four effects, at 56 how it is Summoned, at 128 its password, at 136 four more effects, at 168 the card of the game it replaces: platform/web/ui/lib/game_cards.js */
#define EFFECT_AT(i) ((i) < 4 ? 24 + 8 * (i) : 104 + 8 * (i))    /* its program, and after it the card of the game that lends it */
#define PASSWORD_MAX 99999999
#define MATERIALS_MAX 5
#define ARCHETYPES 32
#define ARCHETYPE_NAME_MAX 33
#define MASKS 128
#define LISTS 64
#define SETS_BYTES (4 * MASKS + 2 * LISTS * HOST_LIST_CARDS)    /* after the archetypes, in version 28 */
#define FILE_MAX_BYTES (48 * 1024 * 1024)

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#define RULES_FIT(bits) (HOST_RULES >= 32 || (bits) >> (HOST_RULES & 31) == 0)

static struct {
    CardProp prop[ROWS];
    u32 password[ROWS];
    u16 sort[ROWS];
    u16 genre[ROWS][3];
    u16 int_id[ID_END - FIRST_ID];
} tables;

static u8 *file, *file_block;      /* file: 16-aligned inside file_block */
static int file_tried;
static int base;                   /* first added row; 0 = no card added */
static u16 slot_of_id[ID_END];                 /* slot + 1 */
static int ids_end = GAME_ID_END, last_slot = -1;
#define SLOT(r) rd16((r) + 134)     /* byte 0 of a record is not used */
static const u8 *record_of_slot[HOST_CARDS_MAX];
static u16 number_of_slot[HOST_CARDS_MAX];
/* A card of the game that the player has edited keeps its number outside of a duel, with the row, the copies and the place in decks that go with it. In a duel
   it has the free number of its slot, which no rule of the game mentions, unless it keeps its original effect. */
static u16 edit_of_id[GAME_ID_END];            /* slot + 1 */
static u16 edit_of_row[ROWS];                  /* the same, for a row */
#define REPLACES(r) rd16((r) + 168)
#define KEEPS_EFFECT(r) ((r)[170] == 1)

static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static u16 rd16(const u8 *p) { return (u16)(p[0] | p[1] << 8); }

/* a UTF-16 text at `off`: even, inside the file, with an end */
static int text_ok(u32 off, u32 size)
{
    if (off < HEADER_BYTES || off & 1)
        return 0;
    for (; off + 2 <= size; off += 2)
        if (rd16(file + off) == 0)
            return 1;
    return 0;
}

/* the name of an archetype of the game's cards, 0 = only the player's cards have it */
static int archetype_ok(u32 off, u32 size)
{
    u32 end = off + ARCHETYPE_NAME_MAX;

    if (off == 0)
        return 1;
    for (; off >= HEADER_BYTES && off < size && off < end; off++)
        if (file[off] == 0)
            return 1;
    return 0;
}

static int block_ok(u32 off, u32 bytes, u32 size)
{
    return off >= HEADER_BYTES && (off & 15) == 0 && off <= size && size - off >= bytes;
}

/* ---- several values in one place of a filter: first those of the file, then those of the scripts */
static u32 masks[MASKS];               /* the first is unused; 0: free */
static u16 lists[LISTS][HOST_LIST_CARDS];

int host_in_set(int value, int set)
{
    return set < HOST_SET ? value == set : value >= 1 && value <= 32 && (masks[set & (MASKS - 1)] >> (value - 1) & 1);
}

int host_attribute_in(int attribute, int set)
{
    return set < HOST_SET ? attribute == set : attribute >= 1 && attribute <= 7 && (set >> (attribute - 1) & 1);
}

static int same_card(int card, int n)
{
    return n <= HOST_CARDS_MAX ? host_card_slot(card) == n - 1 : card_same_name(n, card);
}

int host_card_in(int card, int n)
{
    int i;

    if (n < HOST_LIST || n >= HOST_LIST + LISTS)
        return same_card(card, n);
    for (i = 0; i < HOST_LIST_CARDS && lists[n - HOST_LIST][i] != 0; i++)
        if (same_card(card, lists[n - HOST_LIST][i]))
            return 1;
    return 0;
}

int host_set_add(unsigned int mask)
{
    int i;

    for (i = 1; mask != 0 && i < MASKS; i++) {
        if (masks[i] == 0)
            masks[i] = mask;
        if (masks[i] == mask)
            return HOST_SET + i;
    }
    return 0;
}

int host_list_add(const unsigned short *cards, int n)
{
    u16 list[HOST_LIST_CARDS] = { 0 };
    int i;

    for (i = 0; i < n && i < HOST_LIST_CARDS; i++)
        list[i] = cards[i];
    for (i = 0; list[0] != 0 && i < LISTS; i++) {
        if (lists[i][0] == 0)
            memcpy(lists[i], list, sizeof list);
        if (memcmp(lists[i], list, sizeof list) == 0)
            return HOST_LIST + i;
    }
    return 0;
}

/* The byte of a type or an archetype: a value up to `most`, or a mask of such values. */
static int set_ok(int set, int most)
{
    return set <= most || (set > HOST_SET && masks[set - HOST_SET] != 0 && (most >= 32 || masks[set - HOST_SET] >> most == 0));
}

static int attribute_ok(int set)
{
    return set <= 7 || set > HOST_SET;
}

static int filter_ok(const u8 *f)
{
    return f[0] <= 127 && attribute_ok(f[1]) && set_ok(f[2], 24) && f[3] < 128 && (f[4] & 15) <= 12 && (f[5] & 15) <= 12 && HOST_RANK(f) <= HOST_RANK_LOW_LEVEL && HOST_WAS(f) <= HOST_WAS_END && (HOST_WAS(f) || !(f[7] & (HOST_WAS_THIS_TURN | HOST_WAS_BY_THIS))) && set_ok(f[6], ARCHETYPES)
        && (HOST_LIKE(f) == 0 ? (HOST_WAS(f) == HOST_WAS_COUNTERS ? (f[18] & 15) <= 1 && (f[19] < HOST_COUNTERS || f[19] == HOST_COUNTER_ANY) : f[18] <= 1 && f[19] == 0) : (1 << HOST_LIKE(f) & (1 << HOST_OF_SELF | 1 << HOST_OF_CHOSEN | 1 << HOST_OF_CULPRIT | 1 << HOST_OF_PAID | 1 << HOST_OF_EACH | 1 << HOST_LIKE_DECLARED | 1 << HOST_LIKE_SHOWN)) != 0)
        && (rd16(f + 16) <= HOST_CARDS_MAX || (rd16(f + 16) >= FIRST_ID && rd16(f + 16) < GAME_ID_END) || rd16(f + 16) == 0xFFFF
            || (rd16(f + 16) >= HOST_LIST && rd16(f + 16) < HOST_LIST + LISTS && lists[rd16(f + 16) - HOST_LIST][0] != 0));
}

/* The zones an action can take cards from, 0 = it takes none. */
static int verb_zones(int verb)
{
    enum { MONSTER = HOST_ZONE_MONSTER, FIELD = HOST_ZONE_MONSTER | HOST_ZONE_SPELL_TRAP, HAND = HOST_ZONE_HAND, DECK = HOST_ZONE_DECK,
           GRAVE = HOST_ZONE_GRAVEYARD, BANISHED = HOST_ZONE_BANISHED, EXTRA = HOST_ZONE_EXTRA };

    switch (verb) {
    case HOST_VERB_ATTACK_AGAIN: case HOST_VERB_SWAP_STATS: return MONSTER;
    case HOST_VERB_DESTROY: case HOST_VERB_DISABLE: case HOST_VERB_COUNTER: return FIELD;
    case HOST_VERB_CHOOSE: return FIELD | HAND | GRAVE | BANISHED;
    case HOST_VERB_BANISH: return FIELD | HAND | GRAVE | DECK | EXTRA;
    case HOST_VERB_SEND: return FIELD | HAND | DECK | EXTRA | BANISHED;
    case HOST_VERB_DISCARD: return HAND;
    case HOST_VERB_REVEAL: return HAND | FIELD | DECK | EXTRA;
    case HOST_VERB_EXCAVATE: return DECK;
    case HOST_VERB_PLACE: return HAND | DECK | GRAVE | BANISHED;
    case HOST_VERB_MOVE: return FIELD;
    case HOST_VERB_TO_HAND: return FIELD | GRAVE | DECK | BANISHED;
    case HOST_VERB_TO_DECK: return FIELD | HAND | GRAVE | BANISHED | DECK;
    case HOST_VERB_TRIBUTES: return HAND;
    case HOST_VERB_TWO_TRIBUTES: case HOST_VERB_NAME: case HOST_VERB_WAKE: case HOST_VERB_GIVE: return MONSTER;
    case HOST_VERB_BLOCK: return FIELD;
    case HOST_VERB_SUMMON: return HAND | DECK | GRAVE | BANISHED | EXTRA | HOST_ZONE_SPELL_TRAP;
    case HOST_VERB_EQUIP: return MONSTER | HAND | GRAVE | DECK | BANISHED;
    case HOST_VERB_WEAR: return MONSTER;
    case HOST_VERB_LAY: return MONSTER | HAND | DECK | GRAVE | BANISHED;
    case HOST_VERB_COPY: return MONSTER | GRAVE | BANISHED;
    case HOST_VERB_ATTACH: return MONSTER | GRAVE;
    case HOST_VERB_BATTLE_DAMAGE: case HOST_VERB_ATTACK_COST: case HOST_VERB_RETARGET: case HOST_VERB_USE: return MONSTER;
    case HOST_VERB_FUSION: case HOST_VERB_RITUAL: return MONSTER | HAND | DECK | GRAVE | BANISHED;
    case HOST_VERB_RITUAL_MATERIAL: return MONSTER;
    case HOST_VERB_ATK: case HOST_VERB_DEF: case HOST_VERB_POSITION: case HOST_VERB_FACE_DOWN: case HOST_VERB_FACE_UP: case HOST_VERB_CONTROL:
    case HOST_VERB_RULE: case HOST_VERB_LEVEL: case HOST_VERB_ATTRIBUTE: case HOST_VERB_RACE: case HOST_VERB_SWAP: case HOST_VERB_UNION: case HOST_VERB_IMMUNE: return MONSTER;
    }
    return 0;
}

int host_end_phase;
static int answers;                    /* the program that is looked at answers an activation */

/* The effect is about a card: one that did something, or the one that did it to this card (include/host_causes.h). */
static int about_card(int when)
{
    switch (when) {
    case HOST_WHEN_THEY_ATTACK: case HOST_WHEN_THEY_SUMMON: case HOST_WHEN_WATCH_SUMMON: case HOST_WHEN_DESTROYED_BATTLE: case HOST_WHEN_DESTROYED:
    case HOST_WHEN_DESTROYED_EFFECT: case HOST_WHEN_TO_GRAVEYARD: case HOST_WHEN_LEAVES: case HOST_WHEN_BANISHED: case HOST_WHEN_DISCARDED:
    case HOST_WHEN_MILLED: case HOST_WHEN_DESTROYS: case HOST_WHEN_TARGETED: case HOST_WHEN_OTHER_DESTROYED: case HOST_WHEN_OTHER_SENT:
    case HOST_WHEN_OTHER_BANISHED: case HOST_WHEN_OTHER_ATTACKS: case HOST_WHEN_ATTACKED: case HOST_WHEN_BATTLES: case HOST_WHEN_BATTLED: case HOST_WHEN_TO_HAND: case HOST_WHEN_TO_DECK:
    case HOST_WHEN_CONTROL: case HOST_WHEN_POSITION: case HOST_WHEN_NEGATED: case HOST_WHEN_OTHER_TO_HAND: case HOST_WHEN_OTHER_TO_DECK:
    case HOST_WHEN_PLAYER_GAINS: case HOST_WHEN_PLAYER_DAMAGED: case HOST_WHEN_OTHER_BATTLES: case HOST_WHEN_OTHER_POSITION:
        return 1;
    }
    return 0;
}

/* And about another one: HOST_PICK_OTHER. */
static int other_card(int when)
{
    return when == HOST_WHEN_THEY_ATTACK || (when >= HOST_WHEN_OTHER_DESTROYED && when <= HOST_WHEN_OTHER_ATTACKS) || when == HOST_WHEN_OTHER_TO_HAND || when == HOST_WHEN_OTHER_TO_DECK
        || when == HOST_WHEN_OTHER_BATTLES || when == HOST_WHEN_OTHER_POSITION;
}

static int counter_ok(int kind) { return (kind >= 0 && kind < HOST_COUNTERS) || kind == HOST_COUNTER_ANY; }

/* The number an action takes its amount from; before: an action before this one chooses cards. */
static int of_ok(const u8 *s, int when, int before)
{
    int verb = s[0], who = s[10], stat = s[11], passive = when == HOST_WHEN_ALWAYS || when == HOST_WHEN_EQUIPPED;

    if (who == HOST_OF_NOTHING)
        return stat == 0 || (s[6] == HOST_ZONE_COUNTERS && HOST_STAT(stat) == 0 && counter_ok(HOST_STAT_KIND(stat)));
    if ((verb == HOST_VERB_COUNTER || verb == HOST_VERB_DRAW) && HOST_STAT(stat) != HOST_STAT_COUNTERS)
        return 0;
    if (HOST_STAT(stat) == HOST_STAT_COUNTERS) {
        if (!counter_ok(HOST_STAT_KIND(stat)) || who == HOST_OF_USED || who == HOST_OF_PAID || verb == HOST_VERB_LEVEL)
            return 0;
        stat = HOST_STAT_LEVEL;        /* points for each, as for a Level */
    }
    if (who > HOST_OF_OTHER || who == HOST_OF_FOE || stat > HOST_STAT_LEVEL || (who == HOST_OF_LIFE || who == HOST_OF_THEIR_LIFE || (who >= HOST_OF_BEHIND && who <= HOST_OF_EVENT)) != (stat == HOST_STAT_LIFE) || (who == HOST_OF_CARDS ? s[6] == 0 || s[6] >= HOST_ZONE_COUNTERS : s[6] != 0) || (short)rd16(s + 8) == 0)
        return 0;
    if (verb == HOST_VERB_ATK || verb == HOST_VERB_DEF || verb == HOST_VERB_LIFE || verb == HOST_VERB_LEVEL ? s[7] >> 1 > 1 : verb != HOST_VERB_DAMAGE && verb != HOST_VERB_GAIN_LP && verb != HOST_VERB_EQUIP && verb != HOST_VERB_COUNTER && verb != HOST_VERB_DRAW)
        return 0;
    if (passive && who != HOST_OF_USED && (stat == HOST_STAT_ATK || stat == HOST_STAT_DEF))    /* it would depend on itself */
        return 0;
    if (verb == HOST_VERB_LEVEL && (stat != HOST_STAT_LEVEL || s[7] >> 1 != 1))
        return 0;
    switch (who) {
    case HOST_OF_EVENT: return when == HOST_WHEN_PLAYER_GAINS || when == HOST_WHEN_PLAYER_DAMAGED || when == HOST_WHEN_DAMAGE;
    case HOST_OF_EACH: return verb == HOST_VERB_ATK || verb == HOST_VERB_DEF || verb == HOST_VERB_EQUIP;
    case HOST_OF_CHOSEN: return before;
    case HOST_OF_CULPRIT: return about_card(when);
    case HOST_OF_OTHER: return other_card(when);
    case HOST_OF_PAID: return !passive;
    }
    return 1;
}

/* The card a condition is about. */
static int about_ok(int who, int when, int before)
{
    return (who == HOST_OF_SELF && when != HOST_WHEN_EQUIPPED) || (who == HOST_OF_EACH && when != HOST_WHEN_ALWAYS && when != HOST_WHEN_ACTIVATED) || (who == HOST_OF_CHOSEN && before)
        || (who == HOST_OF_CULPRIT && about_card(when)) || (who == HOST_OF_FOE && (when == HOST_WHEN_ALWAYS || when == HOST_WHEN_EQUIPPED));      /* step_ok: for which actions */
}

static int host_filter_empty(const u8 *f)   /* nothing is asked: 20 bytes of 0, or without a highest ATK and DEF */
{
    static const u8 any[20] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0xFF, 0xFF };
    int i, set = 0;

    for (i = 0; i < 20; i++)
        set |= f[i];
    return set == 0 || memcmp(f, any, sizeof any) == 0;
}

static int step_ok(const u8 *s, int when, u32 size, int before)
{
    int verb = s[0], pick = s[2], zones = verb_zones(verb);
    int passive = when == HOST_WHEN_ALWAYS || when == HOST_WHEN_EQUIPPED;
    int amount = (short)rd16(s + 8);

    if (verb < 1 || (verb > HOST_VERB_LAST && (verb < HOST_VERB_NOTHING || verb > HOST_VERB_END)) || s[1] > HOST_SIDE_BOTH || pick > HOST_PICK_OTHER || s[3] > 5 || s[5] > HOST_SIDE_BOTH
        || (s[6] > HOST_ZONE_COUNTERS && s[6] != HOST_PER_USED && (s[6] > HOST_PER_LINK || passive || (s[6] == HOST_PER_CHOSEN && !before))) || s[7] > 7 || (s[4] & ~zones) != 0 || !filter_ok(s + 16) || !filter_ok(s + 36)
        || amount < -10000 || amount > 10000 || !of_ok(s, when, before) || s[62] > 20 || s[63] > 1 || (rd32(s + 56) != 0 && !text_ok(rd32(s + 56), size)))
        return 0;
    if (s[88] > HOST_LATER_STANDBY || (s[88] != 0 && (passive || (verb >= HOST_VERB_DESTROY && verb <= HOST_VERB_SUMMON ? pick != HOST_PICK_SELF && pick != HOST_PICK_CULPRIT && pick != HOST_PICK_CHOSEN && pick != HOST_PICK_OTHER
        : verb != HOST_VERB_DAMAGE && verb != HOST_VERB_GAIN_LP && verb != HOST_VERB_DRAW))))
        return 0;
    if (s[86] > (verb == HOST_VERB_SUMMON ? HOST_STEP_IGNORE : 0) || s[87] > (verb == HOST_VERB_FUSION || verb == HOST_VERB_RITUAL ? HOST_CONSUME_DECK : 0) || s[87] == HOST_CONSUME_GRAVEYARD || (s[84] == 0 && (s[85] & 1)) || s[89] > (pick == HOST_PICK_CHOOSE && verb >= HOST_VERB_DESTROY && (s[3] > 1 || s[HOST_STEP_NUMBER])) || (s[84] != 0 && (!about_ok(s[84], when, before) || !filter_ok(s + 64))))
        return 0;
    if (s[HOST_STEP_NUMBER] > 1 || (s[HOST_STEP_NUMBER] && (passive || s[6] == 0 || s[6] == HOST_PER_LINK || s[3] == 0 || (pick != HOST_PICK_CHOOSE && pick != HOST_PICK_RANDOM) || s[88] != 0
            || (verb != HOST_VERB_CHOOSE && verb != HOST_VERB_DISCARD && verb != HOST_VERB_REVEAL && verb != HOST_VERB_TOKEN && (verb < HOST_VERB_DESTROY || verb > HOST_VERB_SUMMON) && verb != HOST_VERB_POSITION
                && verb != HOST_VERB_FACE_DOWN && verb != HOST_VERB_FACE_UP && verb != HOST_VERB_CONTROL && verb != HOST_VERB_PLACE))))
        return 0;
    if (HOST_RANK(s + 16) && (passive || pick > HOST_PICK_RANDOM))
        return 0;
    if (s[HOST_STEP_EXCEPT] != 0 && verb != HOST_VERB_FORBID && !(verb == HOST_VERB_IMMUNE && s[HOST_STEP_EXCEPT] == 1 && !host_filter_empty(s + 36)))
        return 0;
    if (s[HOST_STEP_MAYBE] > 1)
        return 0;
    if (s[HOST_STEP_LINK] > HOST_LINK_LAST || (s[HOST_STEP_LINK] != 0 && (passive || pick == HOST_PICK_SELF)))
        return 0;
    if (when == HOST_WHEN_OWN_SUMMON || verb == HOST_VERB_COMES)
        return when == HOST_WHEN_OWN_SUMMON && verb == HOST_VERB_COMES && s[HOST_COMES_ALONE] <= 1;
    switch (verb) {                    /* they hold for a player: as long as the card is there, or in this turn */
    case HOST_VERB_DAMAGE_RULE:
        return when != HOST_WHEN_EQUIPPED && s[12] >= HOST_DAMAGE_NONE && s[12] <= HOST_DAMAGE_TURN && s[13] <= HOST_BY_GAIN;
    case HOST_VERB_MORE_SUMMONS:
        return when != HOST_WHEN_EQUIPPED && amount >= 1 && amount <= 5;
    case HOST_VERB_OPEN_HAND:
        return when == HOST_WHEN_ALWAYS;
    case HOST_VERB_DECLARE:
        return !passive && s[1] != HOST_SIDE_BOTH && s[12] >= HOST_DECLARE_RACE && s[12] <= HOST_DECLARE_LAST;
    case HOST_VERB_EXCAVATE:
        return !passive && s[1] != HOST_SIDE_BOTH && amount > 0 && amount <= 60 && s[13] <= 1 && s[4] == HOST_ZONE_DECK && pick == HOST_PICK_ALL;
    case HOST_VERB_HAND_LIMIT:
        return when == HOST_WHEN_ALWAYS && amount >= 0 && amount <= 60;
    case HOST_VERB_DRAW_MORE:
        return when == HOST_WHEN_ALWAYS && amount >= 1 && amount <= 5;
    case HOST_VERB_BANISH_INSTEAD:
        return when == HOST_WHEN_ALWAYS;
    case HOST_VERB_TRIBUTES:           /* of itself in the hand, or of others in a hand */
        return when == HOST_WHEN_ALWAYS && (pick == HOST_PICK_SELF || (pick == HOST_PICK_ALL && s[4] == HOST_ZONE_HAND)) && s[7] >> 1 <= 1 && !(s[7] & 1) && amount >= !(s[7] >> 1) && amount <= 3
            && s[HOST_TRIBUTES_ONLY] <= 1 && s[HOST_TRIBUTES_NOT_SET] <= 1 && (rd32(s + 56) == 0 || text_ok(rd32(s + 56), size));
    case HOST_VERB_TWO_TRIBUTES:
        return when == HOST_WHEN_ALWAYS && pick == HOST_PICK_SELF;
    case HOST_VERB_NAME:               /* its own, where it says; or that of a monster of the field, given, or of a card chosen before */
        return passive ? when == HOST_WHEN_ALWAYS && pick == HOST_PICK_SELF && s[12] >= 1 && s[12] <= (HOST_NAME_FIELD | HOST_NAME_GRAVEYARD) && s[13] == 0 && rd16(s + 52) != 0
            : s[12] == 0 && s[13] <= 1 && (s[13] ? before : rd16(s + 52) != 0) && (pick == HOST_PICK_SELF || pick > HOST_PICK_RANDOM || s[4] == HOST_ZONE_MONSTER);
    case HOST_VERB_ONE_KIND:
        return when == HOST_WHEN_ALWAYS && (s[12] == 1 || s[12] == 2);
    case HOST_VERB_BLOCK:
        return !passive && amount >= 1 && amount <= 5 && (s[4] == HOST_ZONE_MONSTER || s[4] == HOST_ZONE_SPELL_TRAP);
    case HOST_VERB_WAKE:
        return !passive && (pick != HOST_PICK_SELF || when == HOST_WHEN_MANUAL);
    case HOST_VERB_RITUAL_MATERIAL:
        return when == HOST_WHEN_ALWAYS && pick == HOST_PICK_SELF && (s[12] == HOST_MATERIAL_WHOLE || s[12] == HOST_MATERIAL_GRAVEYARD);
    case HOST_VERB_SUMMON_IF:
        return when == HOST_WHEN_ALWAYS && pick == HOST_PICK_SELF && rd16(s + 12) != 0 && (rd16(s + 12) & ~(1 << HOST_FORBID_SPECIAL_SUMMON | 1 << HOST_FORBID_NORMAL_SUMMON)) == 0;
    case HOST_VERB_PERISH:
        return when == HOST_WHEN_ALWAYS && pick == HOST_PICK_SELF;
    case HOST_VERB_PAY:
        return !passive && amount > 0 && s[1] == HOST_SIDE_SELF;
    case HOST_VERB_FORBID:
        return when != HOST_WHEN_EQUIPPED && rd32(s + 12) != 0 && rd32(s + 12) >> HOST_FORBIDS == 0 && !(passive ? rd32(s + 12) >> HOST_FORBID_TURN & 1 : rd32(s + 12) >> HOST_FORBID_DECK_TO_HAND) && s[HOST_STEP_EXCEPT] <= 1
            && (s[HOST_STEP_TURNS] == 0 || (s[HOST_STEP_TURNS] == HOST_TURNS_BATTLE && !passive && !(s[7] & 1)))
            && (host_filter_empty(s + 16) ? s[HOST_STEP_EXCEPT] == 0 : passive && ((rd32(s + 12) & ~HOST_FORBID_SUMMONS) == 0 || (rd32(s + 12) & ~HOST_FORBID_CARDS) == 0));
    case HOST_VERB_WIN:
        return !passive && s[1] != HOST_SIDE_BOTH;
    }
    if (s[HOST_STEP_TURNS] == HOST_TURNS_BATTLE ? verb == HOST_VERB_COPY || verb == HOST_VERB_GIVE || (s[7] & 1) : s[HOST_STEP_TURNS] > 2)
        return 0;
    if ((s[HOST_STEP_TURNS] != 0 && (passive || (s[7] & 1) || !((verb >= HOST_VERB_ATK && verb <= HOST_VERB_DEF) || verb == HOST_VERB_RULE || verb == HOST_VERB_COPY || verb == HOST_VERB_GIVE || verb == HOST_VERB_SWAP_STATS || (verb >= HOST_VERB_DISABLE && verb <= HOST_VERB_RACE)))))
        return 0;
    if (s[90] > HOST_ROLE_DIRECT || (s[90] != 0 && s[84] != HOST_OF_FOE))
        return 0;
    if (s[84] == HOST_OF_FOE && !(passive && (verb == HOST_VERB_ATK || verb == HOST_VERB_DEF || verb == HOST_VERB_RULE || verb == HOST_VERB_BATTLE_DAMAGE)))
        return 0;
    if (passive && (verb == HOST_VERB_BATTLE_DAMAGE ? s[12] >= HOST_DAMAGE_NONE && s[12] <= HOST_DAMAGE_REFLECT && s[13] <= 1 : verb == HOST_VERB_ATTACK_COST && s[12] <= 1 && (s[12] ? amount == 0 : amount > 0)))
        return when == HOST_WHEN_EQUIPPED ? pick == HOST_PICK_EQUIPPED : pick == HOST_PICK_SELF || (pick == HOST_PICK_ALL && s[4] != 0);
    if (passive && verb == HOST_VERB_USE)
        return s[12] >= 1 && s[12] <= HOST_USE_ANY && s[13] <= HOST_USE_ALONE && (s[13] != 0 || !host_filter_empty(s + 36))
            && (when == HOST_WHEN_EQUIPPED ? pick == HOST_PICK_EQUIPPED : pick == HOST_PICK_SELF || (pick == HOST_PICK_ALL && s[4] != 0));
    if (passive && verb == HOST_VERB_CONTROL)
        return when == HOST_WHEN_EQUIPPED && pick == HOST_PICK_EQUIPPED;
    if (passive)
        return (verb == HOST_VERB_ATK || verb == HOST_VERB_DEF || verb == HOST_VERB_RULE || verb == HOST_VERB_IMMUNE || verb == HOST_VERB_DISABLE || verb == HOST_VERB_LEVEL || verb == HOST_VERB_SWAP_STATS
                || (verb == HOST_VERB_ATTRIBUTE && s[61] >= 1 && (s[61] <= 7 || s[61] == HOST_IS_DECLARED)) || (verb == HOST_VERB_RACE && s[61] >= 1 && (s[61] <= 21 || s[61] == HOST_IS_DECLARED)))
            && (when == HOST_WHEN_EQUIPPED ? pick == HOST_PICK_EQUIPPED : pick == HOST_PICK_SELF || pick == HOST_PICK_ALL)
            && s[7] >> 1 <= (verb == HOST_VERB_LEVEL) && (verb == HOST_VERB_LEVEL ? amount >= -12 && amount <= 12 && amount != 0 : verb == HOST_VERB_DISABLE || verb == HOST_VERB_ATTRIBUTE || verb == HOST_VERB_RACE || verb == HOST_VERB_SWAP_STATS
                || (verb == HOST_VERB_RULE ? rd32(s + 12) != 0 && RULES_FIT(rd32(s + 12)) : verb == HOST_VERB_IMMUNE || amount != 0));
    switch (verb) {
    case HOST_VERB_RULE:
        if (rd32(s + 12) == 0 || !RULES_FIT(rd32(s + 12)))
            return 0;
        break;
    case HOST_VERB_NEGATE:
        return answers;
    case HOST_VERB_FUSION:
        return pick == HOST_PICK_CHOOSE && s[4] != 0 && s[12] == 0 && (s[13] & ~(HOST_OF_BOTH_FIELDS | HOST_WITH_ITSELF | HOST_WITHOUT_SPELL)) == 0;
    case HOST_VERB_RITUAL:             /* the plain one, or with rules of its own */
        return s[4] == 0 ? when == HOST_WHEN_ACTIVATED && s[12] == 0 && s[13] == 0 && s[87] == 0
            : pick == HOST_PICK_CHOOSE && !passive && s[12] != 0 && (s[12] & ~(HOST_ZONE_HAND | HOST_ZONE_DECK | HOST_ZONE_GRAVEYARD | HOST_ZONE_BANISHED)) == 0 && s[13] <= (HOST_BY_LEVEL_EXACT | HOST_OF_BOTH_FIELDS | HOST_WITH_ITSELF);
    case HOST_VERB_BATTLE_DAMAGE: case HOST_VERB_ATTACK_COST: case HOST_VERB_USE:
        return 0;
    case HOST_VERB_ATTACK_PLAYER:
        return when == HOST_WHEN_THEY_ATTACK || when == HOST_WHEN_OTHER_ATTACKS || when == HOST_WHEN_ATTACKED;
    case HOST_VERB_RETARGET:
        if ((when != HOST_WHEN_THEY_ATTACK && when != HOST_WHEN_OTHER_ATTACKS && when != HOST_WHEN_ATTACKED) || (pick != HOST_PICK_CHOOSE && pick != HOST_PICK_RANDOM && pick != HOST_PICK_SELF) || s[3] > 1)
            return 0;
        break;
    case HOST_VERB_NEGATE_ATTACK:
        return when == HOST_WHEN_THEY_ATTACK || when == HOST_WHEN_OTHER_ATTACKS || when == HOST_WHEN_ATTACKED;
    case HOST_VERB_NEGATE_SUMMON:
        return when == HOST_WHEN_THEY_TRY;
    case HOST_VERB_END_BATTLE: case HOST_VERB_LOOK_HAND: case HOST_VERB_NOTHING:
        return 1;
    case HOST_VERB_DAMAGE: case HOST_VERB_GAIN_LP: case HOST_VERB_DRAW: case HOST_VERB_MILL:
        return amount > 0;
    case HOST_VERB_IMMUNE:
        return 0;
    case HOST_VERB_UNION:
        return when == HOST_WHEN_MANUAL && pick == HOST_PICK_CHOOSE && s[1] == HOST_SIDE_SELF && s[3] == 1 && s[4] == HOST_ZONE_MONSTER && s[60] == 0;
    case HOST_VERB_ATTACH:
        return when == HOST_WHEN_ACTIVATED && pick == HOST_PICK_CHOOSE && s[3] == 1 && (s[4] == HOST_ZONE_MONSTER || s[4] == HOST_ZONE_GRAVEYARD) && (s[60] & ~HOST_STEP_DEFENSE) == 0;
    case HOST_VERB_WEAR:
        return !passive && (pick == HOST_PICK_CHOOSE ? s[3] == 1 && s[4] != 0 : pick == HOST_PICK_CHOSEN || pick == HOST_PICK_CULPRIT || pick == HOST_PICK_OTHER || pick == HOST_PICK_RANDOM);
    case HOST_VERB_AGAIN:
        return when == HOST_WHEN_ACTIVATED || (when >= HOST_WHEN_THEY_ATTACK && when <= HOST_WHEN_THEY_ACTIVATE) || when == HOST_WHEN_THEY_TRY || when >= HOST_WHEN_OTHER_DESTROYED;
    case HOST_VERB_THROW: case HOST_VERB_GIVE:
        return !passive;
    case HOST_VERB_COPY:
        return !passive && (pick == HOST_PICK_CHOOSE || pick == HOST_PICK_RANDOM ? s[3] == 1 && s[4] != 0 : pick == HOST_PICK_CHOSEN);
    case HOST_VERB_LAY:
        return !passive && (pick == HOST_PICK_SELF || pick == HOST_PICK_CHOSEN || pick == HOST_PICK_CULPRIT || pick == HOST_PICK_OTHER || s[4] != 0);
    case HOST_VERB_LIFE:
        return s[7] >> 1 >= 1 && (s[7] >> 1 > 1 || amount > 0);
    case HOST_VERB_CHOOSE:
        if (pick > HOST_PICK_RANDOM)
            return 0;
        break;
    case HOST_VERB_LOOK_DECK: case HOST_VERB_ORDER:
        return amount > 0 && amount <= 10;
    case HOST_VERB_BECOMES:
        return s[61] >= 1 && s[61] <= 7 && s[12] >= 1 && s[12] <= 21 && s[13] >= 1 && s[13] <= 12 && amount >= 0 && rd16(s + 14) <= 10000;
    case HOST_VERB_TOKEN:
        return s[3] >= 1 && s[61] >= 1 && s[61] <= 7 && s[12] >= 1 && s[12] <= 21 && s[13] >= 1 && s[13] <= 12 && amount >= 0 && rd16(s + 14) <= 10000;
    case HOST_VERB_ATK: case HOST_VERB_DEF:
        if (amount == 0 && s[7] >> 1 == 0)
            return 0;
        break;
    case HOST_VERB_LEVEL:
        if (amount == 0 || amount < -12 || amount > 12 || s[7] >> 1 > 1 || (s[7] >> 1 == 1 && amount < 1))
            return 0;
        break;
    case HOST_VERB_ATTRIBUTE:
        if (s[61] < 1 || (s[61] > 7 && s[61] != HOST_IS_DECLARED))
            return 0;
        break;
    case HOST_VERB_RACE:
        if (s[61] < 1 || (s[61] > 20 && s[61] != HOST_IS_DECLARED))
            return 0;
        break;
    case HOST_VERB_COUNTER:
        if (amount == 0 || amount < -99 || amount > 99 || !counter_ok(s[12]) || (s[12] == HOST_COUNTER_ANY && amount > 0) || s[13] > 1)
            return 0;
        break;
    }
    if (pick == HOST_PICK_CHOSEN)
        return before && s[4] != 0;
    if (pick == HOST_PICK_USED)
        return s[4] != 0 && (s[4] & (HOST_ZONE_MONSTER | HOST_ZONE_SPELL_TRAP)) == 0 && (verb == HOST_VERB_TO_HAND || verb == HOST_VERB_TO_DECK || verb == HOST_VERB_SUMMON || verb == HOST_VERB_BANISH);
    if (pick == HOST_PICK_EQUIPPED)
        return (zones & HOST_ZONE_MONSTER) != 0;
    if (pick == HOST_PICK_CULPRIT)
        return about_card(when) || when == HOST_WHEN_SPELL;
    if (pick == HOST_PICK_OTHER)
        return other_card(when);
    if (pick == HOST_PICK_CHOOSE || pick == HOST_PICK_RANDOM)
        return s[3] >= 1 && s[4] != 0;
    return pick == HOST_PICK_ALL ? s[4] != 0 : pick == HOST_PICK_SELF && verb != HOST_VERB_SWAP && verb != HOST_VERB_EQUIP;
}

/* A script written by hand: 31, kind of card, u16 names, u32 length, 64 bytes with its name, the text and a 0, then the names:
   what it is, u16 number, text with a 0. */
static int script_ok(u32 off, u32 size)
{
    const u8 *g = file + off;
    u32 at, i;

    if (size - off < 74 || g[1] > HOST_CARD_TRAP || g[71] != 0 || rd32(g + 4) > size || size - off - 72 <= rd32(g + 4) || g[72 + rd32(g + 4)] != 0)
        return 0;
    at = off + 72 + rd32(g + 4) + 1;
    for (i = 0; i < rd16(g + 2); i++) {
        for (at += 3; at < size && file[at] != 0; at++)
            ;
        if (at++ >= size)
            return 0;
    }
    return 1;
}

static int waits(int when)             /* a moment that a card in the hand or the Graveyard can wait for */
{
    return when == HOST_WHEN_WATCH_SUMMON || when == HOST_WHEN_SPELL || when == HOST_WHEN_STANDBY || when == HOST_WHEN_END_PHASE || when == HOST_WHEN_BATTLE_END || when == HOST_WHEN_DRAW_PHASE || (when >= HOST_WHEN_OTHER_DESTROYED && when <= HOST_WHEN_PLAYER_DAMAGED) || when == HOST_WHEN_OTHER_TO_HAND || when == HOST_WHEN_OTHER_TO_DECK || (when >= HOST_WHEN_OTHER_BATTLES && when <= HOST_WHEN_CHAIN_OVER);
}

static int cost_ok(int kind, int n, int when)
{
    if (kind < 1 || kind > HOST_COSTS || (n == 0 && kind != HOST_COST_TRIBUTE_SELF && kind != HOST_COST_HALF_LIFE && kind < HOST_COST_BANISH_SELF))
        return 0;
    if (when == HOST_WHEN_OWN_SUMMON && (kind == HOST_COST_COUNTERS || (kind >= HOST_COST_BANISH_SELF && kind <= HOST_COST_SEND_SELF)))
        return 0;                      /* it is not on the field */
    return kind != HOST_COST_TRIBUTE_SELF || when == HOST_WHEN_MANUAL || waits(when);
}

/* Where an event comes from: the block, the zones it goes to, and the filters of the card that did it and of those used (include/host_cards.h). */
static int cause_ok(const u8 *b, int to, const u8 *doer, const u8 *used)
{
    return b[0] <= 3 && b[1] <= 63 && b[2] <= 127 && b[3] <= 63 && to <= 127 && filter_ok(doer) && filter_ok(used);
}

/* The conditions and costs after the actions (include/host_cards.h). */
static int clauses_ok(const u8 *g, u32 size, int when)
{
    const u8 *c = g + HOST_PROGRAM_HEAD + g[2] * HOST_PROGRAM_STEP;
    int i;

    for (i = 0; i < g[90]; i++, c += HOST_CLAUSE) {
        if (c[0] < 1 || c[0] > HOST_IFS || c[2] > (c[0] == HOST_IF_COMPARE ? 2 : 1) || c[3] > 127 || c[8] > 1 || !filter_ok(c + 16) || (c[0] == HOST_IF_CARD && !about_ok(c[1], when, 0))
            || (c[0] != HOST_IF_CARD && c[1] > (c[0] == HOST_IF_DID || c[0] == HOST_IF_BATTLE || c[0] == HOST_IF_COUNTERS ? 3 : HOST_SIDE_BOTH)) || (c[0] == HOST_IF_COUNTERS && !counter_ok(c[3])) || (c[0] == HOST_IF_BATTLE && c[3] > HOST_ROLE_DIRECT) || (c[0] == HOST_IF_PHASE && (c[3] == 0 || c[3] > 63)))
            return 0;
        if (!cause_ok(c + 36, c[40], c + 44, c + 64))
            return 0;
        if (c[0] == HOST_IF_DID && (c[7] > HOST_IN_STAY || c[6] < 1 || c[6] > HOST_DID_END || (c[6] > HOST_DID_CARDS && c[6] < HOST_DID_GAINED) || (c[1] == 3 && c[6] > HOST_DID_CARDS)))
            return 0;
    }
    for (i = 0; i < g[91]; i++, c += HOST_CLAUSE)
        if (!(c[0] == HOST_COST_COUNTERS && c[1] != 0 ? rd16(c + 4) != 0 : cost_ok(c[0], rd16(c + 4), when)) || (c[0] == HOST_COST_COUNTERS ? c[1] > 3 || c[2] != 0 || !counter_ok(c[3]) : c[0] == HOST_COST_MOVE ? c[1] > HOST_SIDE_BOTH || c[2] > HOST_TO_LAST || c[3] == 0 || c[3] > 127 || (c[2] == HOST_TO_TRIBUTE && c[3] != HOST_ZONE_MONSTER) : (c[1] | c[2] | c[3]) != 0) || c[8] > 1 || c[9] > 1 || (rd32(c + 12) != 0 && !text_ok(rd32(c + 12), size)) || !filter_ok(c + 16))
            return 0;
    return 1;
}

/* g: a program of `room` bytes, in a file of `size` bytes. */
static int program_good(const u8 *g, u32 room, u32 size, int spell)
{
    int when = g[0], i, n = g[2], before = 0;

    if (HOST_PROGRAM_STATE(g) == HOST_PROGRAM_GIVEN)
        spell = 0;                     /* it is a monster that has the effect */

    if (when < 1 || when > HOST_WHEN_END || when == HOST_WHEN_LAST + 1 || when == HOST_WHEN_BORROWED || (g[1] & ~(3 | HOST_PROGRAM_NO_LIMIT | HOST_PROGRAM_HAND | HOST_PROGRAM_GRAVE | HOST_PROGRAM_ANSWER | HOST_PROGRAM_IN_TIME)) || ((g[1] & HOST_PROGRAM_IN_TIME) && (!(g[1] & 1) || when == HOST_WHEN_MANUAL)) || n < 1 || n > HOST_PROGRAM_STEPS
        || g[90] > HOST_CLAUSES || g[91] > HOST_CLAUSES || room < (u32)(HOST_PROGRAM_HEAD + n * HOST_PROGRAM_STEP + (g[90] + g[91]) * HOST_CLAUSE)
        || (g[3] >= HOST_COST_MOVE && g[3] != HOST_COST_LIST) || (g[3] == HOST_COST_LIST) != (g[91] != 0) || (g[6] > HOST_IF_CARD && g[6] != HOST_IF_LIST) || (g[6] == HOST_IF_LIST) != (g[90] != 0) || !clauses_ok(g, size, when) || (g[6] == HOST_IF_CARD ? !about_ok(g[7], when, 0) : g[7] > HOST_SIDE_BOTH) || g[64] > HOST_LIMIT_DUEL || (when == HOST_WHEN_INSTEAD ? (g[65] & ~HOST_BY_OTHER) > HOST_BY_EFFECTS : g[65] != HOST_BY_ANY) || !filter_ok(g + 66) || !cause_ok(g + HOST_CAUSE_BLOCK, g[HOST_CAUSE_TO], g + HOST_CAUSE_DOER, g + HOST_CAUSE_USED)
        || g[8] > 1 || g[9] > 127 || g[60] > HOST_SIDE_BOTH || g[61] > HOST_THEY_CHOOSE || (rd32(g + 56) != 0 && !text_ok(rd32(g + 56), size)) || g[12] > 2 || g[13] > 6 || g[HOST_LUCK_EACH] > (g[12] == 1 ? 3 : g[12] == 2) || (g[HOST_LUCK_EACH] && (g[61] || g[13])) || !filter_ok(g + 16) || !filter_ok(g + 36))
        return 0;
    if ((g[1] & ~(1 | HOST_PROGRAM_IN_TIME)) && when != HOST_WHEN_MANUAL && (!waits(when) || (g[1] & (2 | HOST_PROGRAM_NO_LIMIT))))
        return 0;
    if ((g[1] & HOST_PROGRAM_ANSWER) && (!spell || when < HOST_WHEN_OTHER_DESTROYED || when == HOST_WHEN_OTHER_ATTACKS || (g[1] & (3 | HOST_PROGRAM_GRAVE))))
        return 0;
    answers = when == HOST_WHEN_THEY_ACTIVATE || (when == HOST_WHEN_MANUAL && g[15] == HOST_WHEN_THEY_ACTIVATE);
    if ((g[15] != 0 && (when != HOST_WHEN_MANUAL || !(g[1] & 2) || g[15] < HOST_WHEN_THEY_ATTACK || g[15] > HOST_WHEN_THEY_ACTIVATE)) || g[HOST_PROGRAM_AIMS] > (answers ? HOST_AIMS_LAST : when == HOST_WHEN_THEY_ATTACK || when == HOST_WHEN_OTHER_ATTACKS ? HOST_AIMS_PLAYER : 0)
        || (g[HOST_PROGRAM_WAS_SET] > 15 && (HOST_PROGRAM_GROUP(g) == 0 || when == HOST_WHEN_ALWAYS || when == HOST_WHEN_EQUIPPED || when == HOST_WHEN_OWN_SUMMON || when == HOST_WHEN_INSTEAD))
        || (HOST_PROGRAM_STATE(g) != HOST_PROGRAM_GIVEN && HOST_PROGRAM_STATE(g) > (when == HOST_WHEN_DESTROYED && spell))
        || (HOST_PROGRAM_STATE(g) == HOST_PROGRAM_GIVEN && ((g[1] & ~(1 | HOST_PROGRAM_IN_TIME)) || when == HOST_WHEN_MANUAL || when == HOST_WHEN_OWN_SUMMON || when == HOST_WHEN_EQUIPPED || when == HOST_WHEN_INSTEAD)) || (g[HOST_PROGRAM_DOES] != 0 && !answers))
        return 0;
    if ((g[1] & HOST_PROGRAM_BANISHED) == HOST_PROGRAM_BANISHED ? when == HOST_WHEN_MANUAL : (g[1] & HOST_PROGRAM_HAND ? spell : 0) || ((g[1] & HOST_PROGRAM_GRAVE) && (g[1] & 2)))
        return 0;
    switch (when) {
    case HOST_WHEN_ACTIVATED: case HOST_WHEN_THEY_ATTACK: case HOST_WHEN_THEY_SUMMON: case HOST_WHEN_THEY_ACTIVATE:
    case HOST_WHEN_THEY_TRY:
        if (!spell)
            return 0;
        break;
    case HOST_WHEN_EQUIPPED:           /* an Equip Spell, or a Union */
        break;
    case HOST_WHEN_INSTEAD:
        if (spell && !(g[65] & HOST_BY_OTHER))
            return 0;
        break;
    case HOST_WHEN_BATTLE_END: case HOST_WHEN_DRAW_PHASE:
    case HOST_WHEN_ALWAYS: case HOST_WHEN_MANUAL: case HOST_WHEN_STANDBY: case HOST_WHEN_END_PHASE: case HOST_WHEN_WATCH_SUMMON: case HOST_WHEN_SPELL:
    case HOST_WHEN_OTHER_DESTROYED: case HOST_WHEN_OTHER_SENT: case HOST_WHEN_OTHER_BANISHED: case HOST_WHEN_OTHER_ATTACKS:
    case HOST_WHEN_OTHER_TO_HAND: case HOST_WHEN_OTHER_TO_DECK: case HOST_WHEN_PLAYER_DRAWS: case HOST_WHEN_PLAYER_GAINS: case HOST_WHEN_PLAYER_DAMAGED:
    case HOST_WHEN_OTHER_BATTLES: case HOST_WHEN_OTHER_POSITION: case HOST_WHEN_CHAIN_OVER:
    case HOST_WHEN_BATTLES: case HOST_WHEN_BATTLED: case HOST_WHEN_ATTACKS: case HOST_WHEN_DAMAGE: case HOST_WHEN_DESTROYS:             /* of an Equip Spell: its monster does it */
    case HOST_WHEN_TO_GRAVEYARD: case HOST_WHEN_DESTROYED: case HOST_WHEN_DESTROYED_EFFECT: case HOST_WHEN_LEAVES:
        break;                         /* a monster, or a card that stays on the field */
    default:
        if (spell)
            return 0;
    }
    if (when == HOST_WHEN_OWN_SUMMON && (n != 1 || (g[1] | g[12] | g[61]) != 0))
        return 0;
    if (when == HOST_WHEN_DRAW_PHASE && (!(g[1] & 1) || g[60] != 0)) /* it is a choice, in his own turn */
        return 0;
    if ((when == HOST_WHEN_ALWAYS || when == HOST_WHEN_EQUIPPED) && (g[3] != HOST_COST_NONE || g[64] != 0))
        return 0;
    if (g[3] != HOST_COST_NONE && g[3] != HOST_COST_LIST && !cost_ok(g[3], rd16(g + 4), when))
        return 0;
    for (i = 0; i < n; i++) {
        const u8 *s = g + HOST_PROGRAM_HEAD + i * HOST_PROGRAM_STEP;

        if (!step_ok(s, when, size, before) || (HOST_STEP_RESULTS(s) && g[HOST_LUCK_EACH] == 0) || (s[0] == HOST_VERB_UNION && (n != 1 || spell)) || (s[0] == HOST_VERB_ATTACH && (i != 0 || g[61] != 0 || g[12] != 0))
            || (s[2] == HOST_PICK_EQUIPPED && !spell && when != HOST_WHEN_EQUIPPED))
            return 0;
        if (s[2] <= HOST_PICK_RANDOM && s[4] != 0 && g[61] == 0)
            before = 1;
    }
    return 1;
}

static int program_ok(u32 off, u32 size, int spell)
{
    if (off == 0)
        return 1;
    if (off < HEADER_BYTES || off & 3 || off > size || size - off < 34)
        return 0;
    if (file[off] == HOST_WHEN_SCRIPT)
        return script_ok(off, size);
    return size - off >= HOST_PROGRAM_HEAD && program_good(file + off, size - off, size, spell);
}

int host_program_good(const unsigned char *g, int bytes, int spell)
{
    return bytes >= HOST_PROGRAM_HEAD && program_good(g, (u32)bytes, 0, spell);
}

unsigned int host_text_offset(const unsigned short *text)
{
    return (unsigned int)((const u8 *)text - file);          /* before the file too: added to it again in 32 bits */
}

static int named_ok(int n)             /* a card of the player (slot + 1) or of the game, 0 = none */
{
    return n <= HOST_CARDS_MAX || (n >= FIRST_ID && n < GAME_ID_END);
}

/* The cards the text of a card names: how many at 110, a 16th of where they are at 126. */
static int names_ok(const u8 *r, u32 size)
{
    int n = rd16(r + 110), k;
    u32 at = rd16(r + 126) * 16;

    if (n > HOST_NAMES_MAX || (n != 0 && !block_ok(at, 2 * n, size)))
        return 0;
    for (k = 0; k < n; k++)
        if (!named_ok(rd16(file + at + 2 * k)))
            return 0;
    return 1;
}

/* The part of a record about the kind of the card and its Summons. */
static int summoning_ok(const u8 *r)
{
    int i;

    if (r[56] > HOST_CARD_TRAP || r[57] > 6 || ((r[58] & ~(HOST_EXCLUSIVE | HOST_SUBSTITUTES)) > (HOST_NO_NORMAL | HOST_RESTRICTED) && r[58] != HOST_IS_TOKEN)
        || ((r[58] & (HOST_EXCLUSIVE | HOST_SUBSTITUTES)) && r[56] != HOST_CARD_FUSION) || r[59] > HOST_WAY_EXTRA || r[60] > HOST_CONSUME_DECK
        || r[61] > MATERIALS_MAX || (r[59] != HOST_WAY_NONE && (r[60] == 0 || (r[61] == 0 && r[62] == 0)))
        || r[63] > 7 || r[108] > 3 || r[109] > HOST_CLASS_GEMINI || (r[109] != 0 && r[56] != HOST_CARD_MAIN) || !RULES_FIT(rd32(r + 116))
        || (r[56] == HOST_CARD_TRAP && (rd32(r + 116) & ~(1u << HOST_RULE_FROM_HAND | 1u << HOST_RULE_SET_TURN)) != 0)
        || r[62] > HOST_WAY_TOON_WORLD || (r[62] != 0 && r[59] != HOST_WAY_HAND))
        return 0;
    if (r[58] == HOST_IS_TOKEN && (r[56] != HOST_CARD_MAIN || r[59] != HOST_WAY_NONE))
        return 0;
    if (r[56] >= HOST_CARD_SPELL)
        return r[1] == 0 && r[2] == 19 + r[56] && r[3] == 5 + r[56] && r[58] == 0 && r[59] == 0 && r[61] == 0;
    for (i = 0; i < r[61]; i++) {
        const u8 *m = r + 64 + 8 * i;

        if (m[0] > 7 || !attribute_ok(m[1]) || !set_ok(m[2], 21) || m[3] > 12 || m[4] > 12 || !set_ok(m[5], ARCHETYPES)
            || (rd16(m + 6) > HOST_CARDS_MAX && (rd16(m + 6) < FIRST_ID || rd16(m + 6) >= GAME_ID_END)))
            return 0;
    }
    return r[1] >= 1 && r[1] <= 12 && r[2] >= 1 && r[2] <= 21 && r[3] >= 1 && r[3] <= 7 && r[57] == 0;
}

/* Reads the masks and lists of a file of version 28; without them none is known. */
static int sets_ok(const u8 *at)
{
    int i, k;

    memset(masks, 0, sizeof masks);
    memset(lists, 0, sizeof lists);
    if (at == 0)
        return 1;
    for (i = 0; i < MASKS; i++)
        masks[i] = rd32(at + 4 * i);
    for (i = 0; i < LISTS; i++)
        for (k = 0; k < HOST_LIST_CARDS; k++) {
            lists[i][k] = rd16(at + 4 * MASKS + 2 * (HOST_LIST_CARDS * i + k));
            if (!named_ok(lists[i][k]))
                return 0;
        }
    return masks[0] == 0;
}

static const char *problem(u32 size)
{
    u32 n, i, k, sets, last;
    static u8 used[HOST_CARDS_MAX];

    if (size < HEADER_BYTES || memcmp(file, "TFGC", 4) != 0)
        return "not a card file";
    if (rd32(file + 4) != 33 && rd32(file + 4) != 34)
        return "made for another version";
    sets = rd32(file + 4) == 34;
    memset(used, 0, sizeof used);
    n = rd32(file + 8);
    if (n < 1 || n > HOST_CARDS_MAX || size < HEADER_BYTES + n * RECORD_BYTES + 4 * ARCHETYPES + (sets ? SETS_BYTES : 0))
        return "wrong number of cards";
    if (!sets_ok(sets ? file + HEADER_BYTES + n * RECORD_BYTES + 4 * ARCHETYPES : 0))
        return "wrong lists";
    for (i = 0; i < ARCHETYPES; i++)
        if (!archetype_ok(rd32(file + HEADER_BYTES + n * RECORD_BYTES + 4 * i), size))
            return "wrong archetype";
    for (i = last = 0; i < n; i++)
        if (SLOT(file + HEADER_BYTES + i * RECORD_BYTES) > last)
            last = SLOT(file + HEADER_BYTES + i * RECORD_BYTES);
    if (last >= HOST_CARDS_MAX)
        return "wrong slot";
    if (!block_ok(rd32(file + 12), (last / HOST_CARDS_TILES + 1) * ATLAS_STEP, size))
        return "wrong small pictures";
    for (i = 0; i < n; i++) {
        const u8 *r = file + HEADER_BYTES + i * RECORD_BYTES;

        if (SLOT(r) >= HOST_CARDS_MAX || used[SLOT(r)]++)
            return "wrong slot";
        if (!summoning_ok(r) || !names_ok(r, size) || rd16(r + 4) > 0x1FF || rd16(r + 6) > 0x1FF || rd32(r + 128) > PASSWORD_MAX || r[132] > 1 || r[133] > 99 || r[0] != 0
            || (REPLACES(r) != 0 && (REPLACES(r) < FIRST_ID || REPLACES(r) >= GAME_ID_END || r[58] == HOST_IS_TOKEN)) || r[170] > (REPLACES(r) != 0) || r[171] > HOST_FRAMES || (r[171] != 0 && (r[56] >= HOST_CARD_SPELL || r[58] == HOST_IS_TOKEN)))
            return "wrong values";
        if (!text_ok(rd32(r + 8), size) || !text_ok(rd32(r + 12), size))
            return "wrong text";
        if (!block_ok(rd32(r + 16), GIM_BYTES, size) || !block_ok(rd32(r + 20), MEDIUM_BYTES, size))
            return "wrong picture";
        for (k = 0; k < HOST_EFFECTS; k++) {
            u32 donor = rd32(r + EFFECT_AT(k) + 4);

            if (!program_ok(rd32(r + EFFECT_AT(k)), size, r[56] >= HOST_CARD_SPELL)
                || (donor != 0 && (rd32(r + EFFECT_AT(k)) != 0 || donor < FIRST_ID || donor >= GAME_ID_END)))
                return "wrong effect";
        }
    }
    return 0;
}

static void load(void)
{
    const char *path = getenv("TAGFORCE_CARDS"), *why;
    int fd, got, length, size = 0;

    file_tried = 1;
    if (path == 0 || *path == 0 || (fd = open(path, O_RDONLY)) < 0)
        return;
    length = (int)lseek(fd, 0, SEEK_END);
    lseek(fd, 0, SEEK_SET);
    file_block = length > 0 && length <= FILE_MAX_BYTES ? __libc_malloc(length + 32) : 0;
    if (length > FILE_MAX_BYTES)
        fprintf(stderr, "cards: %s: too large, no card added\n", path);
    if (file_block != 0) {
        memset(file_block, 0, length + 32);
        file = file_block + (16 - ((size_t)file_block & 15));
        while (size < length && (got = read(fd, file + size, length - size)) > 0)
            size += got;
    }
    close(fd);
    if (file == 0)
        return;
    why = problem(size);
    if (why != 0) {
        fprintf(stderr, "cards: %s: %s, no card added\n", path, why);
        __libc_free(file_block);
        file = file_block = 0;
    }
}

/* The free numbers of this disc, in the order of the table. */
static int free_numbers(const u16 *int_id, u16 *out)
{
    unsigned i;
    int n = 0;

    for (i = 0; i < sizeof card_ids / sizeof card_ids[0] && n < HOST_CARDS_MAX; i++)
        if (card_ids[i] != 0 && (card_ids[i] >= GAME_ID_END || int_id[card_ids[i] - FIRST_ID] == 0))
            out[n++] = card_ids[i];
    return n;
}

/* Rows of the game's tables: one more than the last row a number leads to. */
static int count_rows(const u16 *int_id)
{
    int i, rows = 0;

    for (i = 0; i < GAME_ID_END - FIRST_ID; i++)
        if (int_id[i] >= rows)
            rows = int_id[i] + 1;
    return rows;
}

static int tables_ready;                    /* the game has its card tables */

/* The password of a card, 0 when it has none or another card has the same: first the cards of the disc, then the slots before it.
   The machine gives the first card with the number, so a second one would never be found. */
static u32 own_password(const u8 *r, int records)
{
    u32 password = r[58] == HOST_IS_TOKEN || REPLACES(r) != 0 ? 0 : rd32(r + 128);
    int i, end = records + HOST_CARDS_MAX;

    if (password == 0)
        return 0;
    for (i = 0; i < end; i++)
        if (tables.password[i] == password) {
            fprintf(stderr, "cards: the password %08u belongs to %s and does not work for the card in slot %d\n", password,
                    i < records ? "a card of the game" : "another card of yours", SLOT(r));
            return 0;
        }
    return password;
}

/* A letter for the order of names: without case and accents. */
static int letter(int c)
{
    static const char plain[] = "aaaaaaaceeeeiiiidnooooo*ouuuuypsaaaaaaaceeeeiiiidnooooo/ouuuuypy";

    if (c >= 'A' && c <= 'Z')
        return c + 'a' - 'A';
    return c >= 0xC0 && c <= 0xFF ? plain[c - 0xC0] : c;
}

static int name_before(const u16 *a, const u16 *b)
{
    while (*a != 0 && letter(*a) == letter(*b)) {
        a++;
        b++;
    }
    return letter(*a) < letter(*b);
}

/* The game sorts lists by a number for each name (CARD_Sort), and has none for the cards of the player: they get one between those of the game, whose own
   order stays as it is. */
static void sort_names(CardDb *db, int records, int count)
{
    static u16 order[ROWS], place[HOST_CARDS_MAX], own[HOST_CARDS_MAX];
    int i, k, gap, n = 0, m = 0;

    if (db->name == 0 || db->index == 0)
        return;
    for (i = 1; i < records; i++)
        order[n++] = (u16)i;
    for (gap = n / 2; gap > 0; gap /= 2)
        for (i = gap; i < n; i++) {
            u16 r = order[i];

            for (k = i; k >= gap && tables.sort[order[k - gap]] > tables.sort[r]; k -= gap)
                order[k] = order[k - gap];
            order[k] = r;
        }
    for (i = 0; i < count; i++) {
        const u8 *r = file + HEADER_BYTES + i * RECORD_BYTES;
        const u16 *name = (const u16 *)(file + rd32(r + 8));

        if (record_of_slot[SLOT(r)] != r)
            continue;
        place[SLOT(r)] = 0;
        for (k = 0; k < n; k++)
            place[SLOT(r)] += name_before((const u16 *)(db->name + db->index[order[k]].name_off), name);
        for (k = m++; k > 0 && (place[own[k - 1]] > place[SLOT(r)] || (place[own[k - 1]] == place[SLOT(r)] && name_before(name, (const u16 *)(file + rd32(record_of_slot[own[k - 1]] + 8))))); k--)
            own[k] = own[k - 1];
        own[k] = SLOT(r);
    }
    for (i = k = 0; i < n || k < m;) {
        if (k < m && place[own[k]] <= i) {
            tables.sort[records + own[k]] = (u16)(i + k + 1);
            k++;
        } else {
            tables.sort[order[i]] = (u16)(i + k + 1);
            i++;
        }
    }
}

static u8 places[HOST_CARDS_MAX];          /* host_card_effects + 1, 0 not looked yet */
static u8 holds[HOST_CARDS_MAX];           /* host_card_holds: 0 not looked yet, else 128 and its bits */

/* The row of a card of the game takes the name, the values and the kind of the card that replaces it. */
static void edit_row(const u8 *r, const CardProp *from, const u16 *genre)
{
    int id = REPLACES(r), row = tables.int_id[id - FIRST_ID];
    CardProp *p = &tables.prop[row], old = *p;

    if (row == 0 || edit_of_id[id] != 0) {
        fprintf(stderr, "cards: the card in slot %d edits number %d, %s\n", SLOT(r), id, row == 0 ? "which this disc does not have" : "as another one does already");
        return;
    }
    *p = *from;
    p->unk0 = old.unk0;
    p->in_game = old.in_game;
    if (KEEPS_EFFECT(r)) {
        p->attribute = old.attribute;
        p->prop5_hi = old.prop5_hi;
    }
    if (genre[0] | genre[1] | genre[2])
        memcpy(tables.genre[row], genre, sizeof tables.genre[row]);
    edit_of_id[id] = edit_of_row[row] = (u16)(SLOT(r) + 1);
}

void host_cards_install(CardDb *db)
{
    static u16 numbers[HOST_CARDS_MAX];
    int i, k, n, count, records, added = 0;

    tables_ready = 1;
    base = 0;
    memset(slot_of_id, 0, sizeof slot_of_id);
    memset(record_of_slot, 0, sizeof record_of_slot);
    memset(number_of_slot, 0, sizeof number_of_slot);
    memset(edit_of_id, 0, sizeof edit_of_id);
    memset(edit_of_row, 0, sizeof edit_of_row);
    ids_end = GAME_ID_END;
    last_slot = -1;
    memset(holds, 0, sizeof holds);
    memset(places, 0, sizeof places);
    host_script_forget();
    if (!file_tried)
        load();
    if (db->prop == 0 || db->int_id == 0 || db->password == 0 || db->sort == 0 || db->genre == 0)
        return;
    /* also without cards: a deck can name a card of a patch that is not there now, past the end of the game's table */
    memset(&tables, 0, sizeof tables);
    memcpy(tables.int_id, db->int_id, (GAME_ID_END - FIRST_ID) * sizeof(u16));
    db->int_id = tables.int_id;
    records = count_rows(tables.int_id);
    if (file == 0 || records > ROWS - HOST_CARDS_MAX)
        return;
    memcpy(tables.prop, db->prop, records * sizeof(CardProp));
    memcpy(tables.password, db->password, records * sizeof(u32));
    memcpy(tables.sort, db->sort, records * sizeof(u16));
    memcpy(tables.genre, db->genre, records * sizeof tables.genre[0]);
    n = free_numbers(tables.int_id, numbers);
    count = (int)rd32(file + 8);
    for (i = 0; i < count; i++) {
        const u8 *r = file + HEADER_BYTES + i * RECORD_BYTES;
        CardProp *p = &tables.prop[records + SLOT(r)];

        if (SLOT(r) >= n)             /* this disc has fewer free numbers than expected */
            continue;
        p->unk0 = numbers[SLOT(r)];
        p->atk = rd16(r + 4);
        p->def = rd16(r + 6);
        p->in_game = 1;
        /* a rule about its Summon makes it an Effect Monster too. 0 Normal, 1 Effect, 2 Fusion, 3 Fusion with an effect, 4 Ritual, 5 with an effect, 13 Spell, 14 Trap */
        p->prop6_hi = r[63];
        p->attribute = r[56] >= HOST_CARD_SPELL ? 10 + r[56] : 2 * r[56] + (rd32(r + 24) != 0 || rd32(r + 28) != 0 || rd32(r + 116) != 0 || (r[56] == HOST_CARD_MAIN && (r[58] != 0 || r[59] != HOST_WAY_NONE)));
        if (r[58] == HOST_IS_TOKEN)             /* the game's own mark: not in the collection, gone when it leaves the field */
            p->attribute = 9;
        else if (r[109] != HOST_CLASS_NONE && r[109] != HOST_CLASS_GEMINI)     /* 6 Toon, 7 Spirit, 8 Union */
            p->attribute = 5 + r[109];
        p->prop5_hi = r[57];
        p->kind = r[3];
        p->level = r[1];
        p->type = r[2];
        tables.password[records + SLOT(r)] = own_password(r, records);
        number_of_slot[SLOT(r)] = numbers[SLOT(r)];
        if (numbers[SLOT(r)] >= ids_end)
            ids_end = numbers[SLOT(r)] + 1;
        if (SLOT(r) > last_slot)
            last_slot = SLOT(r);
        tables.int_id[numbers[SLOT(r)] - FIRST_ID] = (u16)(records + SLOT(r));
        for (k = 0; k < 3; k++)                 /* what the deck editor filters by */
            tables.genre[records + SLOT(r)][k] = rd16(r + 120 + 2 * k);
        slot_of_id[numbers[SLOT(r)]] = (u16)(SLOT(r) + 1);
        record_of_slot[SLOT(r)] = r;
        if (REPLACES(r) != 0) {
            edit_row(r, p, tables.genre[records + SLOT(r)]);
            p->in_game = 0;                     /* not a card of its own in the lists */
        }
        for (k = 0; k < HOST_EFFECTS; k++) {
            u32 off = rd32(r + EFFECT_AT(k));
            int free_place = HOST_EFFECTS;

            if (off == 0 || file[off] != HOST_WHEN_SCRIPT)
                continue;
            while (--free_place >= 0 && (rd32(r + EFFECT_AT(free_place)) != 0 || rd32(r + EFFECT_AT(free_place) + 4) != 0 || host_script_program(SLOT(r), free_place) != 0))
                ;
            host_script_load(SLOT(r), k, file + off, free_place);
        }
        added++;
    }
    memset(places, 0, sizeof places);          /* the scripts are read now */
    if (added)
        sort_names(db, records, count);
    db->prop = tables.prop;
    db->password = tables.password;
    db->sort = tables.sort;
    db->genre = tables.genre[0];
    base = records;
    fprintf(stderr, "cards: %d of %d cards added\n", added, count);
}

int host_card_slot(int id)
{
    return id > 0 && id < ID_END ? slot_of_id[id] - 1 : -1;
}

int host_cards_end(void)
{
    return ids_end;
}

int host_cards_rows(void)
{
    return base + last_slot + 1 > 2600 ? base + last_slot + 1 : 2600;
}

static const u8 *edited(int slot)      /* the record of a card that replaces one of the game */
{
    const u8 *r = slot >= 0 && slot < HOST_CARDS_MAX ? record_of_slot[slot] : 0;

    return r != 0 && REPLACES(r) != 0 && edit_of_id[REPLACES(r)] == slot + 1 ? r : 0;
}

static int slot_of_edit(int id)
{
    return id > 0 && id < GAME_ID_END ? edit_of_id[id] - 1 : -1;
}

int host_card_number(int slot)
{
    return edited(slot) != 0 ? REPLACES(record_of_slot[slot]) : host_card_duel_number(slot);
}

int host_card_duel_number(int slot)
{
    return slot >= 0 && slot < HOST_CARDS_MAX ? number_of_slot[slot] : 0;
}

int host_card_in_duel(int id)
{
    int slot = slot_of_edit(id);

    return slot >= 0 && !KEEPS_EFFECT(record_of_slot[slot]) ? number_of_slot[slot] : id;
}

int host_card_original(int id)
{
    const u8 *r = edited(host_card_slot(id));

    return r != 0 ? REPLACES(r) : id;
}

unsigned short *host_card_text(int row, int desc)
{
    const u8 *r = base == 0 || row < 0 || row >= base + HOST_CARDS_MAX ? 0 : row >= base ? record_of_slot[row - base] : edit_of_row[row] != 0 ? record_of_slot[edit_of_row[row] - 1] : 0;

    return r != 0 ? (unsigned short *)(file + rd32(r + (desc ? 12 : 8))) : 0;
}

int host_card_shown(int id)
{
    return host_card_slot(id) >= 0 ? host_card_slot(id) : slot_of_edit(id);
}

void *host_card_picture(int id, int medium)
{
    int slot = host_card_shown(id);

    return slot >= 0 ? file + rd32(record_of_slot[slot] + (medium ? 20 : 16)) : 0;
}

int host_card_frame(int id)
{
    int slot = host_card_shown(id);

    return slot >= 0 ? record_of_slot[slot][171] : 0;
}

int host_card_tile(int id)
{
    int slot = host_card_shown(id);

    return slot >= 0 ? (HOST_CARDS_TILE_PAGE + slot / HOST_CARDS_TILES) * 391 + slot % HOST_CARDS_TILES : -1;
}

void *host_card_atlas(int page)
{
    page -= HOST_CARDS_TILE_PAGE;
    return base != 0 && page >= 0 && page <= last_slot / HOST_CARDS_TILES ? file + rd32(file + 12) + page * ATLAS_STEP : 0;
}

/* a text of a program, for a question to the player */
#include "host_choices.h"
unsigned short host_menu_text[HOST_MENU_MAX][HOST_MENU_LETTERS];

unsigned short *host_program_text(const unsigned char *at)
{
    return rd32(at) != 0 ? (unsigned short *)(file + (int)rd32(at)) : 0;
}

static const u8 *any_program_at(int id, int i)
{
    int slot = host_card_slot(id);
    u32 off = slot >= 0 && i >= 0 && i < HOST_EFFECTS ? rd32(record_of_slot[slot] + EFFECT_AT(i)) : 0;

    if (slot < 0 || i < 0 || i >= HOST_EFFECTS)
        return 0;
    return off != 0 && file[off] != HOST_WHEN_SCRIPT ? file + off : host_script_program(slot, i);
}

int host_card_effects(int id)
{
    int slot = host_card_slot(id), n;

    if (slot < 0)
        return 0;
    if (places[slot] == 0) {
        for (n = HOST_EFFECTS; n > 0 && any_program_at(id, n - 1) == 0; n--)
            ;
        places[slot] = (u8)(n + 1);
    }
    return places[slot] - 1;
}

const unsigned char *host_card_program_at(int id, int i)
{
    const u8 *g = any_program_at(id, i);

    return g != 0 && (g[HOST_PROGRAM_WAS_SET] & HOST_PROGRAM_GIVEN) ? 0 : g;
}

const unsigned char *host_card_given_at(int id, int i)
{
    const u8 *g = any_program_at(id, i);

    return g != 0 && (g[HOST_PROGRAM_WAS_SET] & HOST_PROGRAM_GIVEN) ? g : 0;
}

const unsigned char *host_trap_monster(int id)
{
    int i, k;

    for (i = 0; i < HOST_EFFECTS && host_card_slot(id) >= 0; i++) {
        const u8 *g = host_card_program_at(id, i);

        for (k = 0; g != 0 && k < g[2]; k++)
            if ((g + HOST_PROGRAM_HEAD + k * HOST_PROGRAM_STEP)[0] == HOST_VERB_BECOMES)
                return g + HOST_PROGRAM_HEAD + k * HOST_PROGRAM_STEP;
    }
    return 0;
}

int host_card_has_verb(int id, int verb)
{
    int i, k;

    for (i = 0; i < host_card_effects(id); i++) {
        const u8 *g = host_card_program_at(id, i);

        for (k = 0; g != 0 && k < g[2]; k++)
            if (g[HOST_PROGRAM_HEAD + k * HOST_PROGRAM_STEP] == verb)
                return 1;
    }
    return 0;
}

static int is_flip(int moment)
{
    return moment == HOST_MOMENT_FLIP_SUMMON || moment == HOST_MOMENT_FLIPPED_POSITION || moment == HOST_MOMENT_FLIPPED || moment == HOST_MOMENT_FLIPPED_BATTLE;
}

static int when_fits(int when, int moment)
{
    int left = moment == HOST_MOMENT_BATTLE || moment == HOST_MOMENT_FROM_FIELD;

    switch (when) {
    case HOST_WHEN_NORMAL_SUMMON: return moment == HOST_MOMENT_NORMAL_SUMMON;
    case HOST_WHEN_SUMMON: return moment >= HOST_MOMENT_NORMAL_SUMMON && moment <= HOST_MOMENT_SPECIAL_SUMMON;
    case HOST_WHEN_DESTROYED_BATTLE: return moment == HOST_MOMENT_BATTLE;
    case HOST_WHEN_MANUAL: return moment == HOST_MOMENT_MANUAL;
    case HOST_WHEN_ALWAYS: return moment == HOST_MOMENT_ALWAYS;
    case HOST_WHEN_ATTACKS: return moment == HOST_MOMENT_ATTACK;
    case HOST_WHEN_TO_GRAVEYARD: return moment == HOST_MOMENT_BATTLE || (moment >= HOST_MOMENT_FROM_FIELD && moment <= HOST_MOMENT_SENT);
    case HOST_WHEN_STANDBY: return moment == HOST_MOMENT_PHASE || (moment == HOST_MOMENT_STANDBY && !host_end_phase);
    case HOST_WHEN_END_PHASE: return moment == HOST_MOMENT_PHASE || (moment == HOST_MOMENT_STANDBY && host_end_phase);
    case HOST_WHEN_DESTROYED: return left;
    case HOST_WHEN_DESTROYED_EFFECT: return moment == HOST_MOMENT_FROM_FIELD;
    case HOST_WHEN_FLIPPED: return is_flip(moment);
    case HOST_WHEN_DISCARDED: return moment == HOST_MOMENT_FROM_HAND || moment == HOST_MOMENT_SENT;
    case HOST_WHEN_MILLED: return moment == HOST_MOMENT_FROM_DECK;
    case HOST_WHEN_LEAVES: return left || moment == HOST_MOMENT_BANISHED || moment == HOST_MOMENT_LEAVES;
    case HOST_WHEN_BANISHED: return moment == HOST_MOMENT_BANISHED;
    case HOST_WHEN_DAMAGE: return moment == HOST_MOMENT_DAMAGE;
    case HOST_WHEN_DESTROYS: return moment == HOST_MOMENT_DESTROYS;
    case HOST_WHEN_WATCH_SUMMON: return moment == HOST_MOMENT_WATCH_SUMMON || moment == HOST_MOMENT_SUMMON_SEEN;
    case HOST_WHEN_SPELL: return moment == HOST_MOMENT_SPELL || moment == HOST_MOMENT_SPELL_SEEN;
    case HOST_WHEN_ATTACKED: return moment == HOST_MOMENT_ATTACKED;
    case HOST_WHEN_BATTLES: return moment == HOST_MOMENT_BATTLES;
    case HOST_WHEN_BATTLED: return moment == HOST_MOMENT_BATTLED;
    case HOST_WHEN_BATTLE_END: case HOST_WHEN_DRAW_PHASE: return moment == HOST_MOMENT_PHASE;
    case HOST_WHEN_DRAWN: return moment == HOST_MOMENT_DRAWN;
    case HOST_WHEN_TARGETED: return moment == HOST_MOMENT_TARGETED;
    case HOST_WHEN_INSTEAD: return moment == HOST_MOMENT_INSTEAD;
    case HOST_WHEN_OTHER_DESTROYED: case HOST_WHEN_OTHER_SENT: case HOST_WHEN_OTHER_BANISHED: case HOST_WHEN_OTHER_TO_HAND: case HOST_WHEN_OTHER_TO_DECK:
    case HOST_WHEN_OTHER_BATTLES: case HOST_WHEN_OTHER_POSITION: case HOST_WHEN_CHAIN_OVER:
        return moment == HOST_MOMENT_GONE;
    case HOST_WHEN_TO_HAND: return moment == HOST_MOMENT_TO_HAND;
    case HOST_WHEN_TO_DECK: return moment == HOST_MOMENT_TO_DECK;
    case HOST_WHEN_CONTROL: return moment == HOST_MOMENT_CONTROL;
    case HOST_WHEN_POSITION: return moment == HOST_MOMENT_POSITION;
    case HOST_WHEN_NEGATED: return moment == HOST_MOMENT_NEGATED;
    case HOST_WHEN_OTHER_ATTACKS: return moment == HOST_MOMENT_ATTACKER;
    case HOST_WHEN_PLAYER_DRAWS: case HOST_WHEN_PLAYER_GAINS: case HOST_WHEN_PLAYER_DAMAGED: return moment == HOST_MOMENT_PLAYER;
    case HOST_WHEN_ACTIVATED: case HOST_WHEN_THEY_ATTACK: case HOST_WHEN_THEY_SUMMON: case HOST_WHEN_THEY_ACTIVATE: case HOST_WHEN_THEY_TRY:
        return moment == HOST_MOMENT_ACTIVATED;
    }
    return 0;
}

static int program_fits(const u8 *g, int moment)
{
    return g[1] & HOST_PROGRAM_ANSWER ? moment == HOST_MOMENT_ACTIVATED : when_fits(g[0], moment);
}

int host_card_waits(int id)
{
    int i;

    for (i = 0; i < host_card_effects(id); i++) {
        const u8 *g = host_card_program_at(id, i);

        if (g != 0 && ((g[1] & HOST_PROGRAM_ANSWER) || (g[0] == HOST_WHEN_MANUAL ? g[15] != 0 : g[0] >= HOST_WHEN_THEY_ATTACK && g[0] <= HOST_WHEN_THEY_ACTIVATE)))
            return 1;
    }
    return 0;
}

int host_card_answers(int id, int kind)
{
    const u8 *g;
    int n;

    for (n = 0; (g = host_card_program_nth(id, HOST_MOMENT_ACTIVATED, n)) != 0; n++)
        if ((g[1] & HOST_PROGRAM_ANSWER) && when_fits(g[0], kind))
            return 1;
    return 0;
}

const unsigned char *host_card_program_nth(int id, int moment, int n)
{
    int i;

    for (i = 0; i < host_card_effects(id); i++) {
        const u8 *g = moment & HOST_MOMENT_GIVEN ? host_card_given_at(id, i) : host_card_program_at(id, i);

        if (g != 0 && program_fits(g, moment & ~HOST_MOMENT_GIVEN) && n-- == 0)
            return g;
    }
    return 0;
}

const unsigned char *host_card_program(int id, int moment)
{
    return host_card_program_nth(id, moment, 0);
}

int host_card_when(int id, int moment, int when)
{
    const u8 *g;
    int n;

    for (n = 0; (g = host_card_program_nth(id, moment, n)) != 0; n++)
        if (g[0] == when)
            return 1;
    return 0;
}

int host_card_counters(int id)
{
    int i, k;

    for (i = 0; i < host_card_effects(id); i++) {
        const u8 *g = host_card_program_at(id, i);

        if (g != 0 && (g[3] == HOST_COST_COUNTERS || (g[6] == HOST_IF_COUNTERS && g[7] == 0 && g[9] == HOST_COUNTER_SPELL)))
            return 1;
        for (k = 0; g != 0 && k < g[90] + g[91]; k++) {
            const u8 *c = g + HOST_PROGRAM_HEAD + g[2] * HOST_PROGRAM_STEP + k * HOST_CLAUSE;

            if (c[0] == (k < g[90] ? HOST_IF_COUNTERS : HOST_COST_COUNTERS) && c[1] == 0 && c[3] == HOST_COUNTER_SPELL)
                return 1;
        }
        for (k = 0; g != 0 && k < g[2]; k++) {
            const u8 *s = g + HOST_PROGRAM_HEAD + k * HOST_PROGRAM_STEP;

            if ((s[0] == HOST_VERB_COUNTER && s[12] == HOST_COUNTER_SPELL) || (s[6] == HOST_ZONE_COUNTERS && HOST_STAT_KIND(s[11]) == HOST_COUNTER_SPELL))
                return 1;
        }
    }
    return 0;
}

unsigned int host_card_effect(int id, int moment)
{
    const u8 *g = host_card_program(id, moment);

    return g != 0 ? rd32(g) : 0;
}

int host_card_rule(int id, int rule)
{
    int slot = host_card_slot(id);

    return slot >= 0 && (rd32(record_of_slot[slot] + 116) >> rule & 1);
}

/* HOST_HOLDS_*: what an effect of the card could do. The game asks at every number of a monster, so the programs are read once. */
int host_card_holds(int id)
{
    int slot = host_card_slot(id), i, k;

    if (slot < 0)
        return 0;
    if (holds[slot] == 0) {
        holds[slot] = 128;
        if (host_card_rule(id, HOST_RULE_UNAFFECTED_BY_MONSTERS) || host_card_rule(id, HOST_RULE_UNAFFECTED_BY_OPPONENT))
            holds[slot] |= HOST_HOLDS_REACH;
        for (i = 0; i < host_card_effects(id); i++) {
            const u8 *g = any_program_at(id, i);

            for (k = 0; g != 0 && k < g[2]; k++) {
                const u8 *s = g + HOST_PROGRAM_HEAD + k * HOST_PROGRAM_STEP;

                if (s[0] == HOST_VERB_SWAP_STATS)
                    holds[slot] |= HOST_HOLDS_SWAP;
                if (s[0] == HOST_VERB_IMMUNE)
                    holds[slot] |= HOST_HOLDS_REACH;
                if (s[0] == HOST_VERB_RULE && (rd32(s + 12) >> HOST_RULE_UNAFFECTED_BY_MONSTERS & 1 || rd32(s + 12) >> HOST_RULE_UNAFFECTED_BY_OPPONENT & 1))
                    holds[slot] |= HOST_HOLDS_REACH;
            }
        }
    }
    return holds[slot] & 127;
}

int host_card_class(int id)
{
    int slot = host_card_slot(id);

    return slot >= 0 ? record_of_slot[slot][109] : HOST_CLASS_NONE;
}

int host_card_quick(int id)
{
    const u8 *g;
    int n;

    for (n = 0; (g = host_card_program_nth(id, HOST_MOMENT_MANUAL, n)) != 0; n++)
        if (g[1] & 2)
            return 1;
    return 0;
}

int host_card_from(int id, int place)
{
    const u8 *g;
    int n;

    for (n = 0; (g = host_card_program_nth(id, HOST_MOMENT_MANUAL, n)) != 0; n++)
        if (g[1] & place)
            return 1;
    return 0;
}

int host_card_flips(int id)
{
    return host_card_when(id, HOST_MOMENT_FLIPPED, HOST_WHEN_FLIPPED);
}

int host_card_effect_donor(int id)
{
    int slot = host_card_slot(id);
    int i;

    for (i = 0; slot >= 0 && i < HOST_EFFECTS; i++) {
        u32 donor = rd32(record_of_slot[slot] + EFFECT_AT(i) + 4);

        if (donor != 0)
            return (int)donor;
    }
    return id;
}

static const u8 *record_of(int id)
{
    int slot = host_card_slot(id);

    return slot >= 0 ? record_of_slot[slot] : 0;
}

int host_card_kind(int id)
{
    const u8 *r = record_of(id);

    return r != 0 ? r[56] : HOST_CARD_NONE;
}

int host_card_names(int id, int *out)
{
    int slot = host_card_slot(id), k, n = 0;

    for (k = 0; slot >= 0 && k < rd16(record_of_slot[slot] + 110); k++) {
        int other = rd16(file + rd16(record_of_slot[slot] + 126) * 16 + 2 * k);

        if (other != 0 && other <= HOST_CARDS_MAX)
            other = host_card_duel_number(other - 1);
        if (other != 0)
            out[n++] = other;
    }
    return n;
}

int host_lv_names(int id, int *out)
{
    int slot, n, k, found = 0, names[HOST_NAMES_MAX];

    if (host_card_slot(id) >= 0) {
        n = host_card_names(id, names);
        for (k = 0; k < n && found < 2; k++)
            if (card_is_in_group_198c(names[k]))
                out[found++] = names[k];
        return found;
    }
    for (slot = 0; id > 0 && slot < HOST_CARDS_MAX; slot++) {
        int card = host_card_duel_number(slot);

        n = card != 0 && card_is_in_group_198c(card) ? host_card_names(card, names) : 0;
        for (k = 0; k < n; k++)
            if (names[k] == id && card_get_level(card) > card_get_level(id)) {
                out[0] = card;
                return 1;
            }
    }
    return 0;
}

int host_card_copies(int id)
{
    const u8 *r = record_of(id);

    return r != 0 ? 3 - r[108] : 3;
}

int host_card_counters_max(int id)
{
    const u8 *r = record_of(id);

    return r != 0 ? r[133] : 0;
}

int host_card_found(int id)
{
    const u8 *r = record_of(id);

    return r != 0 && (rd32(r + 132) & 1) != 0;
}

int host_card_limits(int id)
{
    const u8 *r = record_of(id);

    return r != 0 ? r[58] & ~HOST_SUBSTITUTES : 0;
}

int host_common_monster(void)
{
    static int found;
    int i;

    for (i = FIRST_ID; found == 0 && i < GAME_ID_END; i++) {
        int row = card_db_ptr->int_id[i - FIRST_ID];
        const CardProp *c = &card_db_ptr->prop[row];

        if (row != 0 && host_card_slot(i) < 0 && c->attribute == 0 && c->level == 4 && c->atk >= 100 && c->atk <= 140 && c->def >= 80 && c->def <= 140)
            found = i;
    }
    return found;
}

int host_common_attacker(void)
{
    static int found;
    int i, best = 0;

    for (i = FIRST_ID; found == 0 && i < GAME_ID_END; i++) {
        int row = card_db_ptr->int_id[i - FIRST_ID];
        const CardProp *c = &card_db_ptr->prop[row];

        if (row != 0 && host_card_slot(i) < 0 && c->attribute == 0 && c->level == 4 && c->atk <= 170 && c->atk > best) {
            best = c->atk;
            found = i;
        }
    }
    return found;
}

int host_card_substitutes(int id)
{
    const u8 *r = record_of(id);
    int i, m = 0;

    for (i = 0; r != 0 && (r[58] & HOST_SUBSTITUTES) && i < r[61]; i++)
        m |= (rd16(r + 64 + 8 * i + 6) != 0) << i;     /* as in the game: only for a card that is named */
    return m;
}

int host_card_way(int id)
{
    const u8 *r = record_of(id);

    if (r != 0 && r[59] == HOST_WAY_NONE && r[56] < HOST_CARD_SPELL) {      /* or an effect says it */
        int i;

        for (i = 0; i < host_card_effects(id); i++) {
            const u8 *g = host_card_program_at(id, i);

            if (g != 0 && g[0] == HOST_WHEN_OWN_SUMMON)
                return r[56] == HOST_CARD_FUSION ? HOST_WAY_EXTRA : HOST_WAY_HAND;
        }
    }
    return r != 0 ? r[59] : HOST_WAY_NONE;
}

int host_card_way_when(int id)
{
    const u8 *r = record_of(id);

    return r != 0 ? r[62] : 0;
}

int host_card_consume(int id)
{
    const u8 *r = record_of(id);

    return r != 0 ? r[60] : 0;
}

int host_card_materials(int id)
{
    const u8 *r = record_of(id);

    return r != 0 ? r[61] : 0;
}

/* Whether a name has the words of an archetype, "blue-eyes". Capitals do not count, every other sign is a space, and the last word can have
   an s more. */
static int named_like(const u16 *name, const char *archetype)
{
    char words[96];
    int n = 1, i, k;

    words[0] = ' ';
    for (; *name != 0 && n < (int)sizeof words - 3; name++) {
        int c = *name >= 'A' && *name <= 'Z' ? *name + 32 : *name;

        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
            words[n++] = (char)c;
        else if (words[n - 1] != ' ')
            words[n++] = ' ';
    }
    words[n] = ' ';
    words[n + 1] = 0;
    for (i = 1; i < n; i++) {
        for (k = 0; archetype[k] != 0 && words[i + k] == (archetype[k] == '-' ? ' ' : archetype[k]); k++)
            ;
        if (words[i - 1] == ' ' && archetype[k] == 0 && words[i + k + (words[i + k] == 's')] == ' ')
            return 1;
    }
    return 0;
}

static const struct { const char *name; int (*has)(int id); } families[HOST_FAMILIES] = {
    { "toon", card_is_in_group_1566 },
    { "archfiend", card_is_in_group_1911 },
    { "gravekeeper", card_is_in_group_158d },
    { "guardian", card_is_in_group_170b },
    { "dark-scorpion", card_is_in_group_16a3 },
    { "amazoness", card_is_in_group_160f },
    { "ninja", card_is_in_group_18be },
    { "lv", card_is_in_group_198c },
    { "elemental-hero", card_is_in_group_1a6f },
    { "destiny-hero", card_is_in_group_1a6x },
    { "ojama", card_is_in_group_1946 },
    { "batteryman", card_is_in_group_1a2f },
    { "dark-world", card_is_in_group_1973 },
    { "b-e-s", card_is_in_group_19bf },
    { "ancient-gear", card_is_in_group_19bb },
    { "sphinx", card_is_in_group_18b2 },
    { "machina", card_is_in_group_18a4 },
    { "harpie", card_is_in_group_183f },
    { "roid", card_is_in_group_1a5c },
    { "vehicroid", card_is_1a5c_or_1a53 },
    { "chrysalis", card_is_1a6c },
    { "neo-spacian", card_is_in_group_1a75 },
    { "alien", card_is_in_group_1a90 },
    { "white-knight", card_is_in_group_1aad },
    { "phantom-beast", card_is_in_group_1b2d },
};

int host_in_family(int card, int family)
{
    const u8 *r = record_of(card);

    return r != 0 && ((rd32(r + 112) >> family & 1) || (host_card_original(card) != card && families[family].has(host_card_original(card))));
}

/* The card belongs to archetype n (1..32, or one of a mask); n 0 asks for none. The cards of the player say it themselves; for the others the game has a list,
   or else it is their name. */
int host_in_archetype(int card, int n)
{
    const u8 *r = record_of(card);
    const u16 *name;
    const char *archetype;
    u32 at;
    int i;

    if (n >= HOST_SET) {
        for (i = 1; i <= 32; i++)
            if (host_in_set(i, n) && host_in_archetype(card, i))
                return 1;
        return 0;
    }
    if (n == 0 || r != 0)
        return n == 0 || (rd32(r + 104) >> (n - 1) & 1) || (host_card_original(card) != card && host_in_archetype(host_card_original(card), n));
    if (file == 0 || (name = host_original_name(card)) == 0)
        return 0;
    at = rd32(file + HEADER_BYTES + rd32(file + 8) * RECORD_BYTES + 4 * (n - 1));
    if (at == 0)
        return 0;
    archetype = (const char *)file + at;
    for (i = 0; i < HOST_FAMILIES; i++)
        if (strcmp(families[i].name, archetype) == 0)
            return families[i].has(card);
    return named_like(name, archetype);
}

int host_material_fits(int id, int i, int card, int race, int attribute, int level, int place)
{
    const u8 *m = record_of(id);
    int one;

    if (m == 0 || i < 0 || i >= m[61])
        return 0;
    m += 64 + 8 * i;
    one = rd16(m + 6);
    return (m[0] == 0 || (m[0] & place)) && (m[1] == 0 || host_attribute_in(attribute, m[1])) && (m[2] == 0 || host_in_set(race, m[2])) && level >= m[3]
        && (m[4] == 0 || level <= m[4]) && host_in_archetype(card, m[5])
        && (one == 0 || host_card_in(card, one));
}

void *host_rituals(void *game)
{
    static u32 all[256 + HOST_CARDS_MAX + 1];
    static const u8 *made_of;
    const u32 *from = game;
    int i, n = 0;

    if (made_of == file && all[0] == from[0])
        return all;
    for (; from[n] != 0 && n < 256; n++)
        all[n] = from[n];
    for (i = ids_end - 1; i >= FIRST_ID; i--)
        if (host_card_kind(i) == HOST_CARD_RITUAL) {
            u32 spell = 0x1FFF;                 /* no Spell of the game names it, but for an edited monster of the game */
            int k;

            for (k = 0; from[k] != 0 && k < 256; k++)
                if ((int)(from[k] & 0x1FFF) == host_card_original(i))
                    spell = from[k] >> 13 & 0x1FFF;
            all[n++] = (u32)i | spell << 13 | (u32)record_of(i)[1] << 26;
        }
    all[n] = 0;
    made_of = file;
    return all;
}

unsigned short *host_original_name(int id)
{
    if (!tables_ready || id < FIRST_ID || id >= GAME_ID_END || host_card_slot(id) >= 0 || card_index_from_id(id) == 0)
        return 0;
    return card_get_name(id);
}
