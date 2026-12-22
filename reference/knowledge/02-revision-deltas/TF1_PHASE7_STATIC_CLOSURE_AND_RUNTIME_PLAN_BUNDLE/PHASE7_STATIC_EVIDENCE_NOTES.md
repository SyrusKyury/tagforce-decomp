# Phase 7 static evidence notes

## Attack
- `E4994`: attacker permission/quota; negative polarity.
- `E4E0C`: legal-attack availability query used by mandatory-attack composition.
- `E5D3C`: monster target legality; common accept tail `0xE6824`.
- `E6CE0`: ordinary direct-attack availability.
- `E6D24`: special direct classification 0/1/2 = none/optional/forced-or-rerouted.
- direct target position sentinel = 5.
- `0x31F4C`: Battle-Phase exit / mandatory attack manager.
- CMD19/1A/1B/1C: redirect target / force attacker / update attack state / end battle phase.

## Damage
- BattleDamageRecord builder around `0x42BD4`.
- 2 records, base `0x10C63C`, stride 20.
- fields: amount, attacker player/pos, receiver player/pos.
- CMD27 handler `0xCD678`: zero current battle damage.
- participant receiver rewrite in builder anchors reflect/redirect architecture.
- passive record filters prove player-scope and battle-involving-self damage prevention are distinct.
- Phase7.5 hook `0x36548` is after native record calculation/mutation and before event 0x0E.

## Battle resolution/timing
- mirrored battle-destruction survival seams underlie runtime-proven `CANNOT_BE_DESTROYED_BY_BATTLE`.
- event sequence uses 0x12,0x13,0x14,0x0D, direct 0x15,0x0E,0x0F,0x16,0x17.
- battle reveal lifecycle seam `0x35B0C` is runtime-proven through A2.

## Static evidence branch hashes
- Phase7.1 `b2bdb48bf301296da2a5a8c59d3e19e455767d765281425928c7368cfb8b46de`
- Phase7.2 `ebca8cde0db06b8cd414ffcf15196ddf3f3cbe00fb22dbb6c5662d829d1a3917`
- Phase7.3 `6f6d392489b369d208ba9c8137aba4c181c4c6e0e3422c12d1d7e9364cba3b5d`
- Phase7.4 `56672d0e7cfda527a0d8efebb10807e50951f1c9b9a5c85e158050ff3e3fd17a`
- Phase7.5 `4c3ffeed22a28bc002176e5df15c32e5fab52e300422f35f90a49c451db3faa3`

All are static evidence/deferred runtime branches. None replaces R6.25 as safe runtime baseline.
