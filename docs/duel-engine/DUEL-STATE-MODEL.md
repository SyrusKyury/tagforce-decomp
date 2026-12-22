# Duel state model · draft 1.1.0

Apply [the four-placement counterexample](TARGETS-AND-IMMUNITY.md) to S1. Keep a separate monotonic incarnation identifier.

The authoritative state is a single committed revision. External commands enter one writer. Renderers and CPU planners receive filtered immutable views. The host owns storage and presentation. The C scheduler owns rule transitions.

| Aggregate | Persisted fields | Validation |
|---|---|---|
| Session | Edition, logical manifest, rules revision, revision, next IDs | Exact compatibility before restore |
| Participants | Player, team, seat, turn order, active partner, resource bindings | Every chooser resolves to a seat. Sharing comes from an explicit rules profile |
| Cards | Instance, incarnation, definition, owner, controller, location, attached relations | One primary location and one membership entry per live instance |
| Zones | Resource owner, zone kind, ordered instances or indexed slots | Unique occupancy, legal capacity, stable order |
| Execution | Turn, phase, step, chain, pending groups, continuation, usage counters | No live stack pointers or Lua closures in snapshots |
| Effects | Source and recipient references, grants, copy policy, suspension, deadlines, schedules | Every live reference resolves or carries an explicit historical snapshot |
| Decision | ID, chooser, issuing revision, ordered tokens, constraints, continuation | At most one outstanding host choice in v1 |
| Randomness | Algorithm revision, complete generator state, cursor | Restore reproduces the next draw |
| Outcome | Terminal cause, participant result, series context | No pending input after terminal commit |

Use checked unsigned 64-bit counters internally. Fail before wraparound. Serialize large counters as canonical decimal strings on the wire. Keep host UID mapping outside rule state. Persist an explicit script continuation key and validated data or defer checkpointing to a safe boundary.

## Commit algorithm

1. Verify session, revision, decision, viewer and token against the last committed projection. Reject before consuming randomness.
2. Stage changes, allocations, RNG and events together. Validate references against the staged state. Snapshot last-known facts before movement. A rejected proposal discards the entire journal.
3. Process each rules checkpoint in the order established by the rules specification. Suspend at a typed decision or terminal boundary. A paid cost committed at an earlier boundary stays paid if a later effect fails.
4. Validate invariants and increment revision once per accepted command. Publish state, trace and ordered presentation facts together. Derive masked views only after validation. If delivery fails, recover the committed revision using the read API.
5. Keep caches, timestamps, media, log settings and transport retries outside the canonical hash. Restore into a temporary aggregate, rebuild indexes and compare the expected hash before replacing live state.

## Worked regression vectors

| Test | Fixture and operation | Oracle |
|---|---|---|
| S1 | Instance 41 leaves slot 2 and returns with incarnation 8 | Target (41,7) fails even when slot and printed name match |
| S2 | An aura is suspended, its deadline passes, source becomes active | Expired grant remains absent. Recompute any newly eligible continuous contribution independently |
| S3 | A copied effect has a fixed deadline and snapshot policy. Source leaves | Copy retains captured definition until its own reset or deadline. Never mutate the printed definition |
| S4 | Partner changes while an old token is in flight | Reject stale input. Reissue only for the verified chooser |
| S5 | Stage a random operation then fail validation | State hash, next ID, cursor and pending decision remain identical |
| S6 | Restore midway through an accepted sequence | Identical future events and hash. Corrupt zone membership refuses restore |
| S7 | Shuffle a hidden zone while the opponent has a prior view | Invalidate correlation tokens. Expose only permitted counts and choices |

These are synthetic contracts. Historical timing, sharing and individual copy policies require separate evidence.
