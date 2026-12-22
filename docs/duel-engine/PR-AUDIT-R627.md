# Follow-up review of merged contributions

Base f9c89aa, reconciled with 8f5ff19, 22 December 2026. Scope is the impact of card database semantics and targeted malformed-input checks. Previous handoffs remain historical. This review does not change task acceptance or claim US runtime parity.

| PR | Finding and disposition |
|---|---|
| #2 W01-B | Stat widths and sentinel behavior stand. Clarified that the nibble labels in the C header describe legacy symbols |
| #4 W01-A | The borrowed-buffer finding stands. The importer must own its decoded values across reload |
| #8 W01-C | Corrected the kind-9 filter, Fusion redirect and recipe terminology. Missing Token insertion alone does not prove a lost ordinary card |
| #9 W01-D | No property decoding change identified in the movement report. Test live Token departure separately |
| #12, #13 W01-E/F | Action kind and card category are different domains. Preserve the 0x23 routing exception and callback ABI investigation |
| #16, #17 W01-H/G | Event kind and effect entry kind are independent of printed card kind. Keep derived stats distinct from raw base values |
| #20, #21 W01-I/J | No raw-field conversion identified in the chooser and result reports. No change proposed |
| #24 W02-A | Empty lines were discarded before validation. Retain physical line numbers and report invalid lines |
| #27 W02-B | Reject lone surrogate characters and mixed key types with canonical errors. Oversized numeric input cannot escape the boolean validator |
| #28 W02-C | Invalid record kinds could raise TypeError during dictionary lookup. Check the type before lookup |
| #30 W04-A | An array or table as a pack ID could crash validation. Check the type before deduplication and enforce Spell/Trap subtype compatibility |
| #32 W13-A | Corrected the reversed nibbles and exposed raw icon, rarity, high bits and presence. Reject inconsistent ID links, respect archive size and check optional terminal offsets. Invalid input now gives a controlled CLI failure |
| #37, #38 | Trace hash and comparison use separate value semantics. Ran their regression suites after the canonical value changes |
| #39, #40 | Diagnostics and folder paths do not decode property words. Ran both suites |
| #42 | Corrected the Token filter in the consolidated W01 baseline and updated the field ledger |
| #44, #46 | ID and team modules do not assign semantics to the two property nibbles. No C behavior change proposed |

The resolution plan in #5 and open PRs are outside the correction set. Existing native names remain intact. Consumers that compensated for the old reader must remove their swap. Regenerate previously decoded data from source before mapping it to TOML. An old cached mapping is not safe to reuse.

## Reproduce from the repository root

```sh
set -e
for dir in duel/import/reader duel/content/schema duel/trace/envelope duel/trace/values duel/trace/kinds duel/trace/hash duel/trace/diff duel/content/errors duel/content/paths
do
    (cd "$dir" && python3 -B -m unittest)
done
python3 -B docs/duel-engine/verify_design.py
python3 -B tools/taskgraph.py validate
```

The importer tests distinguish the published US example from a reversed interpretation and isolate each bit of the second word. The synthetic archive tests do not require disc contents. See [field evidence](CARD-DATABASE.md) and [research limits](RESEARCH-R627.md).

Next safe action: W13-B should compare a local US export against the field map and record unexplained codes before exposing any rule or assigning rarity names. Run a Token and a Trap through the same attempted movement and record the actual destination. Keep EHP inputs and private traces out of git.
