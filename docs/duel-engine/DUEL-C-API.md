# In-process C interface · version 1.1

Declared in `duel/bridge/header/duel_api.h` and implemented by `duel/bridge/session`. `catalog` and `manifest` are a `const Catalog *` of
`duel/catalog`; `bindings` is not used yet. Version 1.1 added the decks, the format of a view and the tokens of the choices.

Use an opaque session with one owner on the simulation thread. These names describe the intended header. They are not exported by the reviewed game. No live JSON transport is required.

| Operation | Inputs | Contract |
|---|---|---|
| duel_session_create | Frozen catalog, bindings, capabilities, decks, seed, host services | Validate before allocation and before first draw. Return a new owned handle or null with a typed error |
| duel_session_step | Session and expected revision | Advance to the next decision, bounded yield, finish or controlled fault. Nested calls return busy |
| duel_session_view | Session, viewer, destination and capacity | Copy a masked immutable snapshot. Return required size without partial output on short buffers |
| duel_session_answer | Session, revision, request ID, chooser and selected legal tokens | Reject stale or foreign choices. Commit once. Identical retries return cached receipt. Conflicting reuse fails |
| duel_session_checkpoint | Session and bounded writer | Serialize canonical values only at a recoverable boundary. Failed output cannot invalidate the previous save |
| duel_session_restore | Verified manifest, services and bounded input | Build a new session in isolation. Publish after full validation |
| duel_session_destroy | Sole owning handle by address | Cancel requests, detach observers, release resources and clear the caller handle. Empty handle is safe |

Use uint32_t for stable numeric tags and uint64_t for revisions. Document range and units. Use size_t for local buffer lengths and checked fixed-width lengths on disk. Convert 64-bit values losslessly at any JavaScript boundary. Keep structures private. Validate API major, capabilities and service table size before use.

Each accepted command gets a session-scoped receipt. Persist the outstanding decision and last receipt with a checkpoint. Store the result acknowledgement under a durable unique result key. If storage acknowledgement is uncertain, reconcile that key before awarding again. Never replay a command to refresh presentation. Test stale replies, duplicate rewards, reentry and destruction with a queued callback.
