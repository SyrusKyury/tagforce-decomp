#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
python3 scripts/codex/verify_handoff.py
make stage-cards
make -n all > /dev/null
printf '%s\n' 'PASS staging and dry-run make all'
if [[ "${1:-}" == "--full" ]]; then
  python3 tests/test_5g10_67_scoped.py --original originals/gmodule/libduel_eng.prx
  python3 tests/test_5g10_67_reject_observe.py
  python3 tests/test_5g10_66_runtime_relocation.py --original originals/gmodule/libduel_eng.prx
  python3 tests/test_5g10_64_battle.py --original originals/gmodule/libduel_eng.prx
  python3 tests/test_5g10_63_end_phase.py --original originals/gmodule/libduel_eng.prx
  python3 tests/test_5g10_61_release_contract.py
  python3 tests/test_5g10_60_audit.py
fi
