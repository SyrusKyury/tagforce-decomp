# Canonical state hash

Version 1. The state hash of a duel is the SHA-256 of a domain tag, a line feed and the canonical text of the
state (rules in `../values/VALUES.md`):

    state_hash = SHA-256( "tf1-state-hash-v1" || 0x0A || canonical_text(state) )

printed as 64 lowercase hexadecimal characters, the shape the trace envelope expects.

- `state` is a table of the facts that decide the future of the duel: decision order, controller, RNG cursor, pending
  chain, deferred work, counters, statuses, clock anchors and instance allocators (spec section 9). It holds no host
  pointer, no wall clock and no display data. Which facts exist is the job of the state model (W03); this part fixes only
  how any such table is hashed.
- Two states hash equal if and only if their canonical text is equal. Key order, platform and language never matter.
- The domain tag keeps a state hash from being mistaken for another kind of digest. A change to the tag, the separator or
  the canonical rules is a new version of this file, with new golden vectors.
- `vectors.json` holds frozen inputs, their canonical text and their digest. Any implementation, on any platform, must
  reproduce all of them before it writes a persistent save.
