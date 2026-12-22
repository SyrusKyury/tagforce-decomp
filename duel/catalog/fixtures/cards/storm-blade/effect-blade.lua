return Effect.continuous {
    target = EquippedCard,
    apply = { Status.atk(500), Status.rule("unaffected_by_traps") }
}
