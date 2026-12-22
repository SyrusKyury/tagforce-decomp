return Effect.activate {
    target = Target.select { controller = "self", zone = "monster", face = "up" },
    resolve = function(ctx, event, targets)
        ctx:apply(targets, { Status.atk(700) }, { duration = Duration.end_of_turn() })
    end
}
