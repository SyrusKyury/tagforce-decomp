/* The one registry of journal event kinds.
 *
 * Every module that appends to the journal takes its code from here. Two modules that pick a number on their own can collide, and a
 * reader that filters by kind (the random draw replay does) then takes one module's event for the other's.
 * Codes 0..3 follow the order of duel/trace/kinds/kinds.json. Rule events start at 16, so a new trace kind has room.
 * journal_trace_kind (duel_journal.h) lists every code in one switch: a duplicated value does not compile.
 * Codes are written into checkpoints: never renumber one, only add.
 */
#ifndef DUEL_EVENT_KINDS_H
#define DUEL_EVENT_KINDS_H

typedef enum JournalKind {
    JOURNAL_KIND_DECISION = 0,      /* value: decision id, action kind */
    JOURNAL_KIND_LIFE_POINTS = 1,   /* value: JournalLifePoints code, amount; actor = the side whose life points change */
    JOURNAL_KIND_RNG = 2,           /* value: cursor after the draw, drawn value */
    JOURNAL_KIND_HASH = 3,          /* reserved: hash records exist in traces only, never in the journal */
    JOURNAL_KIND_PHASE = 16,        /* value: turn, phase | side << 8 */
    JOURNAL_KIND_SUMMON = 17,       /* value: instance, packed route (summon/history) */
    JOURNAL_KIND_DRAW = 18,         /* value: instance, cards left in the deck */
    JOURNAL_KIND_ATTACK = 19,       /* value: attacker instance, target instance (0 = direct) */
    JOURNAL_KIND_DESTROYED = 20,    /* value: instance, new incarnation in the graveyard */
    JOURNAL_KIND_POSITION = 22,     /* value: instance, 1 attack or 2 defense; written when a monster is not in attack position */
    JOURNAL_KIND_PARTNER = 23,      /* value: turn, previous seat; actor = the partner who takes over (Tag duel) */
    JOURNAL_KIND_MOVED = 24,        /* value: instance, final zone kind | causes << 8 (rules/windows); a card that left its place and
                                       was not destroyed, or was destroyed and went elsewhere than the graveyard */
    JOURNAL_KIND_SET = 25,          /* value: instance, slot */
    JOURNAL_KIND_ACTIVATED = 26,    /* value: instance, chain link id * 4 + index of the effect */
    JOURNAL_KIND_RESOLVED = 27,     /* value: chain link id, a JournalLinkEnd code */
    JOURNAL_KIND_FLIPPED = 28,      /* value: instance, causes (rules/windows); a face-down monster was turned up */
    JOURNAL_KIND_FINISHED = 21      /* value: winning side (2 = draw), reason */
} JournalKind;

/* How a chain link ended: its operations ran, it was negated, its targets were gone, or its script failed. */
typedef enum JournalLinkEnd { JOURNAL_LINK_DONE = 1, JOURNAL_LINK_NEGATED = 2, JOURNAL_LINK_NO_TARGET = 3,
                               JOURNAL_LINK_SCRIPT_FAILED = 4 } JournalLinkEnd;

typedef enum JournalLifePoints { JOURNAL_LP_GAIN = 1, JOURNAL_LP_LOSS = 2 } JournalLifePoints;

#endif
