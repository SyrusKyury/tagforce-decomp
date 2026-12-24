# Tests of the mouse

The mouse of the port is described in [F335](../../docs/features/F335/FEATURE.md); section 8 lists the tests by number.

```sh
python3 tests/pointer/run.py core      # one suite
python3 tests/pointer/run.py --all     # every suite
```

No disc is needed. The tests are 32-bit x86 programs, so `gcc` and `ld` on Linux are enough: no 32-bit library is used. Exit code 2
means that something could not run on this computer, and the output says what. With `--require`, as in CI, that is a failure.

## Adding a suite

Make a folder with a `suite.json` (its fields are described at the top of `run.py`) and C files that define `void suite(void)`:

```c
#include "check.h"
#include "host_pointer.h"

void suite(void)
{
    test_case("M01 click on a row");
    EQUAL(host_pointer_grid(0, 0, 10, 10, 1, 4), -1);
}
```

A test of a file in `src/` has `"game": true` in its `suite.json`. It defines the game functions that it expects and checks how they are called.
Any other game function stops the test with its name, unless `quiet` lists it (drawing functions, which only pass the display list on). Variables of the game that nobody defines are zero.

For each test, add at least one **mutant**: a wrong version of the code that the test must reject. The runner fails when a mutant passes, and
when the text a mutant replaces is no longer in the source.

## The whole feature

The suite `integration` looks at all screens together:

- `screens_test.py`: every file of the game that reads the pad knows the mouse, or is in a list with the reason why not.
- `pads_test.py`: fifteen screens are built from the sources of today and from those before the feature. Random buttons must do the same in both,
  with the mouse off and with a mouse that rests. Then a mouse that does anything plays them, and none may stop. It needs the history of the
  repository. A new screen is one file in `integration/replay/` and one line in the test.

What needs the running game is in [ROUTES.md](../../docs/features/F335/evidence/ROUTES.md).
