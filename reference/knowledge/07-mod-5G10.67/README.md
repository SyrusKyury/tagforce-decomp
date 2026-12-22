# 5G10.10 — Summon Route Reverse/Probe (diagnostic)

**Start here:** [`README_5G10_10_SUMMON_ROUTE_REVERSE.md`](README_5G10_10_SUMMON_ROUTE_REVERSE.md).
This release probes four previously verified original callsites. It does not yet
change the limited Group 1 `monster_summoned` event semantics.

---

> **5G.10.1:** per correzione warning PSPDEV vedi `README_5G10_1_COMPILER_WARNINGS.md`.

# TF1Effects 5G.9 — Generic Lua Effect Registry

**Nuovo:** più carte originali e nuove carte TOML con effetto Lua,
selezione nativa R5 riutilizzata, costi per attivazione separati.
Leggi [`README_5G9_GENERIC_LUA_ENGINE.md`](README_5G9_GENERIC_LUA_ENGINE.md).

**Baseline PPSSPP:** 5G.8.6 (Dian Keto con condizioni, costi,
selezione e casi negativi). **5G.9 è da collaudare in PPSSPP.**

Compilazione invariata: `make all`. Test host: `make batch-check`.
Report startup console 5H.0 incluso, nessun popup.
