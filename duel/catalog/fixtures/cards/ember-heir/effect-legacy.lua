return Effect.trigger {
    on = Event.destroyed,
    by = "battle",
    optional = true,
    resolve = function(ctx)
        ctx:draw(ctx.controller, 1)
    end
}
