return Effect.continuous {
    apply = Status.atk(function(ctx)
        return 200 * ctx:count { zone = "graveyard", type = "monster" }
    end)
}
