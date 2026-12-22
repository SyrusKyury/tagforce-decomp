/* Cards added by the player (platform/pc/cards.c). Only for the port: the game's sources include it outside of mwcc. */
#ifndef HOST_CARDS_H
#define HOST_CARDS_H

#define HOST_CARDS_MAX 120        /* 2600 records in the save (SysSave.inv) minus the 2480 of the game */
#define HOST_CARDS_TILE_PAGE 100  /* page of the small pictures; the game's atlas has 7 */
#define HOST_CARDS_OWNED 3        /* copies the player always has */
#define HOST_CARDS_LIST 2600      /* entries for a list that can hold every card */

struct CardDb;

/* After the game's tables are bound: extends them when a card file is there. */
void host_cards_install(struct CardDb *db);

/* 0..HOST_CARDS_MAX-1 for a card of the player, -1 for every other number. */
int host_card_slot(int id);

/* Name (0) or text (1) of a table row, 0 when the row is the game's. */
unsigned short *host_card_text(int row, int desc);

/* Illustration: a GIM like the slots of cardh (0) or a raw 64x64 DXT1 like those of cardm (1); 0 when the card is the game's. */
void *host_card_picture(int id, int medium);

/* Position in the atlas of small pictures as the lists store it (page * 391 + tile), -1 when the card is the game's. */
int host_card_tile(int id);

/* An effect: when (4 bits), what (6), counted by (3), the player may refuse (1), 2 bits unused, amount (16). */
#define HOST_EFFECT_WHEN(e) ((e) & 15)
#define HOST_EFFECT_ACTION(e) ((e) >> 4 & 63)
#define HOST_EFFECT_PER(e) ((e) >> 10 & 7)
#define HOST_EFFECT_OPTIONAL(e) ((e) >> 13 & 1)
#define HOST_EFFECT_AMOUNT(e) ((e) >> 16)

#define HOST_EFFECTS 4             /* per card */

/* The cost of an effect: what (16 bits), how much (16). */
#define HOST_COST_KIND(c) ((c) & 0xFFFF)
#define HOST_COST_AMOUNT(c) ((c) >> 16)
enum { HOST_COST_NONE, HOST_COST_LIFE, HOST_COST_DISCARD, HOST_COST_TRIBUTE /* the card itself */ };

enum { HOST_WHEN_NORMAL_SUMMON = 1, HOST_WHEN_SUMMON, HOST_WHEN_DESTROYED_BATTLE, HOST_WHEN_MANUAL, HOST_WHEN_ALWAYS,
       HOST_WHEN_BORROWED /* the effect of a card of the game: its number is the amount, the rest is 0 */,
       HOST_WHEN_ATTACKS, HOST_WHEN_TO_GRAVEYARD, HOST_WHEN_STANDBY, HOST_WHEN_FLIPPED };
enum { HOST_ACTION_DAMAGE = 1, HOST_ACTION_GAIN_LP, HOST_ACTION_DRAW, HOST_ACTION_DESTROY_ALL, HOST_ACTION_ATK, HOST_ACTION_DEF,
       HOST_ACTION_DESTROY_ONE, HOST_ACTION_BANISH_ONE, HOST_ACTION_RETURN_ONE, HOST_ACTION_BOOST_ATK, HOST_ACTION_BOOST_DEF,
       HOST_ACTION_DESTROY_SPELL_TRAP, HOST_ACTION_REVIVE, HOST_ACTION_SEARCH,
       /* as long as the card is face-up, HOST_WHEN_ALWAYS like ATK and DEF */
       HOST_ACTION_ALL_ATK, HOST_ACTION_ALL_DEF, HOST_ACTION_PIERCING, HOST_ACTION_TWO_ATTACKS, HOST_ACTION_DIRECT_ATTACK,
       HOST_ACTION_BATTLE_PROOF, HOST_ACTION_EFFECT_PROOF, HOST_ACTION_UNTARGETABLE, HOST_ACTION_CANNOT_ATTACK };
enum { HOST_PER_NOTHING, HOST_PER_OWN_GRAVEYARD, HOST_PER_OWN_HAND, HOST_PER_THEIR_FIELD };

/* ATK or DEF until the end of the turn is an entry of kind 2 on the zone, with the number of the card and this word: points, bit 15 for DEF. */
#define HOST_BOOST_DEF 0x8000

/* Moments of a duel: the kinds of the game's triggers, and two that have none. */
enum { HOST_MOMENT_STANDBY = 5, HOST_MOMENT_NORMAL_SUMMON = 6, HOST_MOMENT_FLIP_SUMMON = 7, HOST_MOMENT_SPECIAL_SUMMON = 8,
       HOST_MOMENT_FLIPPED_POSITION = 0xB, HOST_MOMENT_FLIPPED = 0xC, HOST_MOMENT_ATTACK = 0x12, HOST_MOMENT_FLIPPED_BATTLE = 0x15,
       HOST_MOMENT_BATTLE = 0x16, HOST_MOMENT_FROM_FIELD = 0x1B, HOST_MOMENT_FROM_DECK = 0x1C, HOST_MOMENT_FROM_HAND = 0x1D,
       HOST_MOMENT_SENT = 0x1E /* from the hand by a rule, or by some effects from any pile */,
       HOST_MOMENT_MANUAL = 0x100, HOST_MOMENT_ALWAYS = 0x101 };

/* The effect of a card of the player at a moment, 0 when it has none. A card has at most one for each moment. */
unsigned int host_card_effect(int id, int moment);

/* Its cost at that moment, 0 = none. */
unsigned int host_card_cost(int id, int moment);

/* Effect i of the card (0..HOST_EFFECTS-1), for the continuous ones, which add up. */
unsigned int host_card_effect_at(int id, int i);

/* 1 when the card has an effect for the moment it is flipped: the game treats it as one of its Flip monsters. */
int host_card_flips(int id);

/* include/host_effects.h: the face-up monster in the zone has the rule (HOST_ACTION_PIERCING and after). */
int host_slot_rule(unsigned int p, int z, int action);

/* The GIM with the small pictures when `page` is HOST_CARDS_TILE_PAGE, else 0. */
void *host_card_atlas(int page);

/* The card whose effect a card of the player uses (patch file original-effect.txt), as the number the duel's effect tables are
   sorted by; the same number when the card is the game's or has no donor. Only duel_card_desc (libduel_eng) asks, when the card has no
   effect of its own for the moment. */
int host_card_effect_donor(int id);

#endif
