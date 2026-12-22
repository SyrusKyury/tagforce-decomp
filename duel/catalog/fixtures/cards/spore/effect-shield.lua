return Effect.quick {
    zone = "hand",
    cost = Cost.this_card(),
    target = Target.select { controller = "self", zone = "monster", face = "up" },
    resolve = function(ctx, event, targets)
        ctx:apply(targets, { Status.def(500) }, { duration = Duration.end_of_turn() })
    end
}
