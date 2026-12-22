# 5G.6.3 archive note

The 5G.6.3 experiment introduced monster-specific aliases. They were **removed** in the 5G.6.4 API cleanup, rather than preserved as deprecated synonyms. Do not use `ctx:has_monster`, `ctx:monster_count`, `ctx:strongest_monster` or `ctx:weakest_monster` with 5G.6.4+. Use generic collection functions on `ctx:monsters(side)` instead. See `README_5G6_4_MINIMAL_API.md`.
