/* The only questions the AI may ask about cards, and the answers that reveal nothing extra.
 *
 *   ai_ask_instance(obs, instance)   "where is this card?" Answers only for a card the observation lists as visible. For a card
 *                                    that is hidden to the viewer, belongs to nobody, or does not exist, the answer is the SAME
 *                                    status AIQ_DENIED with all other fields zero: the AI cannot tell a hidden card from an
 *                                    invented id, and cannot probe ids one by one to learn which exist.
 *   ai_ask_token(obs, token)         "what is this token?" Tokens come from the legal list. A token the list contains yields
 *                                    its kind of place and the visible instance (0 when hidden); a token the list does not
 *                                    contain is denied with the same AIQ_DENIED. The answer never carries more than the
 *                                    legal list already showed.
 * Counting: no answer depends on timing, on the number of previous questions, or on the content of hidden cards. There are no
 * detailed error codes: one denial for every reason.
 *
 * Threading: pure; no allocation.
 */
#ifndef AI_HIDDEN_H
#define AI_HIDDEN_H

#include <stdint.h>

#include "../view/ai_view.h"

typedef enum AiAnswerStatus {
    AIQ_OK = 0,
    AIQ_DENIED              /* hidden, absent, or malformed: the same answer for all */
} AiAnswerStatus;

typedef struct AiPlace {
    AiAnswerStatus status;
    uint8_t player;         /* zero when denied */
    uint8_t kind;           /* a ZoneKind; zero when denied */
    uint16_t position;      /* zero when denied */
    uint32_t instance;      /* the id when visible; zero when denied or when only the place is known */
} AiPlace;

AiPlace ai_ask_instance(const AiObservation *obs, uint32_t instance);

AiPlace ai_ask_token(const AiObservation *obs, uint32_t token);

#endif
