return Effect.activate {
    cost = Cost.discard(1),
    resolve = function(ctx)
        ctx:draw(ctx.controller, 2)
    end
}
