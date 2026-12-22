return Effect.activate {
    when = "opponent_activates",
    cost = Cost.life_points(1000),
    resolve = function(ctx)
        ctx:negate()
    end
}
