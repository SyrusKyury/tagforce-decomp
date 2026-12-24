/* The phase panel of a duel with the mouse, for the port only (docs/features/F335/FEATURE.md, section 4.5). In dd_lp.c; game thread. */
#ifndef HOST_POINTER_PHASE_H
#define HOST_POINTER_PHASE_H

/* For the phase question: the phase (0 Draw to 5 End) that the player clicked on the panel, when it is in `offered` (bit per phase),
   otherwise -1. The click is forgotten either way. It is also forgotten when anything else happens before the question. */
int dd_phase_wish_take(unsigned int offered);

#endif
