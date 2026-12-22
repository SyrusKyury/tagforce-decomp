# Verification and evidence

Run `python3 -B verify_design.py` from this package. This checks plan consistency and the teaching fixture. The T, S, H, L and M matrices still require implementation evidence.

1. For each configuration derive an independent inventory from the compiled source using compiler declarations, including static inline definitions and registered callbacks. Review conditional exclusions. Do not derive the inventory from the mapping.
2. Write the smallest failing test for a new contract. Test through a public operation when possible. For indirect coverage, show the call path and an assertion that fails if the helper returns the wrong result. Add boundaries, rollback and error injection where applicable.
3. Compile new sources with -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wstrict-prototypes -Werror. Run native debug and optimized tests, ASan and UBSan, then a threaded Emscripten build. Run clang-format --dry-run --Werror on changed new sources. Pin compiler and formatter versions in CI.
   Before opening a pull request run `python3 tools/duel_check.py` from the repository root. It compiles all duel headers together and
   requires every suite to pass with sanitizers. Take journal event codes only from `journal/duel_event_kinds.h`.
4. Export runner evidence per revision and configuration. Run the mapping checker in quality/. Review assertion meaning and reached branches separately. A test name alone cannot establish coverage.
5. Compare seeded traces with identical decks and choices. Stop at the first discrepancy. Record which decisions were never reached. For authored differences define the expected delta in advance. Require control behavior for unrelated effects.
6. Exercise Chromium and packaged Electron on Windows, Linux and macOS. Cover cold import, restart, denied storage, bad media, repeated duels, Tag rotation and interrupted save. Record OS, SDK, browser, test data provenance and peak memory. A native pass cannot substitute for browser evidence.

Before promotion attach M1–M7 as applicable, the rollback result and a completed HANDOFF.md. Mark each unexecuted target explicitly.
