return Effect.trigger {
    on = Event.normal_summon,
    observe = "other",
    zone = "field",
    condition = function(ctx, event)
        return event.controller == ctx.controller
    end,
    resolve = function(ctx)
        ctx:gain_lp(ctx.controller, 300)
    end
}
