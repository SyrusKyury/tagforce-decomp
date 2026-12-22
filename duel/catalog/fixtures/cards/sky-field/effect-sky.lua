return Effect.continuous {
    target = Target.all { controller = "any", race = "dragon" },
    apply = Status.atk(300)
}
