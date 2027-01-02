/* Cards added by the player (platform/pc/cards.c). Only for the port: the game's sources include it outside of mwcc. */
#ifndef HOST_CARDS_H
#define HOST_CARDS_H

#define HOST_RENTED_MAX 50         /* cards rented at once; the game has 3 */
#define HOST_CARDS_MAX 1600       /* the free numbers of card_ids.h. The save has 2600 records and the game uses 2480: those after them are src/BOOT/inv.c's own */
#define HOST_CARDS_TILE_PAGE 100  /* first page of the small pictures; the game's atlas has 7 */
#define HOST_CARDS_TILES 184      /* on a page */
#define HOST_CARDS_OWNED 3        /* copies the player always has, but for a card that has to be found */
#define HOST_CARDS_LIST 4080      /* entries for a list that can hold every card: 2480 and HOST_CARDS_MAX */
#define HOST_CARDS_TOKENS 128     /* Tokens of the player with a picture in a duel */

struct CardDb;

/* The end of the card numbers for a loop over all of them: 6958 as in the game, more when a card of the player has a higher one. */
int host_cards_end(void);
/* Entries for a list of every card that is there now, at least 2600. */
int host_cards_rows(void);

/* The records of the inventory after those of the save (src/BOOT/inv.c). They are in the same file, after what the game writes (platform/pc/utility.c). */
void host_inv_reset(void);                                      /* a new game */
int host_inv_changed(void);                                     /* since the last time it was asked */
int host_inv_write(unsigned char *out, int room);               /* -> bytes, 0 when no card needs them */
void host_inv_read(const unsigned char *from, int size);        /* what a file had there, 0 bytes: nothing. Kept until: */
void host_inv_loaded(void);                                     /* the game takes the save it read */
extern unsigned char *host_banlist_limits;                           /* for a card of the player: what the list in use says, by number (platform/pc/banlists.c); 0: nothing */
#define HOST_INV_BYTES (16 + 4 * HOST_CARDS_LIST)

/* After the game's tables are bound: extends them when a card file is there. */
void host_cards_install(struct CardDb *db);

/* 0..HOST_CARDS_MAX-1 for a card of the player, -1 for every other number. */
int host_card_slot(int id);
/* The number of the card in that slot, 0 when there is none: in decks, packs and lists. One that replaces a card of the game has the number of that card there. */
int host_card_number(int slot);
int host_card_duel_number(int slot);   /* the number it has in a duel, always a free one */
int host_card_shown(int id);           /* the slot of the card of the player that gives this number its look, also of an edited card of the game; -1 */
int host_card_in_duel(int id);         /* the number a card of a deck gets when the duel begins: another one only for a card of the game that is edited */
int host_card_original(int id);        /* the card of the game that a card of the player replaces, else the same number */

/* Name (0) or text (1) of a table row, 0 when the row is the game's. */
unsigned short *host_card_text(int row, int desc);

/* Illustration: a GIM like the slots of cardh (0) or a raw 64x64 DXT1 like those of cardm (1); 0 when the card is the game's. */
void *host_card_picture(int id, int medium);

/* The color its author has chosen for the frame of a monster: 0 that of its kind, 1 red, 2 blue, 3 yellow. */
#define HOST_FRAMES 3
int host_card_frame(int id);
/* platform/pc/frames.c: after the texture of the frame of a Normal Monster, its palette in that color. */
void *host_frame_palette(void *list, void *gim, int frame);

/* Position in the atlas of small pictures as the lists store it (page * 391 + tile), -1 when the card is the game's. */
int host_card_tile(int id);

/* An effect of a card is a program, made by the page (platform/web/ui/lib/game_cards.js has the layout) and run by
   include/host_effects.h: when, a condition, a cost and up to three actions. Its first word says when (8 bits), flags, the number of
   actions and the kind of cost. */
#define HOST_EFFECT_WHEN(e) ((e) & 255)
#define HOST_EFFECT_OPTIONAL(e) ((e) >> 8 & 1)
#define HOST_EFFECT_QUICK(e) ((e) >> 9 & 1)

#define HOST_EFFECTS 8             /* per card */
#define HOST_PROGRAM_STEPS 5
#define HOST_PROGRAM_HEAD 136
#define HOST_PROGRAM_STEP 96
#define HOST_FILTER_BYTES 20
#define HOST_KIND_FLIP 64          /* byte 0 of a filter: a monster with an effect for when it is flipped */

enum { HOST_COST_NONE, HOST_COST_LIFE, HOST_COST_DISCARD, HOST_COST_TRIBUTE_SELF /* the card itself */, HOST_COST_TRIBUTE,
       HOST_COST_BANISH_GRAVE, HOST_COST_SEND_FIELD, HOST_COST_COUNTERS /* of the card itself */, HOST_COST_HALF_LIFE,
       HOST_COST_TO_HAND /* cards of the field */, HOST_COST_TO_DECK /* of the hand */, HOST_COST_BANISH_HAND, HOST_COST_BANISH_FIELD,
       HOST_COST_MILL /* the top cards of the deck */, HOST_COST_SEND_DECK /* cards of the deck to the Graveyard */, HOST_COST_GRAVE_TO_DECK,
       HOST_COST_BANISH_SELF /* the card itself, from the field */, HOST_COST_SELF_TO_HAND, HOST_COST_SEND_SELF /* to the Graveyard */, HOST_COST_REVEAL /* cards of the hand */,
       HOST_COST_MOVE /* cards of the zones of byte 3, of the side of byte 1, go where byte 2 says (HOST_TO_*); only in a list */, HOST_COSTS = HOST_COST_MOVE,
       HOST_COST_LIST = 31 /* those after the actions */ };
enum { HOST_IF_NONE, HOST_IF_COUNT, HOST_IF_LIFE, HOST_IF_COUNTERS /* on the card itself */, HOST_IF_CARD /* the card of byte 7 (HOST_OF_*) is, or with byte 8 is not, what the filter says */,
       HOST_IF_DID /* only in a list: something has happened, include/host_history.h */, HOST_IF_COMPARE /* you against the opponent: byte 1 cards or life
       points, byte 2 more, fewer, as many */, HOST_IF_PHASE /* byte 1 whose turn, byte 3 a bit for each phase */, HOST_IF_USED /* how many cards were used for the Summon of this card, of those that fit */,
       HOST_IF_CHAIN /* the number of its link in the chain; after a chain, how many links that had */,
       HOST_IF_BATTLE /* a monster battles now, from the declaration of the attack on: byte 1 of whom (3 the card itself), byte 3 HOST_ROLE_* */, 
       HOST_IF_THROWN /* the result of the last throw of this card since it is on the field: heads, or the number of the die. Without a throw it is not met */, HOST_IFS = HOST_IF_THROWN, HOST_IF_LIST = 31 };
enum { HOST_TO_GRAVEYARD, HOST_TO_BANISHED, HOST_TO_HAND, HOST_TO_DECK, HOST_TO_TRIBUTE /* monsters of the field */, HOST_TO_LAST = HOST_TO_TRIBUTE };
/* More than one condition, or cost: a list of clauses after the actions, first the conditions (byte 90 of the program says how many), then the
   costs (byte 91). A clause: 0 kind, 1-5 as bytes 7 to 11 of the program (4 u16 number), 6 and 7 for HOST_IF_DID, 8 it begins with "or" (else "and",
   which binds more), 9 a cost of up to that many cards, 10 the text of a way to pay (u32 at 12), 16 filter, 36 where what happened comes from. */
#define HOST_CLAUSE 84
/* Where an event comes from, at byte 86 of a program and 36 of a clause: 0 whose card did it (1 its player's, 2 the opponent's, 3 the card itself),
   and masks: 1 why, 2 from which zones, 3 how it was Summoned, and to which zones (byte 92 of a program, 40 of a clause). Then the filter of the card
   that did it (96, 44) and of one of the monsters used for the Summon (116, 64). include/host_causes.h */
#define HOST_CAUSE_BLOCK 86
#define HOST_CAUSE_TO 92
#define HOST_CAUSE_DOER 96
#define HOST_CAUSE_USED 116
#define HOST_CLAUSES 5
/* The bits of a filter that are free elsewhere: which of those that fit (byte 4), what has happened to the card (byte 5) and how (byte 7). */
#define HOST_RANK(f) ((f)[4] >> 4)
enum { HOST_RANK_HIGH_ATK = 1, HOST_RANK_LOW_ATK, HOST_RANK_HIGH_DEF, HOST_RANK_LOW_DEF, HOST_RANK_HIGH_LEVEL, HOST_RANK_LOW_LEVEL };
#define HOST_WAS(f) ((f)[5] >> 4)
enum { HOST_WAS_DESTROYED_BATTLE = 1, HOST_WAS_DESTROYED_EFFECT, HOST_WAS_DESTROYED, HOST_WAS_SENT, HOST_WAS_SPECIAL, HOST_WAS_NORMAL, HOST_WAS_TRIBUTE_SUMMONED, HOST_WAS_FLIPPED,
       HOST_WAS_ATTACKED /* it has attacked */, HOST_WAS_BANISHED, HOST_WAS_TRIBUTED, HOST_WAS_DISCARDED, HOST_WAS_EQUIPPED /* it has an Equip Card */, HOST_WAS_COUNTERS /* it has counters */,
       HOST_WAS_LINKED /* the card that asks is linked to it: include/host_links.h */, HOST_WAS_END = HOST_WAS_LINKED };
/* Byte 94 of an action: the cards it takes are linked to this card, and what happens to them when this card leaves the field. */
#define HOST_STEP_LINK 94
#define HOST_STEP_RESULTS(s) ((s)[85] >> 1)        /* a bit for each result of the throw with which the action happens, 0 always: heads (0 to 3), or 1 to 6 of the die */
#define HOST_THEY_CHOOSE 2          /* byte 61 of the program: 0 all the actions, 1 the player chooses one of them, 2 the opponent does */
#define HOST_LUCK_EACH 14          /* of the program: 0 the throw decides whether all happens; 1 to 3 throws (a die: 1), each action says its results */
#define HOST_STEP_MAYBE 95         /* 1: the effect can be used when this action is not possible */
enum { HOST_LINK_KEEP = 1, HOST_LINK_DESTROY, HOST_LINK_BANISH, HOST_LINK_HAND, HOST_LINK_DECK, HOST_LINK_GRAVEYARD, HOST_LINK_CONTROL /* back to its owner */, HOST_LINK_LAST = HOST_LINK_CONTROL };
enum { HOST_WAS_THIS_TURN = 32, HOST_WAS_BY_THIS = 64, HOST_NAMES_DIFFER = 128 };
/* Byte 93 of an action: it takes as many cards as the number that bytes 5, 6 and 36 count, for each of byte 3. */
#define HOST_STEP_NUMBER 93
/* What a condition can ask about. From 32 on it is a player who does it, and points are counted. */
enum { HOST_DID_ATTACKED = 1, HOST_DID_WAS_ATTACKED, HOST_DID_DESTROYED_MONSTER /* by battle */, HOST_DID_BATTLE_DAMAGE, HOST_DID_NORMAL_SUMMONED, HOST_DID_FLIP_SUMMONED,
       HOST_DID_SPECIAL_SUMMONED, HOST_DID_ACTIVATED, HOST_DID_TARGETED, HOST_DID_WAS_DESTROYED, HOST_DID_SENT, HOST_DID_WAS_BANISHED, HOST_DID_DISCARDED,
       HOST_DID_TRIBUTED, HOST_DID_LEFT, HOST_DID_TO_HAND, HOST_DID_DRAWN, HOST_DID_TO_DECK, HOST_DID_CONTROL /* the other player took it */,
       HOST_DID_POSITION, HOST_DID_NEGATED /* its activation or effect */, HOST_DID_CARDS = HOST_DID_NEGATED,
       HOST_DID_GAINED = 32, HOST_DID_DAMAGED, HOST_DID_BATTLE_DAMAGED, HOST_DID_EFFECT_DAMAGED, HOST_DID_PAID, HOST_DID_END = HOST_DID_PAID };
enum { HOST_IN_TURN, HOST_IN_LAST_TURN, HOST_IN_DUEL, HOST_IN_STAY /* since the card itself was Summoned */ };
void host_duel_starts(void);
void host_did(int what, unsigned int p, int uid);
void host_player_did(int what, unsigned int p, int n);
/* Byte 64 of a program: how often, for all copies of the card together. Byte 65, for HOST_WHEN_INSTEAD: what it saves from. */
enum { HOST_LIMIT_NONE, HOST_LIMIT_TURN, HOST_LIMIT_DUEL };
enum { HOST_BY_ANY, HOST_BY_BATTLE, HOST_BY_EFFECTS, HOST_BY_GAIN /* HOST_VERB_DAMAGE_RULE: life points gained, no damage */, HOST_BY_OTHER = 4 /* and another monster would be destroyed: of the side at 60, one that fits the filter at 66 */ };
/* Bytes 64 to 85 of an action: only if the card of byte 84 (HOST_OF_*) fits the filter at 64, or with byte 85 does not. */

enum { HOST_WHEN_NORMAL_SUMMON = 1, HOST_WHEN_SUMMON, HOST_WHEN_DESTROYED_BATTLE, HOST_WHEN_MANUAL, HOST_WHEN_ALWAYS,
       HOST_WHEN_BORROWED /* never in a program */,
       HOST_WHEN_ATTACKS, HOST_WHEN_TO_GRAVEYARD, HOST_WHEN_STANDBY, HOST_WHEN_FLIPPED,
       /* the activation of a Spell or Trap: freely, or in answer to an attack, a Summon, another card of the opponent */
       HOST_WHEN_ACTIVATED, HOST_WHEN_THEY_ATTACK, HOST_WHEN_THEY_SUMMON, HOST_WHEN_THEY_ACTIVATE,
       HOST_WHEN_EQUIPPED /* like HOST_WHEN_ALWAYS, for the monster that has the Equip Spell */,
       HOST_WHEN_DISCARDED, HOST_WHEN_MILLED, HOST_WHEN_DESTROYED, HOST_WHEN_DESTROYED_EFFECT, HOST_WHEN_END_PHASE,
       HOST_WHEN_LEAVES, HOST_WHEN_BANISHED, HOST_WHEN_DAMAGE /* battle damage to the opponent */, HOST_WHEN_DESTROYS /* a monster, by battle */,
       HOST_WHEN_WATCH_SUMMON /* another monster is Summoned */, HOST_WHEN_SPELL /* a Spell has resolved */, HOST_WHEN_DRAWN,
       HOST_WHEN_TARGETED, HOST_WHEN_THEY_TRY /* a Trap: a Summon that can still be negated */, HOST_WHEN_INSTEAD /* it would be destroyed: it is not, and this happens */, HOST_WHEN_LAST = HOST_WHEN_INSTEAD,
       /* 31 marks a script. What happens to other cards, and to a player (byte 60: whose) */
       HOST_WHEN_OTHER_DESTROYED = 32, HOST_WHEN_OTHER_SENT, HOST_WHEN_OTHER_BANISHED, HOST_WHEN_OTHER_ATTACKS,
       HOST_WHEN_PLAYER_DRAWS, HOST_WHEN_PLAYER_GAINS, HOST_WHEN_PLAYER_DAMAGED, HOST_WHEN_ATTACKED /* it is the target of an attack */,
       /* to the card itself: to the hand (not drawn), into the deck, the other player takes it, its battle position changes, it is negated */
       HOST_WHEN_TO_HAND, HOST_WHEN_TO_DECK, HOST_WHEN_CONTROL, HOST_WHEN_POSITION, HOST_WHEN_NEGATED,
       HOST_WHEN_OTHER_TO_HAND, HOST_WHEN_OTHER_TO_DECK,
       /* it battles a monster: before the damage is calculated, and after what the battle has destroyed is gone; byte 60: HOST_ROLE_*. Of an Equip Spell: its monster */
       HOST_WHEN_BATTLES, HOST_WHEN_BATTLED,
       HOST_WHEN_BATTLE_END /* at the end of the Battle Phase, byte 60: of whose turn */, HOST_WHEN_DRAW_PHASE /* instead of the normal draw */,
       HOST_WHEN_OTHER_BATTLES /* a monster of byte 60: when the damage is calculated, also in a direct attack */, HOST_WHEN_OTHER_POSITION, HOST_WHEN_CHAIN_OVER /* of two or more links */,
       HOST_WHEN_OWN_SUMMON /* no moment: the monster can be Special Summoned from the hand, a Fusion Monster from the extra deck, by paying the cost when the
          condition is met. No chain. Its only action is HOST_VERB_COMES */, HOST_WHEN_END = HOST_WHEN_OWN_SUMMON };
enum { HOST_VERB_DAMAGE = 1, HOST_VERB_GAIN_LP, HOST_VERB_DRAW, HOST_VERB_MILL, HOST_VERB_DESTROY, HOST_VERB_BANISH, HOST_VERB_SEND,
       HOST_VERB_TO_HAND, HOST_VERB_TO_DECK, HOST_VERB_SUMMON, HOST_VERB_ATK, HOST_VERB_DEF, HOST_VERB_POSITION, HOST_VERB_FACE_DOWN,
       HOST_VERB_FACE_UP, HOST_VERB_CONTROL, HOST_VERB_NEGATE, HOST_VERB_FUSION, HOST_VERB_RITUAL, HOST_VERB_RULE,
       HOST_VERB_NEGATE_ATTACK, HOST_VERB_END_BATTLE, HOST_VERB_NEGATE_SUMMON, HOST_VERB_DISABLE /* negate the effects of a card */,
       HOST_VERB_LEVEL, HOST_VERB_ATTRIBUTE, HOST_VERB_RACE, HOST_VERB_TOKEN, HOST_VERB_COUNTER, HOST_VERB_FORBID, HOST_VERB_LOOK_HAND,
       HOST_VERB_LOOK_DECK, HOST_VERB_ORDER, HOST_VERB_EQUIP, HOST_VERB_SWAP, HOST_VERB_LAST = HOST_VERB_SWAP,
       HOST_VERB_NOTHING = 37 /* the effect is only its cost; 36 is in host_script.h */,
       HOST_VERB_CHOOSE /* cards for the next actions */, HOST_VERB_LIFE /* points set, doubled or halved */,
       /* what holds for a player; byte 12: HOST_DAMAGE_*, byte 13: HOST_BY_* */
       HOST_VERB_DAMAGE_RULE, HOST_VERB_MORE_SUMMONS, HOST_VERB_HAND_LIMIT, HOST_VERB_DRAW_MORE, HOST_VERB_WIN,
       HOST_VERB_UNION /* the card itself becomes an equipment of the monster; from there: back as a monster */,
       HOST_VERB_IMMUNE /* to the effects of cards that fit the filter of "for each", of the side at 5; HOST_STEP_EXCEPT: that do not fit */, 
       HOST_VERB_BANISH_INSTEAD /* the cards of a player are banished instead of going to the Graveyard */, HOST_VERB_DISCARD,
       HOST_VERB_PLACE /* a Spell or Trap onto the field, face-down with HOST_STEP_FACE_DOWN */, HOST_VERB_MOVE /* to another zone of the same field */,
       HOST_VERB_ATTACK_AGAIN /* a monster that has attacked can do it once more */, HOST_VERB_SWAP_STATS /* its ATK and DEF */,
       HOST_VERB_ATTACH /* an Equip Spell that is activated goes to a monster of the field, or to one that it Special Summons from the Graveyard */, 
       /* as long as the card is there: the battle damage of a monster (byte 12 HOST_DAMAGE_*, byte 13: 0 what it inflicts, 1 what its player takes from its
          battles); what its player pays to attack with it (life points, or with byte 12 a monster) */
       HOST_VERB_BATTLE_DAMAGE, HOST_VERB_ATTACK_COST,
       HOST_VERB_RETARGET /* the monster is attacked instead */, HOST_VERB_ATTACK_PLAYER /* the attack becomes a direct one */,
       HOST_VERB_PERISH /* as long as the card is there and the condition is met: it is destroyed */, HOST_VERB_PAY /* life points, as an action */,
       HOST_VERB_REVEAL /* cards of the hand */,
       HOST_VERB_TRIBUTES /* a Normal Summon with other Tributes: how many (byte 8, or so many fewer without HOST_MODE_SET), which (36). Of the card itself, in the hand, or of those that fit 16 */,
       HOST_VERB_TWO_TRIBUTES /* it counts as two for a monster that fits 36 */, HOST_VERB_SUMMON_IF /* the card itself: Summons of byte 12 only when the condition is met */,
       HOST_VERB_COMES /* only for HOST_WHEN_OWN_SUMMON; byte 63: to the field of the opponent */, HOST_VERB_BECOMES /* a Continuous Trap comes to the Monster Zone as a monster with the values of a Token, and is still a Trap */,
       HOST_VERB_DECLARE /* byte 12: HOST_DECLARE_*, byte 1: who */,
       HOST_VERB_EXCAVATE /* the top cards of a deck are shown: byte 8 of them, or with byte 13 as many as it takes until so many fit the filter */,
       HOST_VERB_OPEN_HAND /* as long as the card is there: the other player sees this hand */,
       HOST_VERB_RITUAL_MATERIAL /* the card itself, for a Ritual Monster that fits 36: byte 12 HOST_MATERIAL_* */,
       HOST_VERB_WEAR /* the card itself, from wherever it is, becomes an equipment of the monster */,
       HOST_VERB_LAY /* monsters go face-up to the Spell and Trap Zone of the player, as Continuous Spells */, HOST_VERB_NAME /* the card has the name of the one in the filter at 36, or with byte 13 of the one chosen before; of one that holds byte 12: HOST_NAME_* */,
       HOST_VERB_WAKE /* a Gemini is an Effect Monster from now on; the card itself: by the Normal Summon of its player */, 
       HOST_VERB_BLOCK /* byte 8 free zones of the kind in byte 4 cannot be used as long as the card is there */, 
       HOST_VERB_ONE_KIND /* the monsters of a player have one type (byte 12: 1) or attribute (2); the others go to the Graveyard */, 
       HOST_VERB_COPY /* the card itself has the name and the effects of the monster this action takes, instead of its own */, 
       HOST_VERB_AGAIN /* the Spell or Trap itself is Set again when it has resolved, instead of going to the Graveyard */,
       HOST_VERB_THROW /* nothing: the throw of the effect is all it is for, HOST_IF_THROWN */, 
       HOST_VERB_GIVE /* monsters of the field have the effects of this card with HOST_PROGRAM_GIVEN from now on */, HOST_VERB_USE /* what a monster can be Tributed or used for: HOST_USE_ in 12, the cards that fit 36 */, HOST_VERB_END = HOST_VERB_USE };
enum { HOST_USE_SUMMON = 1 /* a Tribute Summon */, HOST_USE_COST = 2 /* a Tribute for a cost or an effect */, HOST_USE_RITUAL = 4, HOST_USE_FUSION = 8, HOST_USE_ANY = 15,
       HOST_USE_NEVER = 1 /* 13: not for them, instead of only for them */, HOST_USE_ALONE = 2 /* and for none of the other uses */ };
int host_zone_blocked(unsigned int p, int z);
enum { HOST_NAME_FIELD = 1, HOST_NAME_GRAVEYARD = 2 };
/* The card whose name card id in zone z has now, or card i of the Graveyard: itself, or another one. */
int host_field_name(unsigned int p, int z, int id);
int host_grave_name(unsigned int p, int i);
/* These are done one card after the other, also on the field. */
#define HOST_ONE_BY_ONE(verb) ((verb) == HOST_VERB_EQUIP || (verb) == HOST_VERB_WEAR || (verb) == HOST_VERB_LAY || (verb) == HOST_VERB_SUMMON || (verb) == HOST_VERB_COPY)
/* A Spell or Trap that is on a monster, or a monster that became one of these: it stays when its effect is over. */
int host_stays_on(unsigned int p, int z, int uid);
/* Byte 13 of HOST_VERB_RITUAL and HOST_VERB_FUSION; the first is for a Ritual Summon: the levels are just the level of the monster, not more. */
enum { HOST_BY_LEVEL_EXACT = 1, HOST_OF_BOTH_FIELDS = 2, HOST_WITH_ITSELF = 4,
       HOST_WITHOUT_SPELL = 8 /* a Fusion Summon: also the monsters of the game that no Fusion Spell can bring, as XYZ-Dragon Cannon */ };
enum { HOST_MATERIAL_WHOLE = 1 /* it is enough alone */, HOST_MATERIAL_GRAVEYARD /* it can be banished from the Graveyard for it */ };
/* Byte 12 of HOST_VERB_DECLARE. A kind of card is 0 monster, 1 Spell, 2 Trap. */
enum { HOST_DECLARE_RACE = 1, HOST_DECLARE_ATTRIBUTE, HOST_DECLARE_LEVEL, HOST_DECLARE_KIND, HOST_DECLARE_NAME, HOST_DECLARE_LAST = HOST_DECLARE_NAME };
#define HOST_IS_DECLARED 31        /* byte 61 of HOST_VERB_ATTRIBUTE and _RACE: the declared one */
/* The last thing of this kind that was declared for card uid, 0 = none. */
int host_declared_value(int uid, int kind);
/* The action with those values when Trap id has one, else 0: 12 type, 13 Level, u16 14 DEF, s16 8 ATK, 61 attribute. */
const unsigned char *host_trap_monster(int id);
/* Byte 12 of HOST_VERB_COMES: not after a Normal Summon or Set, and none in the rest of the turn. */
#define HOST_COMES_ALONE 12
/* Bytes 12 and 13 of HOST_VERB_TRIBUTES: instead of the usual Tributes, not beside them; not to Set it. */
enum { HOST_TRIBUTES_ONLY = 12, HOST_TRIBUTES_NOT_SET = 13 };
/* Of a card of the hand with such an effect: the Normal Summons it can have, as duel_08827DA4 (sum and set are its bits); the steps of one. */
int host_tribute_rules(unsigned int p, int uid);
unsigned int host_tribute_can(unsigned int p, int uid, int mode, int tribute, unsigned int sum, unsigned int set);
int host_tribute_step(void);
int host_computer_acts(unsigned int p);
int host_computer_wants(void *act, void *link);                 /* DuelAct */
int host_computer_target(void *act);
int host_computer_agrees(void *act);                            /* 1 yes, 0 no, -1 not one of these cards */
extern int host_think_guesses, host_computer_answers_well;
extern int host_computer_thinks, host_think_dry, host_thinking, host_think_tries;  /* include/host_think.h */
int host_computer_plans(unsigned int p);
int host_computer_comes(int id, int does);
int host_think_zone(unsigned int mask);
int host_think_hides(unsigned int p);                          /* a trial of the other player runs: player p does not answer */
int host_think_card(void);
int host_plan_card(unsigned int p, int id);
extern int host_computer_votes;                                 /* bit p: the computer as player p weighs what the player's own cards do (host_computer.h) */
int host_two_tributes(unsigned int p, int id, unsigned int q, int z);
/* What a monster can be used for (HOST_VERB_USE). use: one HOST_USE_; id: the card it is for, 0 when it is not known yet */
int host_use_ok(unsigned int q, int z, int use, int id);
int host_tribute_by(int id);                                    /* the card whose effect or cost asks for Tributes from now on; the one before */
int host_tribute_now(unsigned int q, int z);
int host_tributable(unsigned int p, unsigned int q, int z);     /* duel_tributable, whatever it is for */
int host_tributable_by(int id, unsigned int p, unsigned int q, int z);
int host_can_tribute_for(int id, unsigned int p, unsigned int q, int z);
void host_ritual_for(int id);
int host_tributable_rite(unsigned int p, unsigned int q, int z);
/* A Normal Summon more is only for some monsters: 1 when uid is none of them. Then: it is used. */
int host_summon_refused(unsigned int p, int uid);
void host_summon_used(unsigned int p, int uid);
/* Byte 91 of an action: a change until the end of a turn holds for so many turns more. */
#define HOST_STEP_TURNS 91
#define HOST_TURNS_BATTLE 14           /* there: until the end of the damage step, at the latest until the end of the turn */
void host_battle_left(void);           /* a battle is over, or a phase begins */
/* Byte 92, of a prohibition of Summons as long as a card is there: for all monsters but those that fit the filter. */
#define HOST_STEP_EXCEPT 92
/* The phases that cards also wait for in the hand, in the Graveyard or banished: host_phase. */
enum { HOST_PHASE_DRAW, HOST_PHASE_STANDBY, HOST_PHASE_BATTLE_END = 3, HOST_PHASE_END = 5 };
/* No card but itself can be activated when the monster in this zone is Summoned (HOST_RULE_SUMMON_UNANSWERED). */
int host_summon_quiet(unsigned int p, int z);
/* From here on, until 0 is given, only effects of card uid start; host_quiet: 1 when one of card uid has to wait for that. */
void host_be_quiet(int uid);
int host_quiet(int uid);
/* The phase begins, or the Battle Phase ends: 1 when effects have been told, once in a turn. */
int host_phase(int phase);
/* Player p does not draw: an effect has taken the place of it. */
int host_no_draw(unsigned int p);
/* A card of the player is destroyed because its own condition says so: 1 while there is one. */
int host_perishes(void);
/* The card a monster on the field is for its name and effects: itself, or the one it copies. slot: a DuelSlot. */
int host_copy_of(const void *slot);
/* Player p cannot Normal (what: HOST_FORBID_NORMAL_SUMMON) or Special Summon monster id: a prohibition with a filter. */
int host_forbids_summon(unsigned int p, int id, int what);
/* It can only be Set. tributes: it needs some. */
int host_forbids_face_up(unsigned int p, int id, int tributes);
/* Byte 90 of an action with HOST_OF_FOE, and byte 60 of a program for HOST_WHEN_BATTLES. */
enum { HOST_ROLE_ANY, HOST_ROLE_ATTACKER, HOST_ROLE_TARGET, HOST_ROLE_DIRECT /* it attacks the player: there is no other monster */ };
enum { HOST_DAMAGE_NONE = 1, HOST_DAMAGE_HALF, HOST_DAMAGE_DOUBLE, HOST_DAMAGE_REFLECT, HOST_DAMAGE_TURN /* damage is gained, a gain is damage */ };
/* What the rules of player p make of points: n, how many it is now. HOST_POINTS_REFLECT: for the other player, HOST_POINTS_TURN: the other way round. */
enum { HOST_POINTS_REFLECT = 1, HOST_POINTS_TURN };
enum { HOST_PICK_CHOOSE, HOST_PICK_ALL, HOST_PICK_RANDOM, HOST_PICK_SELF, HOST_PICK_CULPRIT, HOST_PICK_EQUIPPED /* the monster this Equip Spell is on, or was on until now */, HOST_PICK_CHOSEN /* by an action before */, HOST_PICK_USED /* the cards used for the Summon of this card */,
       HOST_PICK_OTHER /* the other card of an event: what is attacked, what the monster battles, what did it to the card that is gone */ };
/* Bytes 10 and 11 of an action: the amount is a percentage of this number, or points for each level. */
enum { HOST_OF_NOTHING, HOST_OF_SELF, HOST_OF_EACH /* the monster that changes */, HOST_OF_CHOSEN, HOST_OF_CULPRIT, HOST_OF_LIFE, HOST_OF_THEIR_LIFE, HOST_OF_PAID /* the cards that paid the cost */,
       HOST_OF_FOE /* only in "only if" of what holds: the monster it battles, while the damage is calculated */,
       HOST_OF_USED /* only an amount: the cards used for the Summon of this card, those that fit the filter at 36 */,
       HOST_OF_BEHIND, HOST_OF_AHEAD /* the life points the opponent, or the player, has more */, HOST_OF_EVENT /* the points the event is about */,
       HOST_OF_CARDS /* those bytes 5, 6 and 36 say, together */, HOST_OF_OTHER /* that of HOST_PICK_OTHER */ };
enum { HOST_STAT_LIFE, HOST_STAT_ATK, HOST_STAT_DEF, HOST_STAT_BASE_ATK, HOST_STAT_BASE_DEF, HOST_STAT_LEVEL, HOST_STAT_COUNTERS /* and the kind in the bits above */ };
#define HOST_STAT(b) ((b) & 7)
#define HOST_STAT_KIND(b) ((b) >> 3)
/* Kinds of counters: those of the game, then names that only the cards of players know (duel/content/patch-js/card_writer.js has the list). */
enum { HOST_COUNTER_SPELL, HOST_COUNTER_A, HOST_COUNTERS = 24, HOST_COUNTER_ANY = 31 };
/* A filter with HOST_WAS_COUNTERS, not compared with another card: the kind, and at least so many. */
#define HOST_FILTER_COUNTER(f) (HOST_LIKE(f) == 0 ? (f)[19] : 0)
#define HOST_FILTER_COUNTS(f) (HOST_LIKE(f) == 0 ? ((f)[18] >> 4) + 1 : 1)
/* Bytes 12 and 13 of HOST_VERB_COUNTER: the kind; 1, all of them are removed. */
int host_named_counters(unsigned int p, int z);
enum { HOST_SIDE_SELF, HOST_SIDE_OPPONENT, HOST_SIDE_BOTH };
enum { HOST_ZONE_MONSTER = 1, HOST_ZONE_SPELL_TRAP = 2, HOST_ZONE_HAND = 4, HOST_ZONE_DECK = 8, HOST_ZONE_GRAVEYARD = 16, HOST_ZONE_BANISHED = 32, HOST_ZONE_EXTRA = 64,
       HOST_ZONE_COUNTERS = 128 /* only to count: the counters on the card itself */,
       HOST_PER_PAID, HOST_PER_CHOSEN, HOST_PER_DIE /* also only to count: cards that paid, cards the actions before took, the die */,
       HOST_PER_USED /* cards used for the Summon of this card, that fit the filter at 36 */, HOST_PER_LINK /* the number of its link in the chain */ };

/* Byte 89 of an action: 1, the player can stop before all of the byte 3 cards are chosen ("up to"). */
/* Byte 88 of an action: it happens later, by itself. */
enum { HOST_LATER_NOT, HOST_LATER_END /* in the next End Phase */, HOST_LATER_STANDBY /* in the next Standby Phase of its player */ };
/* Byte 86 of an action. */
#define HOST_STEP_IGNORE 1         /* a Special Summon that does not ask for the Summoning conditions: the monster is not properly Summoned */
/* Several values in a filter or a material, of which a card needs one: an attribute byte is this and a bit for each, a type or an archetype byte
   this and the number of a mask, "one card" HOST_LIST and the number of a list (platform/pc/cards.c). */
#define HOST_SET 0x80
#define HOST_LIST 0x8000
#define HOST_LIST_CARDS 8
/* value is the one of the byte, or among the ones of its mask. */
int host_in_set(int value, int set);
int host_attribute_in(int attribute, int set);
/* The card is the one of n (slot + 1 of the player's, a number of the game), or among the ones of its list. */
int host_card_in(int card, int n);
/* For the programs that platform/pc/card_script.c makes: the byte for a mask, the number for a list; 0 when there is no room. */
int host_set_add(unsigned int mask);
int host_list_add(const unsigned short *cards, int n);
/* Byte 18 of a filter. */
#define HOST_FILTER_MATERIAL 1     /* in the Graveyard or banished, where it went as a Fusion Material */
/* Bits 1-3: the card is compared with another one, HOST_OF_SELF, _CHOSEN, _CULPRIT or _PAID (0 none). Bits 4 and 5: that one names it in its text (1), it names that one (2),
   one of the two (3). Bits 6 and 7, and in byte 19 bits 0, 1 for the ATK and 2, 3 for the DEF: its Level is higher (1), lower (2), the same (3).
   Byte 19 from bit 4: the same type, attribute, name, an archetype in common. Of several cards one has to be right in all of this. */
#define HOST_LIKE(f) ((f)[18] >> 1 & 7)
#define HOST_LIKE_NAMED(f) ((f)[18] >> 4 & 3)
/* In place of the other card: it is what was declared for this card, with bit 4 and was shown; it was shown by this effect. */
#define HOST_LIKE_DECLARED 5
#define HOST_LIKE_SHOWN 6
#define HOST_LIKE_COLUMN 32          /* with the number before: not that, but it is in the column of the card itself */
enum { HOST_LIKE_RACE = 16, HOST_LIKE_ATTRIBUTE = 32, HOST_LIKE_NAME = 64, HOST_LIKE_ARCHETYPE = 128 };
#define HOST_NAMES_MAX 8
/* The cards that card id of the player names in its text, at most HOST_NAMES_MAX. */
int host_card_names(int id, int *out);
/* For the lists of the game (card_id_remap_1a6c in card_groups.c), which have room for two: the LV monsters among them, or for a card of the
   game a card of the player that names it and has a higher Level. */
int host_lv_names(int id, int *out);

/* Byte 60 of an action. */
enum { HOST_STEP_IF_DID = 1 /* only when the action before did something */, HOST_STEP_KEEP = 2 /* negated but not destroyed */,
       HOST_STEP_TOP = 4, HOST_STEP_BOTTOM = 8 /* of the deck */, HOST_STEP_DEFENSE = 16, HOST_STEP_FACE_DOWN = 32,
       HOST_STEP_THEY_CHOOSE = 64, HOST_STEP_NO_TARGET = 128 };

/* What HOST_VERB_FORBID forbids a player. */
enum { HOST_FORBID_ATTACK, HOST_FORBID_BATTLE_PHASE, HOST_FORBID_SPELL_TRAP, HOST_FORBID_SPECIAL_SUMMON, HOST_FORBID_NORMAL_SUMMON,
       HOST_FORBID_DRAW /* his next Draw Phase */, HOST_FORBID_BATTLE_DAMAGE /* he takes none */,
       HOST_FORBID_MONSTERS /* to activate their effects */, HOST_FORBID_TURN /* he skips his next one */,
       HOST_FORBID_STANDBY, HOST_FORBID_MAIN_1, HOST_FORBID_MAIN_2, HOST_FORBID_SPELLS, HOST_FORBID_TRAPS /* one of the two of _SPELL_TRAP */,
       /* only as long as a card is there: cards from the Deck to the hand without drawing them, banish cards */
       HOST_FORBID_DECK_TO_HAND, HOST_FORBID_BANISH,
       HOST_FORBID_TRIBUTE_SUMMON /* also only as long as a card is there; to Set it is still allowed */, HOST_FORBIDS };
/* Those that can be about some cards only: Summons, and what is activated. */
#define HOST_FORBID_SUMMONS (1u << HOST_FORBID_SPECIAL_SUMMON | 1u << HOST_FORBID_NORMAL_SUMMON | 1u << HOST_FORBID_TRIBUTE_SUMMON)
#define HOST_FORBID_CARDS (1u << HOST_FORBID_SPELL_TRAP | 1u << HOST_FORBID_SPELLS | 1u << HOST_FORBID_TRAPS | 1u << HOST_FORBID_MONSTERS)

/* ATK or DEF until the end of the turn is an entry of kind 2 on the zone, with the number of the card and this word: points, bit 15 for DEF,
   bit 14 when they are taken away. */
#define HOST_BOOST_DEF 0x8000
#define HOST_BOOST_DOWN 0x4000
#define HOST_BOOST_POINTS(a) (((a) & HOST_BOOST_DOWN) ? -(int)((a) & 0x3FFF) : (int)((a) & 0x3FFF))
#define HOST_BOOST_MAX 0x2FFF
/* The same entries (kind 2 until the end of the turn, 3 while the card stays) carry the other changes too: a kind and a value. */
#define HOST_IS_CHANGE(a) (((a) & 0xF000) == 0x3000)
#define HOST_CHANGE(kind, value) (0x3000 | (kind) << 8 | ((value) & 0xFF))
enum { HOST_CHANGE_LEVEL_ADD, HOST_CHANGE_LEVEL, HOST_CHANGE_ATTRIBUTE, HOST_CHANGE_RACE, HOST_CHANGE_DISABLED, HOST_CHANGE_CONTROL };
/* The last such change of a zone, or `none`; for HOST_CHANGE_LEVEL_ADD the sum. (host_effects.h) */
int host_slot_change(unsigned int p, int z, int kind, int none);
int host_slot_level(unsigned int p, int z, int level);
/* An effect forbids player p something (HOST_FORBID_*). */
int host_forbidden(unsigned int p, int what);
/* Player p cannot activate Spell or Trap id. */
int host_forbids_card(unsigned int p, int id);
/* Player p cannot activate the effects of monster id. */
int host_forbids_effect(unsigned int p, int id);
/* Something happened on the field: the effects of the cards of the player that wait for it. ev: the event word of the game. */
void host_watch(int kind, unsigned int ev);
/* Player p has a Set card that negates Summons. */
int host_try_waits(unsigned int p);
void host_drawn(unsigned int p, void *card);                     /* DuelCard */
void host_banished(void *card, unsigned int ev);
void host_targeted(void *act);                                  /* DuelAct */
void host_battle_damage(unsigned int p, int z, unsigned int ev);
void host_battle_destroys(int uid, unsigned int ev);

/* Moments of a duel: the kinds of the game's triggers, and two that have none. */
enum { HOST_MOMENT_STANDBY = 5, HOST_MOMENT_NORMAL_SUMMON = 6, HOST_MOMENT_FLIP_SUMMON = 7, HOST_MOMENT_SPECIAL_SUMMON = 8,
       HOST_MOMENT_FLIPPED_POSITION = 0xB, HOST_MOMENT_FLIPPED = 0xC, HOST_MOMENT_ATTACK = 0x12, HOST_MOMENT_FLIPPED_BATTLE = 0x15,
       HOST_MOMENT_BATTLE = 0x16, HOST_MOMENT_FROM_FIELD = 0x1B, HOST_MOMENT_FROM_DECK = 0x1C, HOST_MOMENT_FROM_HAND = 0x1D,
       HOST_MOMENT_SENT = 0x1E /* from the hand by a rule, or by some effects from any pile */,
       HOST_MOMENT_SPELL = 0, HOST_MOMENT_DAMAGE = 0xF, HOST_MOMENT_TARGETED = 0x18, HOST_MOMENT_DRAWN = 0x19,
       HOST_MOMENT_TRY_NORMAL = 0x1F, HOST_MOMENT_TRY_SPECIAL = 0x21,
       HOST_MOMENT_MANUAL = 0x100, HOST_MOMENT_ALWAYS = 0x101, HOST_MOMENT_ACTIVATED = 0x102,
       /* the game's kind is that of the other card */
       HOST_MOMENT_WATCH_SUMMON = 0x103, HOST_MOMENT_DESTROYS = 0x104, HOST_MOMENT_BANISHED = 0x105, HOST_MOMENT_LEAVES = 0x106, HOST_MOMENT_INSTEAD = 0x107,
       /* kinds the game does not have */
       HOST_MOMENT_GONE = 0x30 /* another card was destroyed, sent to the Graveyard or banished */, HOST_MOMENT_PLAYER, HOST_MOMENT_ATTACKER,
       HOST_MOMENT_ATTACKED, HOST_MOMENT_SUMMON_SEEN, HOST_MOMENT_SPELL_SEEN /* a Summon and a Spell, for a card in the hand or the Graveyard */,
       HOST_MOMENT_TO_HAND /* from here on to the card itself */, HOST_MOMENT_TO_DECK, HOST_MOMENT_CONTROL, HOST_MOMENT_POSITION, HOST_MOMENT_NEGATED, HOST_MOMENT_BATTLES, HOST_MOMENT_BATTLED, HOST_MOMENT_PHASE /* also for the hand and the Graveyard */ };

/* What the card is; HOST_CARD_NONE for the game's cards. */
enum { HOST_CARD_NONE = -1, HOST_CARD_MAIN, HOST_CARD_FUSION, HOST_CARD_RITUAL, HOST_CARD_SPELL, HOST_CARD_TRAP };
int host_card_kind(int id);

/* 1 no Normal Summon and no Set. 2 effects may Special Summon it only after a proper Summon. 8 effects may never do it (a Fusion Monster). */
#define HOST_NO_NORMAL 1
#define HOST_RESTRICTED 2
#define HOST_IS_TOKEN 4            /* it is never in a deck: an effect puts it on the field */
#define HOST_EXCLUSIVE 8
#define HOST_SUBSTITUTES 16        /* a Fusion Monster: the monsters of the game that stand for a named material can do it; not in host_card_limits */
int host_card_substitutes(int id);  /* a bit for each material one can stand for */
int host_card_limits(int id);
int host_gives_back(unsigned int q, int z, int battle, int away);      /* include/host_computer.h */
int host_flip_wanted(unsigned int p, int z);       /* include/host_computer.h */
int host_battle_gives(unsigned int q, int z);      /* include/host_battle.h */
int host_answer_refused(void *act);   /* include/host_think.h: the computer keeps the card that it could answer with */
int host_common_attacker(void);    /* the same for one that is Summoned to attack: 1700 ATK, or the next lower */
int host_common_monster(void);     /* a Normal Monster of the game with about the numbers one usually has, 0 without one */
/* How many of it a deck can have, 0 to 3: the list of forbidden and limited cards. */
int host_card_copies(int id);
/* 1 for a card that the player has to find, in a pack or by its password: the save says how many there are. */
int host_card_found(int id);

/* Where an event comes from (include/host_causes.h). The game says it at the moment it happens. */
void host_acts(void *act, int pays);                             /* DuelAct: its effect is being paid for or resolves; 0: a rule of the game acts */
extern int host_hand_tribute;                                    /* the card that leaves the hand now is a Tribute */
void host_moved(unsigned int p, int uid, int from, int to, unsigned int flags);
void host_left(unsigned int p, int z, int uid, int to, int cause, unsigned int flags, int destroyed, int combat, int by_opponent);
void host_summoned(int uid, int id, int mode, int tributes, int proper);
void host_summon_uses(const unsigned short *uids, int n);       /* the Tributes of the Summon that has just begun */
void host_attack_declared(unsigned int p, int uid);
void host_battle_hurts(unsigned int p, int z);                  /* monster p,z does what follows in the battle; z < 0: over */
void host_control_moves(unsigned int from, int fz, unsigned int p, int z);      /* the monster goes to p,z */
void host_position_changes(unsigned int p, int z, int id, int turned);     /* id: the card that does it, 0 its player; turned: face-down */
void host_link_negated(void *act, void *by);                    /* DuelAct; by: the link that did it, or 0 */
void host_player_event(int what, unsigned int p, int n);         /* 1 draws, 2 gains life points, 3 takes damage, 4 in battle */
int host_later_step(int standby);                                /* one thing an effect has left for this phase; 1 when it did something */
unsigned int host_banishes(void);                                /* bits of duel_dfc10 */

/* The kinds of monster with rules of their own. The game does a part of them for every card of the kind, the rest is where its own cards are named. */
enum { HOST_CLASS_NONE, HOST_CLASS_TOON, HOST_CLASS_SPIRIT, HOST_CLASS_UNION, HOST_CLASS_GEMINI };
int host_gemini_asleep(unsigned int p, int z);
int host_card_class(int id);
/* End Phase: the Spirit in the zone goes back to the hand when it was Summoned or flipped in this turn; 1 when it did. */
int host_spirit_home(unsigned int p, int z);
/* Monster p,z is unaffected by what the card of `act` (DuelAct) does. */
int host_immune(void *act, unsigned int p, int z);
int host_stats_swapped(unsigned int p, int z);
int host_reach_there(unsigned int p, int z);
int host_out_of_reach(unsigned int p, int z, unsigned int q, int i);
/* The Equip Spell in zone q,i takes control of its monster. */
int host_equip_controls(unsigned int q, int i);

/* A Summon of its own (HOST_WAY_*) and the materials of it or of a Fusion Summon: how many, and whether a monster can be material i.
   place: 1 hand, 2 field, 4 Graveyard. */
enum { HOST_WAY_NONE, HOST_WAY_HAND, HOST_WAY_EXTRA };
enum { HOST_PLACE_HAND = 1, HOST_PLACE_FIELD = 2, HOST_PLACE_GRAVEYARD = 4 };
enum { HOST_CONSUME_GRAVEYARD = 1, HOST_CONSUME_BANISH, HOST_CONSUME_DECK };
int host_card_way(int id);
/* When the way from the hand is open; with a condition it may have no materials. */
enum { HOST_WAY_ALWAYS, HOST_WAY_NO_OWN_MONSTER, HOST_WAY_ONLY_THEIRS, HOST_WAY_TOON_WORLD };
int host_card_way_when(int id);
int host_card_consume(int id);
int host_card_materials(int id);
int host_material_fits(int id, int i, int card, int race, int attribute, int level, int place);

/* Name of a card of the game, 0 when the number has none or the game has not read its tables yet. */
unsigned short *host_original_name(int id);

/* The game's table of Ritual Monsters (words: monster 13 bits, Spell 13, level 6; ended by 0) with those of the player after it. */
void *host_rituals(void *game);
/* The card of player p is enough alone for the Ritual Summon of monster id. */
int host_ritual_whole(unsigned int p, int card, int uid, int id);
int host_ritual_whole_any(unsigned int p, int id);

/* include/host_effects.h: an own way of Summoning is possible now; one step of it (1 done, 0 goes on). */
int host_way_open(unsigned int p, int uid);
/* The Summon that has just been paid for goes to the field of the opponent. */
int host_way_theirs(int uid);
int host_way_step(void);

/* The effect of a card of the player at a moment: its program and its first word, 0 when it has none. With more than one
   for the same moment, the first. */
const unsigned char *host_card_program(int id, int moment);
/* The n-th of its programs for that moment. */
const unsigned char *host_card_program_nth(int id, int moment, int n);
/* How many of its HOST_EFFECTS places can have a program: the engine asks for them thousands of times in a turn. 0 for a card of the game. */
int host_card_effects(int id);
/* One of them has this HOST_WHEN_*. */
int host_card_when(int id, int moment, int when);
/* How many counters of a kind can be on it, 0 without a limit. */
int host_card_counters_max(int id);
/* It can have counters. */
int host_card_counters(int id);
/* One that the player can use while the card is in the hand (HOST_PROGRAM_HAND) or the Graveyard (HOST_PROGRAM_GRAVE), byte 1 of a program. */
#define HOST_PROGRAM_HAND 16
/* Byte 1 of a program: a Trap or Quick-Play Spell that is activated when what byte 0 says happens to another card or to a player. */
#define HOST_PROGRAM_ANSWER 64
/* Byte 1 of a program the player may refuse: it does not miss its timing when something else has happened since. */
#define HOST_PROGRAM_IN_TIME 128
int host_in_time(void *act);
/* Byte 15 of an effect by hand for both players' turns: what it answers (HOST_WHEN_THEY_*). In answers to an attack, a Summon or an activation byte 60
   is whose: 0 the opponent's, 1 of the player of the card, 2 both. For an activation byte 93: only one that targets HOST_AIMS_*, with the filter at 116.
   Byte 94, for HOST_WHEN_DESTROYED: 1 it was Set. */
#define HOST_PROGRAM_WHOSE 60
#define HOST_PROGRAM_AIMS 93
#define HOST_PROGRAM_GIVEN 2           /* in byte 94: not an effect of the card, but one it gives to monsters */
#define HOST_MOMENT_GIVEN 0x1000        /* with a moment: only those effects, and without it only the others */
#define HOST_PROGRAM_WAS_SET 94
#define HOST_PROGRAM_STATE(g) ((g)[HOST_PROGRAM_WAS_SET] & 15)
/* The rest of byte 94: the group of the effect, 1 to 7. The effects of a group are one choice: when one has been used, all of them have. With the high bit the
   player can take more than one of them in the same activation: each is paid for and has its targets, and they happen in the order they were chosen in. */
#define HOST_PROGRAM_GROUP(g) ((g)[HOST_PROGRAM_WAS_SET] >> 4 & 7)
#define HOST_PROGRAM_GROUP_MORE(g) ((g)[HOST_PROGRAM_WAS_SET] >> 7)
enum { HOST_AIMS_ANY, HOST_AIMS_SELF /* this card */, HOST_AIMS_YOURS /* a card of its player on the field */, HOST_AIMS_CARD, HOST_AIMS_LAST = HOST_AIMS_CARD,
       HOST_AIMS_PLAYER /* of an attack: it is a direct one. For an attack 93 and 116 are about its target */ };
/* Byte 95 of a program that answers an activation: only one that does one of these things. */
#define HOST_PROGRAM_DOES 95
enum { HOST_DOES_MONSTER = 1 /* destroys one */, HOST_DOES_SPELL_TRAP = 2, HOST_DOES_DAMAGE = 4, HOST_DOES_DAMAGE_YOU = 8, HOST_DOES_DISCARD_YOU = 16 /* makes you discard */,
       HOST_DOES_SUMMON = 32 /* a Special Summon */, HOST_DOES_DRAW = 64, HOST_DOES_GRAVEYARD = 128 /* it takes or targets cards there */ };
/* The same for the lists the game has for its own cards: what activation act (DuelAct) of a card of the player does. */
enum { HOST_ASK_MONSTER, HOST_ASK_SPELL_TRAP /* 2 with a target, 4 without */, HOST_ASK_DISCARD /* 1 its own player, 2 the other one */, HOST_ASK_DAMAGE };
int host_act_does(void *act, int what);
/* The damage is calculated now. A chain of n links is over. */
void host_battle_counts(void);
void host_chain_over(int n);
/* Card id has an effect that only answers something: an attack, a Summon, an activation, or what byte 0 says. */
int host_card_waits(int id);
/* Card id is a Trap or Quick-Play Spell that waits for a moment of this kind (HOST_MOMENT_GONE, HOST_MOMENT_PLAYER). */
int host_card_answers(int id, int kind);
/* The same moment opens a window for both players, when a card of one of them waits for it. */
void host_window(int kind, unsigned int ev);
/* Card id answers the link b of a chain with an effect that waits for activations, or the moment `kind`: also in the damage step. */
int host_answers_now(int id, int kind, const void *b);
/* The same bits for an effect that waits there for something to happen. */
#define HOST_PROGRAM_GRAVE 32
/* Both bits: it waits among the banished cards. Only for what happens by itself, never for an effect by hand. */
#define HOST_PROGRAM_BANISHED (HOST_PROGRAM_HAND | HOST_PROGRAM_GRAVE)
#define HOST_PROGRAM_PLACE(zone) ((zone) == 0xB ? HOST_PROGRAM_HAND : (zone) == 0xF ? HOST_PROGRAM_BANISHED : HOST_PROGRAM_GRAVE)
int host_card_from(int id, int place);
unsigned int host_card_effect(int id, int moment);
/* One of its programs has the action. */
int host_card_has_verb(int id, int verb);
#define HOST_HOLDS_SWAP 1          /* exchanges ATK and DEF */
#define HOST_HOLDS_REACH 2         /* makes a monster unaffected by other monsters, by the opponent or by some cards */
int host_card_holds(int id);
/* The End Phase has the same kind of trigger as the Standby Phase: the step machine of each phase (ai_088451E8.c, ai_088420F4.c) says which one is on. */
extern int host_end_phase;
/* What a face-up monster (q, tz) does to a monster (p, z) that attacks it: nothing, its ATK is 0 once, its ATK is `less` lower, it is gone before the damage,
   it goes with the one it destroys. The first two and the last also for cards of the game: include/host_battle.h. */
enum { HOST_THREAT_NONE, HOST_THREAT_ZERO, HOST_THREAT_LESS, HOST_THREAT_TAKEN, HOST_THREAT_TRADE };
int host_attack_threat(unsigned int q, int tz, unsigned int p, int z, int *less);
/* The computer's attacks: with all its monsters in attack position it wins now; it beats zone tz without a loss (1), or should not attack it (-1). */
int host_battle_all_in(unsigned int p);
int host_battle_beats(unsigned int p, int tz);
int host_attack_grows(unsigned int p, int z);                  /* the same for a card of the player only: what its effects say */
int host_battle_grows(unsigned int p, int z);                  /* how much ATK it can get in a battle that is not seen on it */
int host_battle_exposed(unsigned int p, int id);      /* Summoned in attack position it would only be lost, with life points */

/* Effect i of the card (0..HOST_EFFECTS-1), for the continuous ones, which add up. */
const unsigned char *host_card_program_at(int id, int i);
/* The same for the effects the card gives to monsters, which the other one leaves out. */
const unsigned char *host_card_given_at(int id, int i);
/* Monster p,z has a Standby or End Phase: what it was given. 1 when something happens. (host_effects.h) */
int host_given_phase(unsigned int p, int z);
/* The text a program (at byte 56) or an action (at byte 56) has for a question to the player, or 0. */
unsigned short *host_program_text(const unsigned char *at);
/* For the programs that platform/pc/card_script.c makes: whether the game can carry one out (without texts), and what to write for a text. */
int host_program_good(const unsigned char *g, int bytes, int spell);
unsigned int host_text_offset(const unsigned short *text);

/* Whether a card belongs to archetype n of a filter (1..32, or HOST_SET and a mask), 0 = any card. For the game's own cards its lists decide, or their name. */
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
    HOST_RULE_NOT_DESTROYED_BY_BATTLE_ONCE, HOST_RULE_NOT_DESTROYED_BY_EFFECTS_ONCE, HOST_RULE_NOT_DESTROYED_ONCE, HOST_RULE_COUNTER_INSTEAD,
    HOST_RULE_NOT_ATTACKED, HOST_RULE_ATTACKED_FIRST,
    HOST_RULE_TWO_TRIBUTES, HOST_RULE_ATTACKS_ALL, HOST_RULE_ATTACKS_IN_DEFENSE, HOST_RULE_MUST_ATTACK,
    HOST_RULE_UNAFFECTED_BY_MONSTERS, HOST_RULE_UNAFFECTED_BY_OPPONENT,
    HOST_RULE_BANISHED_WHEN_LEAVES,
    HOST_RULE_FROM_HAND, HOST_RULE_SET_TURN,       /* of a Trap or a Quick-Play Spell itself */
    HOST_RULE_NEGATES_DESTROYED,                   /* the effects of the monsters it destroys by battle */
    HOST_RULE_SUMMON_UNANSWERED,                   /* no card is activated when it is Summoned, and nothing negates the Summon */
    HOST_RULES,
    HOST_USED_BATTLE = 36, HOST_USED_EFFECTS, HOST_USED_BOTH, HOST_USED_INSTEAD       /* not rules: a rule of "once per turn" has done its work in this turn */
};
int host_card_rule(int id, int rule);
int host_banished_when_leaves(unsigned int p, int z, int uid);
/* include/host_effects.h: the face-up monster in the zone has the rule, by itself or by its Equip Spells. */
int host_slot_rule(unsigned int p, int z, int rule);
/* The monster would be destroyed now: a rule of "once per turn" or a counter saves it. now: it really happens, and that is used up. */
int host_saved(unsigned int p, int z, int battle, int now);
void host_battle_over(void);
/* The damage step: it begins; the damage is calculated now, until host_calculated(0) or the end; it is over. */
void host_battle_begins(unsigned int p);
void host_calculated(int on);
void host_battled(unsigned int p);
/* The battle damage n that player `taker` takes from the monster p,z (or, with whose 1, in the battle of his monster p,z). */
int host_monster_damage(unsigned int p, int z, int whose, int n, int *back);
/* What it costs to attack with monster p,z; *tribute: and a monster. */
int host_attack_cost(unsigned int p, int z, int *tribute);
int host_attack_is_direct(void);                                /* an effect made this attack a direct one */
/* Monster p,z attacks: write down whom, for "attacks every monster"; uid 0: the player directly. Whether it did already. */
void host_attacks(unsigned int p, int z, int uid);
int host_attacked(unsigned int p, int z, int uid);
/* The damage player p takes after the cards of the players have changed it; *back: the other player takes it. */
int host_damage(unsigned int p, int n, int battle, int *back);
int host_gain(unsigned int p, int n, int *back);
extern int host_points_turned;          /* these points were already turned round: nothing changes them again */
int host_hand_limit(unsigned int p, int n);
/* The other player sees the hand of p. */
int host_hand_open(unsigned int p);
int host_draws(unsigned int p);
/* Player p has used the Normal Summon of the turn and has another one: 1 when it was given back just now. */
int host_more_summons(unsigned int p);
int host_rule_card(void);                                       /* a number of the player's cards, for notes on cards of the game */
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
