return Effect.ignition {
    zone = "field",
    limit = Limit.once_per_turn(),
    cost = Cost.life_points(500),
    target = Target.select { controller = "opponent", zone = "monster", count = 1 },
    resolve = function(ctx, event, targets)
        ctx:destroy(targets)
    end
}
