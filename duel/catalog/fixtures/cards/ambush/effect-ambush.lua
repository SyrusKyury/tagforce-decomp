return Effect.activate {
    when = "opponent_attacks",
    target = Target.attacker(),
    resolve = function(ctx, event, targets)
        ctx:destroy(targets)
    end
}
