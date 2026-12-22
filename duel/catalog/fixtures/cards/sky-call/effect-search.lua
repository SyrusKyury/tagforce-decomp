return Effect.activate {
    pick = Target.select { controller = "self", zone = "deck", type = "monster", archetype = "sky" },
    resolve = function(ctx, event, targets, picks)
        ctx:return_to_hand(picks)
    end
}
