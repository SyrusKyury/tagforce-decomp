/* TFLab: whole duels in the engine of the real game (platform/lab/lab.h), in a page or in node.
 *
 *   TFLab.open(module, cards)   module: a WebAssembly.Module or the bytes of lab.wasm; cards: the file GC.build makes -> a lab
 *     lab.number(slot)          the number the card in a slot of the file has in the duels, 0 without a card
 *     lab.duel({ decks: [{ main, extra }, { main, extra }], seed, first, players: ["robot" | "computer", ...], steps })
 *                               -> { events: [[kind, a, b, c, d]], result: "over" | "endless" | "wrong", why }   (KINDS names the kinds, lab.h explains them)
 *     lab.console()             what the game wrote on its console since the last time: the mistakes of scripts, with file and line
 *
 * A duel is the same for the same cards, decks and seed. */
"use strict";
const TFLab = (() => {
  const KINDS = ["turn", "phase", "move", "face", "lp", "use", "attack", "stats", "counters", "end"], USES = 500, TURNS = 200;
  function open(module, cards) {
    const thrown = new Error("a script failed");
    let exports, said = "";
    const text = (at, n) => new TextDecoder().decode(new Uint8Array(exports.memory.buffer, at, n).slice());
    const compiled = module instanceof WebAssembly.Module ? module : new WebAssembly.Module(module);
    exports = new WebAssembly.Instance(compiled, { lab: {
      say(at, n) { if (said.length < 20000) said += text(at, n); },
      stop(at, n) { throw new Error("the duel needs a part of the game that is not here: " + text(at, n)); },
      throw() { throw thrown; },
      protect(f, a, b) { const stack = exports.__stack_pointer.value; try { exports.lab_call(f, a, b); return 0; } catch (e) { if (e !== thrown) throw e; exports.__stack_pointer.value = stack; return 1; } },
    } }).exports;
    const at = exports.lab_file(cards.length);
    new Uint8Array(exports.memory.buffer, at, cards.length).set(cards);
    exports.lab_cards();
    return {
      number: (slot) => exports.lab_number(slot),
      console() { const all = said; said = ""; return all; },
      duel({ decks, seed = 1, first = 0, players = ["robot", "robot"], steps = 400000 }) {
        decks.forEach((deck, p) => {
          const view = new DataView(exports.memory.buffer, exports.lab_deck(p));
          view.setInt32(0, deck.main.length, true); view.setInt32(4, deck.extra.length, true);
          deck.main.slice(0, 60).forEach((n, i) => view.setUint16(8 + 2 * i, n, true));
          deck.extra.slice(0, 15).forEach((n, i) => view.setUint16(128 + 2 * i, n, true));
        });
        exports.lab_begin(seed, first, ...players.map((p) => (p === "computer" ? 1 : 0)));
        const events = [];
        let uses = 0, turn = 0;
        for (let done = 0; done < steps; done += 200) {
          const n = exports.lab_run(200), found = new Int32Array(exports.memory.buffer, exports.lab_events(), n * 5);
          for (let i = 0; i < n; i++) {
            const e = Array.from(found.subarray(i * 5, i * 5 + 5));
            events.push(e);
            if (e[0] === 0) { uses = 0; turn = e[2]; } else if (e[0] === 5) uses++;
            // neither is a mistake of the game: effects that undo each other can go on for ever, and so can a duel without damage
            if (uses > USES || turn > TURNS) return { events, result: "endless", why: uses > USES ? "effects that never stop starting each other" : "nobody wins in " + TURNS + " turns" };
          }
          const why = exports.lab_problem();
          if (why) { const b = new Uint8Array(exports.memory.buffer, why, 200); return { events, result: "wrong", why: text(why, b.indexOf(0)) }; }
          if (exports.lab_over()) return { events, result: "over", why: "" };
        }
        return { events, result: "wrong", why: "the duel does not go on" };
      },
    };
  }
  return { open, KINDS };
})();
if (typeof module !== "undefined") { module.exports = TFLab; }
