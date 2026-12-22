return Effect.activate {
    target = Target.select { controller = "self", zone = "graveyard", type = "monster", summonable = true },
    resolve = function(ctx, event, targets)
        ctx:special_summon(targets)
    end
}
