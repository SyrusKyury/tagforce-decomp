> CORREZIONE 2026-10-18: le affermazioni precedenti su BEFF4 come flag
> di costo sono invalidate: forza BANISH. Inoltre il getter Monster-only
> rendeva vuoti i batch S/T. Evidenza e correzioni: expansion_two_abi.md.

# Deck costs, hidden banish, Kozaky identity repair — 2026-10-17

Original EU module SHA is pinned in deck_cost_hidden_abi.json. Audit checks104 instruction words. Live verification remains pending for the new artifact.

Kozaky: the serial in the four-byte off-field descriptor is split: bit13 is serial bit0; bits22..29 are serial bits1..8. The old raw>>15 guard rejected the physical source. The new guard agrees with native C3C08 and the existing field identity decoder. Host coverage enumerates all512 serials, checks mismatched copies, wrong IDs, wrong location, corrupt counts and source movement dispatch. This fixes one demonstrated defect; only live play can confirm the full trigger path.

Mill activation cost: native5E01C queues BEFF4(player,3,0) and returns1. BEFF4 enters BEC04 with cost flag1; ordinary BEFEC uses0. Public cost_mill_top_deck checks count1..65535 and sufficient remaining cards before dispatch, preventing native clamping from underpaying. Call once from prepare_cost. Native destination replacement rules remain active; no transaction rollback or refund is claimed. Dian requires4 cards because the resolution also draws1.

Hidden Deck banish: Capsule5532 at90F28 reconstructs selected serial from split descriptor and calls BF72C(player,serial,0x80). BF72C queues command33 with source zone0xD (Deck). The public helper is explicitly Deck-only, revalidates selected physical location, bounded count and descriptor serial, and dispatches flags0x80. No Capsule source-bound delayed return record is created. Other source zones, arbitrary face-down return policies and replacement exceptions are not generalized.

New profile deck_cost_hidden_probe overrides only4348,4350,6420. No secondary policy overrides. All previously accepted cards are native in this build. Two new primitives plus the outstanding regression; no filler variants of accepted filters.
