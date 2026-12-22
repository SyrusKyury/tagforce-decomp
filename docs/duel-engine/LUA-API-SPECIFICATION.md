# Lua authoring contract · API 1

Implemented by `duel/lua/effects`. What an author can write today is in [CARD-AUTHORING](CARD-AUTHORING.md); this page is the contract behind
it. Differences from the proposal below: a resolve function never resumes, because every choice is declared (`target`, `pick`, `summon`);
restriction and rule are refused, use `Effect.continuous` with `Status.rule`.

Evaluate embedded Lua 5.4 in W06. Pin a reviewed version only after threaded web and native tests. A file returns a descriptor. Registration has no duel handle. Validate all keys, event combinations and capability requirements before activation. Section 7 defines the other effect families, summons and CPU hints.

## Independent observer

Candidate effect-welcome.lua in an existing card folder. This is a new API example.

```lua
return Effect.trigger {
    on = Event.normal_summon,
    observe = "other",
    zone = "field",
    condition = function(ctx, event)
        return event.card ~= nil and event.controller == ctx.controller
    end,
    resolve = function(ctx)
        ctx:gain_lp(ctx.controller, 300)
    end
}
```

Use one scope per event descriptor. Default self for single-card summon events. Other excludes only the source instance. Any includes both. A different copy qualifies even with the same definition ID. Compare the event-time instance before checking the incarnation needed for a live operation. Reject unknown scopes, absent required subject data and scopes on subjectless phase events. Preserve the original event sequence. Test Normal, Flip and Special independently. Never infer legality or priority from subscription order.

## Callback lifecycle

1. C snapshots the event and creates a short-lived authorized view. The controller denotes the controlling seat. Resolve team resources through verified TF1 rules.
2. Run pure conditions and selectors without RNG or writes. A successful condition yields a candidate. The scheduler checks timing, cost, chain and restrictions.
3. Store accepted decisions as typed values. Resume through a named step and serializable arguments. A callback stack cannot survive a checkpoint.
4. During resolution, gain_lp proposes an operation. Validate recipient, amount and capabilities before commit. Failures discard the open journal. Never invoke C a second time to retry the same effect.
5. For continuous effects, recompute contributions after relevant changes. Replace a contribution by source incarnation, effect key and target. Never accumulate the bonus per frame. A copy is a status with an explicit reset policy. Check S1–S3 for expiration during suspension and source departure.

Expose only allowlisted functions. Reject binary chunks and mutable global cross-call state. Protect loading and callback invocation, meter instructions and allocations, and cap work inside each C helper independently. A Lua instruction hook cannot interrupt a long native search. AI receives legal candidates and a masked view. Reject invalid scores and run the generic policy. Rules never consult AI code.
