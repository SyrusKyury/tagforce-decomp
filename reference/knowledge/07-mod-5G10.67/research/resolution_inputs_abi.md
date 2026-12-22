# Native EU resolution inputs and ordered field roles — 2026-10-16

Original module SHA and exact words: `resolution_inputs_abi.json`.
Run `python3 tools/audit_resolution_inputs.py PATH_TO_ORIGINAL_PRX`.
Static ABI evidence is separate from the pending PPSSPP results.

- Time Wizard4022 slot0 7A7C0: phase80 prepares guess (human45AF8(38),
  CPU478B8(2)); phase7F calls2E0A0(controller, sourcePosition,1,guess),
  phase7E reads111D1E as success. Wrapper packs count/guess into request12
  via2DC04. No damage/destruction portion of Time Wizard is imported.
- Dice Jar5424 slot0 8F034: one die request2E0C4(player,sourcePosition),
  request13; result111D1C. Opposite-player source sentinel−1 is retained.
  No second player's roll, ties, repeat loop or Jar damage is imported.
- Reasoning5530 slot0 90B60 calls2E0EC(chooser,5530,0), request14.
  2CA80 recognizes5530; human2CB04 calls45B48(118,130,1,12), and CPU
  selects478B8(4)+4. 2CC00 copies chosen111CB4 to111D1C. This supports
  Level1..12, not an arbitrary number chooser. Existing card ID is backend
  UI policy, independent of the carrier ID and without invoking Reasoning.
- Input adapters read the native resolution phase10CF88. Request results
  are consumed before another yield; no context pointer is retained.
- Resolution menu uses459CC, same arguments as activation menu, but phase
  80→7F. It reserves operand2/3 after costs and targets, freezes enable mask,
  and captures111CB4 before completion. Dian shares its Release cost across
  both branches; it does not pay a late cost or negate an earlier payment.
- A4240 target selector uses10CF98. Accepted selection A42F8 callsA2EAC
  which appends a native CardRef without clearing earlier references. For
  another role only the selector phase is reset0; operands are retained.
  At resolution A3174 validates physical references; each role's predicate
  is explicitly checked. The indexless native accept callback cannot
  distinguish already-selected roles after selection has completed.
- 478B8(n) multiplies native15-bit RNG47884 by n then shifts15, giving a
  bounded index0..n−1. Random discard uses nativeC37E8(player,index,other),
  preserving the accepted effect-discard path rather than send-to-GY.
- Exchange of Spirit5360 slot0 8D684 callsC066C with no arguments. C066C
  queues special native cleanup, then command5B and shuffleC05F8 for both
  players. D6A40 runsE9810(0),E9810(1); E9810 swaps Deck/GY descriptors and
  their counts. The adapter requires both Graveyards nonempty, omits the
  original LP cost/15-card condition, and leaves native routing intact.

Scope: original TF1 EU native mechanisms; no arbitrary UI text, general
continuation allocator, success guarantee for every destination replacement,
or universal two-target legality solver. Host tests cover suspended requests,
result bounds, opponent routing, CPU guess, phase errors, empty-zone guards,
role transitions and role-specific revalidation, frozen menu choice masks.
