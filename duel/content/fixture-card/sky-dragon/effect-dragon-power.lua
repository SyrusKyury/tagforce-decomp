return Effect.continuous {
    zone = "field",
    target = ThisCard,
    apply = Status.atk(function(ctx)
        return 300 * ctx:count {
            owner = "self", zone = "graveyard",
            type = "monster", race = "dragon"
        }
    end)
}
