return Effect.activate {
    resolve = function(ctx)
        ctx:no_such_operation(1)
    end
}
