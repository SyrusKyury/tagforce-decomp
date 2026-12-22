#!/bin/sh
# Linux host characterization. Run from the repository root with a GNU-compatible linker.
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for file in card_place effects_088A8B94; do
    cc -std=gnu89 -O0 -fno-strict-aliasing -ffunction-sections -fdata-sections -iquote include -c "src/libduel_eng/$file.c" -o "$tmp/$file.o"
done
cc -std=c17 -Wall -Wextra -Werror -iquote include docs/duel-engine/quality/placement_probe.c "$tmp"/*.o -Wl,--gc-sections -o "$tmp/probe"
"$tmp/probe"
