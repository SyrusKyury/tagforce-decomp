# Milestone 4C status

- Fixes verified `cardinfo_eng.ehp` length mismatch against 4B Italian-only check.
- Accepts six exact original EU text length pairs; no unbounded read sizes from game RAM.
- Fixes root pointer offset `0xE9718` shown in PPSSPP original disassembly.
- Makes locale mismatch on rebind fail closed; game restart needed after language change.
- Password 22222222, ID 4661, Normal Monster, effect logic unchanged.
- Host six-language test PASS; native overlay C compiled with warning-as-error PASS.
- Complete host suite incomplete due execution timeout; native PSPDEV/PPSSPP not run.
