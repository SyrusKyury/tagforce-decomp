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

/* An effect of a card is a program, made by the page (platform/web/ui/lib/game_cards.js has the layout) and run by
   include/host_effects.h: when, a condition, a cost and up to three actions. Its first word says when (8 bits), flags, the number of
   actions and the kind of cost. */
#define HOST_EFFECT_WHEN(e) ((e) & 31)
#define HOST_EFFECT_OPTIONAL(e) ((e) >> 8 & 1)
#define HOST_EFFECT_QUICK(e) ((e) >> 9 & 1)

#define HOST_EFFECTS 4             /* per card */
#define HOST_PROGRAM_STEPS 3
#define HOST_PROGRAM_HEAD 56
#define HOST_PROGRAM_STEP 56
#define HOST_FILTER_BYTES 20

enum { HOST_COST_NONE, HOST_COST_LIFE, HOST_COST_DISCARD, HOST_COST_TRIBUTE_SELF /* the card itself */, HOST_COST_TRIBUTE,
       HOST_COST_BANISH_GRAVE, HOST_COST_SEND_FIELD };
enum { HOST_IF_NONE, HOST_IF_COUNT, HOST_IF_LIFE };

enum { HOST_WHEN_NORMAL_SUMMON = 1, HOST_WHEN_SUMMON, HOST_WHEN_DESTROYED_BATTLE, HOST_WHEN_MANUAL, HOST_WHEN_ALWAYS,
       HOST_WHEN_BORROWED /* never in a program */,
       HOST_WHEN_ATTACKS, HOST_WHEN_TO_GRAVEYARD, HOST_WHEN_STANDBY, HOST_WHEN_FLIPPED,
       /* the activation of a Spell or Trap: freely, or in answer to an attack, a Summon, another card of the opponent */
       HOST_WHEN_ACTIVATED, HOST_WHEN_THEY_ATTACK, HOST_WHEN_THEY_SUMMON, HOST_WHEN_THEY_ACTIVATE,
       HOST_WHEN_EQUIPPED /* like HOST_WHEN_ALWAYS, for the monster that has the Equip Spell */,
       HOST_WHEN_DISCARDED, HOST_WHEN_MILLED, HOST_WHEN_DESTROYED, HOST_WHEN_DESTROYED_EFFECT, HOST_WHEN_END_PHASE };
enum { HOST_VERB_DAMAGE = 1, HOST_VERB_GAIN_LP, HOST_VERB_DRAW, HOST_VERB_MILL, HOST_VERB_DESTROY, HOST_VERB_BANISH, HOST_VERB_SEND,
       HOST_VERB_TO_HAND, HOST_VERB_TO_DECK, HOST_VERB_SUMMON, HOST_VERB_ATK, HOST_VERB_DEF, HOST_VERB_POSITION, HOST_VERB_FACE_DOWN,
       HOST_VERB_FACE_UP, HOST_VERB_CONTROL, HOST_VERB_NEGATE, HOST_VERB_FUSION, HOST_VERB_RITUAL, HOST_VERB_RULE };
enum { HOST_PICK_CHOOSE, HOST_PICK_ALL, HOST_PICK_RANDOM, HOST_PICK_SELF, HOST_PICK_CULPRIT, HOST_PICK_EQUIPPED };
enum { HOST_SIDE_SELF, HOST_SIDE_OPPONENT, HOST_SIDE_BOTH };
enum { HOST_ZONE_MONSTER = 1, HOST_ZONE_SPELL_TRAP = 2, HOST_ZONE_HAND = 4, HOST_ZONE_DECK = 8, HOST_ZONE_GRAVEYARD = 16, HOST_ZONE_BANISHED = 32 };

/* ATK or DEF until the end of the turn is an entry of kind 2 on the zone, with the number of the card and this word: points, bit 15 for DEF,
   bit 14 when they are taken away. */
#define HOST_BOOST_DEF 0x8000
#define HOST_BOOST_DOWN 0x4000
#define HOST_BOOST_POINTS(a) (((a) & HOST_BOOST_DOWN) ? -(int)((a) & 0x3FFF) : (int)((a) & 0x3FFF))

/* Moments of a duel: the kinds of the game's triggers, and two that have none. */
enum { HOST_MOMENT_STANDBY = 5, HOST_MOMENT_NORMAL_SUMMON = 6, HOST_MOMENT_FLIP_SUMMON = 7, HOST_MOMENT_SPECIAL_SUMMON = 8,
       HOST_MOMENT_FLIPPED_POSITION = 0xB, HOST_MOMENT_FLIPPED = 0xC, HOST_MOMENT_ATTACK = 0x12, HOST_MOMENT_FLIPPED_BATTLE = 0x15,
       HOST_MOMENT_BATTLE = 0x16, HOST_MOMENT_FROM_FIELD = 0x1B, HOST_MOMENT_FROM_DECK = 0x1C, HOST_MOMENT_FROM_HAND = 0x1D,
       HOST_MOMENT_SENT = 0x1E /* from the hand by a rule, or by some effects from any pile */,
       HOST_MOMENT_MANUAL = 0x100, HOST_MOMENT_ALWAYS = 0x101, HOST_MOMENT_ACTIVATED = 0x102 };

/* What the card is; HOST_CARD_NONE for the game's cards. */
enum { HOST_CARD_NONE = -1, HOST_CARD_MAIN, HOST_CARD_FUSION, HOST_CARD_RITUAL, HOST_CARD_SPELL, HOST_CARD_TRAP };
int host_card_kind(int id);

/* 1 no Normal Summon and no Set. 2 effects may Special Summon it only after a proper Summon. */
#define HOST_NO_NORMAL 1
#define HOST_RESTRICTED 2
int host_card_limits(int id);

/* A Summon of its own (HOST_WAY_*) and the materials of it or of a Fusion Summon: how many, and whether a monster can be material i.
   place: 1 hand, 2 field, 4 Graveyard. */
enum { HOST_WAY_NONE, HOST_WAY_HAND, HOST_WAY_EXTRA };
enum { HOST_PLACE_HAND = 1, HOST_PLACE_FIELD = 2, HOST_PLACE_GRAVEYARD = 4 };
enum { HOST_CONSUME_GRAVEYARD = 1, HOST_CONSUME_BANISH, HOST_CONSUME_DECK };
int host_card_way(int id);
/* When the way from the hand is open; with a condition it may have no materials. */
enum { HOST_WAY_ALWAYS, HOST_WAY_NO_OWN_MONSTER, HOST_WAY_ONLY_THEIRS };
int host_card_way_when(int id);
int host_card_consume(int id);
int host_card_materials(int id);
int host_material_fits(int id, int i, int card, int race, int attribute, int level, int place);

/* Name of a card of the game, 0 when the number has none or the game has not read its tables yet. */
unsigned short *host_original_name(int id);

/* The game's table of Ritual Monsters (words: monster 13 bits, Spell 13, level 6; ended by 0) with those of the player after it. */
void *host_rituals(void *game);

/* include/host_effects.h: an own way of Summoning is possible now; one step of it (1 done, 0 goes on). */
int host_way_open(unsigned int p, int uid);
int host_way_step(void);

/* The effect of a card of the player at a moment: its program and its first word, 0 when it has none. A card has at most one for
   each moment. */
const unsigned char *host_card_program(int id, int moment);
unsigned int host_card_effect(int id, int moment);
/* One of its programs has the action. */
int host_card_has_verb(int id, int verb);
/* The End Phase has the same kind of trigger as the Standby Phase: the step machine of the end phase says which one is on. */
extern int host_end_phase;
/* Effect i of the card (0..HOST_EFFECTS-1), for the continuous ones, which add up. */
const unsigned char *host_card_program_at(int id, int i);

/* Whether a card belongs to archetype n of a filter (1..32), 0 = any card. For the game's own cards its lists decide, or their name. */
int host_in_archetype(int card, int n);
/* The families the game has a list of its cards for (card_groups.c, card_db.c). A card of the player that belongs to one is in that list
   too, for every rule and effect of the game. The order is the one of FAMILIES in duel/content/patch-js/card_writer.js. */
enum HOST_FAMILY {
    HOST_FAMILY_TOON, HOST_FAMILY_ARCHFIEND, HOST_FAMILY_GRAVEKEEPER, HOST_FAMILY_GUARDIAN, HOST_FAMILY_DARK_SCORPION,
    HOST_FAMILY_AMAZONESS, HOST_FAMILY_NINJA, HOST_FAMILY_LV, HOST_FAMILY_ELEMENTAL_HERO, HOST_FAMILY_DESTINY_HERO,
    HOST_FAMILY_OJAMA, HOST_FAMILY_BATTERYMAN, HOST_FAMILY_DARK_WORLD, HOST_FAMILY_B_E_S, HOST_FAMILY_ANCIENT_GEAR,
    HOST_FAMILY_SPHINX, HOST_FAMILY_MACHINA, HOST_FAMILY_HARPIE, HOST_FAMILY_ROID, HOST_FAMILY_VEHICROID,
    HOST_FAMILY_CHRYSALIS, HOST_FAMILY_NEO_SPACIAN, HOST_FAMILY_ALIEN, HOST_FAMILY_WHITE_KNIGHT, HOST_FAMILY_PHANTOM_BEAST,
    HOST_FAMILIES
};
int host_in_family(int card, int family);

/* The card has an effect by hand for both players' turns: the game lets it answer like its own Quick Effects. */
int host_card_quick(int id);

/* 1 when the card has an effect for the moment it is flipped: the game treats it as one of its Flip monsters. */
int host_card_flips(int id);

/* What a monster can and cannot do as long as it is face-up. The order is the one of RULES in duel/content/patch-js/card_writer.js. */
enum HOST_RULE {
    HOST_RULE_CANNOT_ATTACK, HOST_RULE_CANNOT_CHANGE_POSITION, HOST_RULE_NOT_TRIBUTED_FOR_SUMMON, HOST_RULE_NOT_TARGETED,
    HOST_RULE_NOT_DESTROYED_BY_EFFECTS, HOST_RULE_NOT_BANISHED, HOST_RULE_UNAFFECTED_BY_SPELLS, HOST_RULE_UNAFFECTED_BY_TRAPS,
    HOST_RULE_CANNOT_CHANGE_CONTROL, HOST_RULE_NOT_TRIBUTED, HOST_RULE_NOT_DESTROYED_BY_BATTLE, HOST_RULE_TWO_ATTACKS,
    HOST_RULE_DIRECT_ATTACK, HOST_RULE_PIERCING, HOST_RULE_NO_BATTLE_DAMAGE,
    HOST_RULES
};
int host_card_rule(int id, int rule);
/* include/host_effects.h: the face-up monster in the zone has the rule, by itself or by its Equip Spells. */
int host_slot_rule(unsigned int p, int z, int rule);
/* What the continuous effects of the cards of the player add to the ATK and DEF of monster z of player p: by itself, by the cards on the
   field and by its Equip Spells are told apart, for the immunity of the game. Also include/host_effects.h. */
void host_stats_own(unsigned int p, int z, int *atk, int *def);
void host_stats_field(unsigned int p, int z, unsigned int q, int i, int *atk, int *def);
void host_stats_equip(unsigned int p, int z, unsigned int q, int i, int *atk, int *def);

/* The GIM with the small pictures when `page` is HOST_CARDS_TILE_PAGE, else 0. */
void *host_card_atlas(int page);

/* The card whose effect a card of the player uses (patch file original-effect.txt), as the number the duel's effect tables are
   sorted by; the same number when the card is the game's or has no donor. Only duel_card_desc (libduel_eng) asks, when the card has no
   effect of its own for the moment. */
int host_card_effect_donor(int id);

#endif
