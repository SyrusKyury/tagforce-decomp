return Effect.continuous {
    target = Target.all { controller = "self", race = "warrior" },
    apply = { Status.atk(200), Status.def(200) }
}
