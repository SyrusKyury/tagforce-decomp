// Cards of the player in the real game: turns card patches (duel/content/patch-js) into the one file platform/pc/cards.c reads, and
// keeps the installed patches in the browser (OPFS, folder tagforce-cards). pre.js hands the file to the game when it starts.
//
// The file (little endian; every offset is from its start, pictures at multiples of 16):
//   "TFGC", version 33, number of cards, offset of the small pictures
//   per card, 172 bytes: 0 (the slot is at 134), level, race, attribute (bytes, the game's codes), ATK and DEF / 10 (u16, 0x1FF = "?"), then the
//   offsets of the name and the text (UTF-16, ended by 0), of the illustration (GIM) and of the medium picture, and the first four effects (two words
//   each: the offset of its program, see "effects" below, or 0 and the number of the card of the game whose effect it uses)
//   at 56: kind of card (0 main deck, 1 Fusion, 2 Ritual, 3 Spell, 4 Trap), icon of a Spell or Trap (the game's), limits (1 no Normal Summon,
//   2 only after a proper Summon, 4 it is a Token, 16 the game's substitutes can stand for a named material), own way (0 none, 1 from the hand, 2 from the extra deck), what happens to its materials (1 Graveyard,
//   2 banished, 3 deck), number of materials, condition of the own way (0 none, 1 no own monster,
//   2 only the opponent has monsters), rarity; then 5 materials of 8 bytes: places (1 hand, 2 field, 4 Graveyard), attribute,
//   race, lowest and highest level, number of an archetype, then one card (u16): slot + 1, or the number of a card of the game (each 0 = any)
//   at 104: the archetypes of the card (u32, bit number - 1). Only those that a material or an effect asks for have a number, 1 to 32
//   at 108: how many copies fewer than 3 a deck can have, kind of monster (1 Toon, 2 Spirit, 3 Union), u16 how many cards its text names, at 126
  //   a 16th of where they are (u16 each, slot + 1 or a number of the game)
//   at 120: the filters of the deck editor, 3 u16 as in CARD_Genre.bin (TFWriter.GENRES), and 0
//   at 112: the families of the game it belongs to (u32, bits in the order of TFWriter.FAMILIES), also those nothing asks for
//   at 116: its rules (u32, bits in the order of TFWriter.RULES)
//   at 128: its password (u32, 0 = none), then 1 when the player has to find it, 0 when three copies are there from the start, then how many counters of a kind it can have (0 = no limit), then 0, 0
//   at 136: four more effects
//   at 168: the number of the card of the game whose place it takes (u16, 0 = none), then 1 when that keeps its original effect, then the color of its frame (FRAME_COLORS, 0 = that of its kind)
//   after the cards, 32 offsets: for each number of an archetype its name (ASCII, ended by 0) when it is one of the game's own cards, or 0
//   in version 34, only when a filter or a material names several values, the sets: 128 masks (u32, bit = type or archetype number - 1; the first
//     is unused) and 64 lists of 8 cards (u16). In the bytes of a filter or a material: attribute 0x80 + a bit for each, type and archetype
//     0x80 + the number of a mask, one card 0x8000 + the number of a list
//   the pictures have the formats of the game's own files (docs/formats.md):
//   - illustration: GIM, 128x64 DXT1. It holds the 78x78 picture and the 96x12 name strip in the pieces of src/BOOT/cardlist.c
//   - medium picture: the whole card, 64x64 DXT1 without a header
//   - small pictures: one GIM, 512x256 RGB565, tiles of 22x30 in rows of 23, 184 in one; one GIM after the other, as many as the last slot needs
//
// The slot of a card is remembered by its id for ever, also after its patch is removed: a save knows the card by it.
'use strict';
if (typeof module !== 'undefined' && module.exports) {
  if (!globalThis.TFWriter) require('../../../../duel/content/patch-js/card_writer.js');
  if (!globalThis.TFCompile) require('../../../../duel/content/compile-js/compile_catalog.js');
}
const GC = (() => {
  const VERSION = 33, VERSION_SETS = 34, MASKS = 128, LISTS = 64, LIST_CARDS = 8, SETS = 4 * MASKS + 2 * LISTS * LIST_CARDS, RECORD = 172, ARCHETYPES = 32, EFFECTS = 8, SLOTS = 1600, NAME_MAX = 40, TEXT_MAX = 500, TILE_W = 22, TILE_H = 30, TILES = 23;

  // ---- the names in the questions of an effect: of the installed cards, and of those of the game (game_card_names.js)
  const GAME_NAMES = new Map(typeof TF_GAME_CARDS === 'undefined' ? [] : TF_GAME_CARDS), MOVED = typeof TF_GAME_MOVED === 'undefined' ? {} : TF_GAME_MOVED;
  let ownNames = new Map();
  const nameOfCard = (x) => (typeof x === 'string' ? ownNames.get(x) : GAME_NAMES.get(MOVED[x] || Number(x)));

  // ---- which cards can enter, and why not. monsters: the ids that a material can name
  /* A card of the game with another look and other values, and the effect it has. */
  const keepsEffect = (c) => Boolean(c.keeps) && !effects(c).programs.length && !effects(c).rules && !c.scripts.some(([name]) => name.startsWith('summon-'));
  function refusal(c, monsters = new Set()) {
    if (c.replaces && c.token) return 'a Token cannot take the place of a card of the game';
    if (keepsEffect(c)) return null;
    if (c.keeps && (c.head[0] !== 1 || c.head[5] & 2)) return `an edited ${c.head[0] === 1 ? 'Fusion Monster' : 'Spell or Trap'} has its original effect or the ones you give it, not both`;
    if (c.token) return c.head[0] === 1 && !(c.head[5] & 6) ? null : 'a Token is a monster, not a Fusion or Ritual one';
    if (c.head[0] !== 1) return effects(c).programs.length || effects(c).like || (effects(c).rules && c.head[0] === 2 && c.head[1] === 2) ? null : 'its effect cannot run in the game' + (effects(c).problems.length ? ': ' + effects(c).problems[0] : '');
    const way = summoning(c, monsters);
    if (c.head[5] & 2 && !way.materials.length) return 'a Fusion Monster needs its materials' + (way.problems.length ? ': ' + way.problems[0] : '');
    if (!(c.head[5] & 6) && c.head[6] & 2 && !way.way && !way.own && !(c.names || []).length) return 'it could never be Summoned' + (way.problems.length ? ': ' + way.problems[0] : ', it has no way of its own');
    return null;
  }

  // ---- several values in one place of a filter: a card needs only one of them
  const newSets = () => ({ masks: [0], lists: [] });
  const oneOf = (list, text) => { let k = list.findIndex((x) => String(x) === text); if (k < 0) { list.push(0); k = list.length - 1; } return k; };
  /* The byte for these numbers: 0 any, the number itself, or the place of a mask. */
  function setOf(sets, codes) {
    const all = [...new Set(codes.filter(Boolean))];
    if (all.length < 2) return all[0] || 0;
    const mask = all.reduce((n, c) => (n | 1 << c - 1) >>> 0, 0), k = oneOf(sets.masks, String(mask));
    if (k >= MASKS) throw new Error(`the filters of all installed cards have more than ${MASKS - 1} different lists of types and archetypes`);
    sets.masks[k] = mask;
    return 0x80 + k;
  }
  const attributesOf = (codes) => { const all = [...new Set(codes.filter(Boolean))]; return all.length < 2 ? all[0] || 0 : all.reduce((n, c) => n | 1 << c - 1, 0x80); };
  /* The two bytes for these cards. Those that are not installed do not count; 0xFFFF: none is. */
  function cardsIn(sets, slots, f) {
    const wanted = TFWriter.cardsOf(f), all = [...new Set(wanted.map((x) => (typeof x === 'string' ? (slots.has(x) ? slots.get(x) + 1 : 0) : x)).filter(Boolean))];
    if (all.length < 2) return all[0] || (wanted.length ? 0xFFFF : 0);
    const k = oneOf(sets.lists, String(all));
    if (k >= LISTS) throw new Error(`the filters of all installed cards have more than ${LISTS} different lists of cards`);
    sets.lists[k] = all;
    return 0x8000 + k;
  }

  // ---- how a monster is Summoned (docs/duel-engine/CARD-AUTHORING.md)
  const PLACE = { hand: 1, monster: 2, graveyard: 4 }, CONSUME = { send_to_graveyard: 1, banish: 2, shuffle_into_deck: 3 };
  const WAY_WHEN = { no_own_monsters: 1, only_opponent_monsters: 2, toon_world: 3 };
  /* { way, consume, when, materials: [at most 5, count is always 1], problems } */
  function summoning(c, monsters = new Set()) {
    const out = { way: 0, consume: 1, when: 0, materials: [], problems: [] }, decoder = new TextDecoder(), fusion = Boolean(c.head[5] & 2);
    // an effect can be the way too (own_summon): its cost and condition say how
    out.own = c.scripts.some(([name, bytes]) => { if (!name.startsWith('effect-')) return false; const text = decoder.decode(bytes), r = TFWriter.parse(text); return r ? r.timing === 'own_summon' : /\bwhen\s*=\s*["']own_summon["']/.test(text); });
    for (const [name, bytes] of c.scripts) {
      if (!name.startsWith('summon-')) continue;
      const r = TFWriter.parse(decoder.decode(bytes)), bad = (why) => out.problems.push(`${name}: ${why}`);
      if (!r || !r.summon) { bad('a script written by hand does not work in the game yet'); continue; }
      const lost = (r.materials || []).find((m) => m.named && !monsters.has(m.named));
      if (lost) { bad(`the material ${lost.named} is not among the installed cards`); continue; }
      if (r.summon === 'special' && r.consume === 'send_to_graveyard' && r.materials.some((m) => m.zone === 'graveyard' || !m.zone)) {
        bad('materials of the Graveyard cannot be sent to the Graveyard'); continue;
      }
      if (out.own && r.summon !== 'fusion') { bad('the card has a way of its own already, an effect: only one of the two works'); continue; }
      if (r.substitutes) out.substitutes = true;
      if (r.materials) out.materials = r.materials.flatMap((m) => Array(m.count || 1).fill(m));
      if (r.summon !== 'fusion') { out.way = r.summon === 'contact' ? 2 : 1; out.consume = CONSUME[r.consume] || 1; out.when = WAY_WHEN[r.when] || 0; }
    }
    if (fusion && !out.materials.length) out.way = 0;
    if (c.token) Object.assign(out, { way: 0, consume: 1, when: 0, materials: [] });
    return out;
  }
  const ICON = [0, 4, 3, 2, 5, 6, 1];                    // subtype of the catalog -> icon of the game
  function putSummoning(out, o, c, slots, archetypes, sets) {
    const s = summoning(c, new Set(slots.keys())), kind = c.head[0] !== 1 ? c.head[0] + 1 : c.head[5] & 2 ? 1 : c.head[5] & 4 ? 2 : 0, races = TFCompile.tables.RACE, attributes = TFCompile.tables.ATTRIBUTE;
    const code = (names, name) => (name ? Number(Object.keys(names).find((k) => names[k] === name)) : 0);
    out.set([kind, c.head[0] === 1 ? 0 : ICON[c.head[1]], c.token ? 4 : c.head[0] === 1 ? c.head[6] & 3 | (c.head[6] & 4 ? 8 : 0) | (s.substitutes ? 16 : 0) : 0, s.way, s.consume, s.materials.length, s.when], o + 56);
    const one = (m) => (m.named ? slots.get(m.named) + 1 : m.original || 0);
    s.materials.forEach((m, i) => out.set([PLACE[m.zone] || 0, attributesOf(TFWriter.listOf(m.attribute).map((x) => code(attributes, x))), setOf(sets, TFWriter.listOf(m.race).map((x) => code(races, x))), m.level_min || 0, 0, setOf(sets, TFWriter.listOf(m.archetype).map((x) => archetypes.indexOf(x) + 1)), one(m) & 255, one(m) >> 8], o + 64 + 8 * i));
  }

  // ---- effects: only the ones made from the editor's choices (include/host_effects.h runs them). An effect is a program:
  //   0 when, flags (1 you may refuse, 2 usable in both players' turns), number of actions, kind of cost; u16 amount of the cost;
  //   6 condition (0 none, 1 count of cards, 2 life points, 3 counters on the card), its side, at least 0 or at most 1, its zones, u16 number;
  //   12 chance (0 none, 1 coin, 2 die), lowest result of the die, 2 bytes 0
  //   16 filter of the cost, 36 filter of the condition; 56 u32 offset of its text for a question; 60 whose turn or Summon, 1 = one of the
  //   actions, u16 0; 64 how often for all copies (LIMIT), what it saves from (BY, + 4 another monster: 66 its filter)
  //   90 how many conditions and costs are in the list after the actions (HOST_CLAUSE in include/host_cards.h); then 6 and 3 are 31
  //   96 per action, 96 bytes: verb, side, which cards, how many; zones, side and zones of "for each", 1 lasts while on the field (or, for a
  //      prohibition, in the next turn too) + 2 x (1 becomes the amount, 2 doubled, 3 halved); s16 amount, what it is a part of (OF, STAT); u32 rules, or u16
  //      prohibitions, or type and level and u16 DEF of a Token (a Token card of the player or a Token of the game: the "one card" of the filter); 16 filter of the cards; 36 filter of "for each"; 56 u32 text;
  //      60 FLAG, attribute (or type), only the first n cards of the deck, 1 = to the opponent's field; 64 filter of the card at 84 (OF), 85 1 = only if it does not fit
  // A filter, 20 bytes: kinds (1 Normal, 2 Effect, 4 Fusion, 8 Ritual Monster, 16 Spell, 32 Trap, 64 a monster with a Flip effect), attribute, race, icons of Spells and
  // Traps (bits), lowest and highest level, number of an archetype, flags (1 face-up, 2 face-down, 4 attack, 8 defense, 16 not this card);
  // u16 lowest and highest ATK and DEF / 10 (highest 0xFFFF = any), u16 one card (slot + 1 or a number of the game, 0 = any), u16 0.
  // Sides: 0 yours, 1 the opponent's, 2 both. Zones: 1 monsters, 2 Spells and Traps, 4 hand, 8 deck, 16 Graveyard, 32 banished, 64 extra deck, 128 the counters on the card
  const WHEN = { normal_summon: 1, summon: 2, destroyed_battle: 3, ignition: 4, quick: 4, always: 5, attacks: 7, to_graveyard: 8, standby: 9, flipped: 10,
    activate: 11, ritual: 11, on_attack: 12, on_summon: 13, on_activation: 14, equipped: 15, equipped_attacks: 7, equipped_battle_damage: 23, equipped_destroys: 24, battles: 47, battled: 48, equipped_battled: 48, discarded: 16, milled: 17,
    destroyed: 18, destroyed_effect: 19, end_phase: 20,
    leaves_field: 21, banished: 22, battle_damage: 23, destroys: 24, any_summon: 25, spell: 26, drawn: 27, targeted: 28, on_summon_try: 29, would_be_destroyed: 30, other_destroyed: 30, another_destroyed: 32, another_sent_to_graveyard: 33, another_banished: 34, another_attacks: 35, player_draws: 36, player_gains_lp: 37, player_damaged: 38, attacked: 39, added_to_hand: 40, returned_to_deck: 41, control_changed: 42, position_changed: 43, negated: 44, another_returned_to_hand: 45, another_returned_to_deck: 46, battle_end: 49, draw_phase: 50, another_battles: 51, another_position_changed: 52, chain_over: 53, own_summon: 54, from_hand: 4, from_hand_quick: 4, from_graveyard: 4, quick_activation: 4, from_hand_activation: 4, set_destroyed: 18 };
  const VERB = { damage: 1, gain_lp: 2, draw: 3, mill: 4, destroy: 5, banish: 6, send: 7, to_hand: 8, to_deck: 9, summon: 10, atk: 11, def: 12, position: 13,
    face_down: 14, face_up: 15, control: 16, negate: 17, fusion: 18, ritual: 19, rule: 20, negate_attack: 21, end_battle: 22, negate_summon: 23, disable: 24, level: 25,
    attribute: 26, race: 27, token: 28, counter: 29, forbid: 30, look_hand: 31, look_deck: 32, order: 33, equip: 34, swap: 35, nothing: 37, choose: 38, life: 39, damage_rule: 40, more_summons: 41, hand_limit: 42, draw_more: 43, win: 44, union: 45, immune: 46, banish_instead: 47, discard: 48, place: 49, move: 50, attack_again: 51, swap_stats: 52, attach: 53, battle_damage: 54, attack_cost: 55, retarget: 56, attack_player: 57, perish: 58, pay: 59, reveal: 60, tributes: 61, two_tributes: 62, summon_if: 63, own_summon: 64, become_monster: 65, declare: 66, excavate: 67, open_hand: 68, ritual_material: 69, wear: 70, lay: 71, name: 72, wake: 73, block: 74, one_kind: 75, copy: 76, set_again: 77, throw: 78, give: 79, use_for: 80 };
  const WHY = { effect: 1, cost: 2, tribute: 4, material: 8, battle: 16, rule: 32 }, HOW = { normal: 1, tribute: 2, flip: 4, special: 8, fusion: 16, ritual: 32 }, LATER = { end_phase: 1, standby: 2 };
  const all = (list, codes) => (list || []).reduce((n, k) => n | codes[k], 0);
  const CHANGE = { none: 1, half: 2, double: 3, reflect: 4, turn: 5 }, BY = { battle: 1, effects: 2, gained: 3 }, LIMIT = { name: 1, duel: 2 };
  // byte 60 of an action
  const FLAG = { if_did: 1, keep: 2, top: 4, bottom: 8, defense: 16, face_down: 32, they_choose: 64, no_target: 128 };
  // bytes 10 and 11: the amount is a percentage of this number of a card (or points for each level)
  const ROLE = { attacker: 1, target: 2, direct: 3 }, OF = { declared: 5, shown: 6, column: 6, other: 14, used: 9, behind: 10, ahead: 11, event: 12, cards: 13, foe: 8, self: 1, each: 2, chosen: 3, culprit: 4, you: 5, opponent: 6, paid: 7 }, STAT = { atk: 1, def: 2, base_atk: 3, base_def: 4, level: 5, counters: 6 };
  const COUNTER = (k) => (k === 'any' ? 31 : Math.max(0, Object.keys(TFWriter.COUNTERS).indexOf(k || 'spell'))), ON = { self: 1, opponent: 2, both: 3 };
  const PICK = { choose: 0, all: 1, random: 2, self: 3, culprit: 4, equipped: 5, chosen: 6, used: 7, other: 8 }, SIDE = { self: 0, opponent: 1, both: 2 };
  const ZONE = { monster: 1, spell_trap: 2, hand: 4, deck: 8, graveyard: 16, banished: 32, extra: 64, counters: 128 };
  const COST = { life: 1, discard: 2, tribute_self: 3, tribute: 4, banish_grave: 5, send_field: 6, counters: 7, half_life: 8, to_hand: 9, to_deck: 10, banish_hand: 11, banish_field: 12, mill: 13, send_deck: 14, grave_to_deck: 15, banish_self: 16, self_to_hand: 17, send_self: 18, reveal: 19, move: 20 };
  const PER = { counters: 128, paid: 129, chosen: 130, die: 131, used: 132, link: 133 }, IF = { count: 1, life: 2, counters: 3, card: 4, did: 5, compare: 6, phase: 7, used: 8, chain: 9, battle: 10, thrown: 11 }, LIST = 31, CLAUSE = 84;
  const DID = { ...Object.fromEntries(Object.keys(TFWriter.DEEDS).map((k, i) => [k, i + 1])), ...Object.fromEntries(Object.keys(TFWriter.POINTS).map((k, i) => [k, i + 32])) }, DURING = { turn: 0, last_turn: 1, duel: 2, summoned: 3 }, STATS_LIKE = { higher: 1, lower: 2, equal: 3 }, NAMED = { by: 1, names: 2, either: 3 }, SAME_BIT = { race: 16, attribute: 32, name: 64, archetype: 128 };
  const WAS = Object.fromEntries(Object.keys(TFWriter.WAS).map((k, i) => [k, i + 1])), RANK = Object.fromEntries(Object.keys(TFWriter.RANKS).map((k, i) => [k, i + 1]));
  const NAMES = 8;                                       // cards a text can name
  const KINDS = { normal: 1, effect: 2, fusion: 4, ritual: 8, flip: 64 }, HEAD = 136, STEP = 96;
  // a Flip Summon posts both of these itself; every other pair can be on one card, also twice the same moment
  const SAME = [['summon', 'flipped']];
  const bits = (list) => list.reduce((n, z) => n | ZONE[z], 0);
  const filtersOf = (p) => [...TFWriter.costsOf(p).map((c) => c.filter), ...[p, ...TFWriter.ifsOf(p)].flatMap((c) => [c.filter, c.cause && c.cause.card, c.cause && c.cause.used]), p.which, p.aims && p.aims.filter, ...p.do.flatMap((s) => [s.filter, s.against && s.against.filter, s.per && s.per.filter, s.fits, s.number && s.number.filter, s.of && s.of.filter, s.only && s.only.filter])].filter(Boolean);
  /* slots: id -> slot of the cards of the player (placeOf); archetypes: their numbers - 1 */
  function encode(p, rules, slots, archetypes, textAt = () => 0, sets = newSets()) {
    const ifs = TFWriter.ifsOf(p), costs = TFWriter.costsOf(p);
    const more = (list) => (list === ifs ? list.length > 1 || list.some((c) => IF[c.kind] > 4 || c.counter || c.on) : list.length > 1 || list.some((c) => c.up_to || c.kind === 'move' || c.counter || c.on)) ? list.length : 0;    // one alone is in the head
    const out = new Uint8Array(HEAD + STEP * p.do.length + CLAUSE * (more(ifs) + more(costs))), v = new DataView(out.buffer);
    const code = (names, name) => (name ? Number(Object.keys(names).find((k) => names[k] === name)) || 0 : 0);
    const filter = (at, f = {}) => {
      const kinds = f.monster ? f.monster.reduce((n, k) => n | KINDS[k], 0) : { monster: 15, spell: 16, trap: 32 }[f.card] || 0;
      const icons = (f.spell || []).reduce((n, k) => n | 1 << ICON[TFWriter.SPELL_KINDS.indexOf(k)], 0);
      const face = { up: 1, down: 2 }[f.face] || 0, position = { attack: 4, defense: 8 }[f.position] || 0;
      const codes = (v, names) => TFWriter.listOf(v).map((x) => code(names, x));
      out.set([kinds, attributesOf(codes(f.attribute, TFCompile.tables.ATTRIBUTE)), setOf(sets, codes(f.race, TFCompile.tables.RACE)), icons, (f.level_min || 0) | (RANK[f.rank] || 0) << 4, (f.level_max || 0) | (WAS[f.was] || 0) << 4,
        setOf(sets, TFWriter.listOf(f.archetype).map((x) => archetypes.indexOf(x) + 1)), face | position | (f.other ? 16 : 0) | (f.this_turn ? 32 : 0) | (f.by_this ? 64 : 0) | (f.different ? 128 : 0)], at);
      const stat = (n, none) => (n === undefined ? none : Math.round(n / 10));
      [stat(f.atk_min, 0), stat(f.atk_max, 0xFFFF), stat(f.def_min, 0), stat(f.def_max, 0xFFFF), cardsIn(sets, slots, f)]
        .forEach((n, k) => v.setUint16(at + 8 + 2 * k, n, true));
      const l = f.like, how = (k) => STATS_LIKE[l[k]] || 0;
      out[at + 18] = (f.material ? 1 : 0) | (l ? OF[l.card] << 1 | (l.card === 'column' ? 2 : l.shown ? 1 : NAMED[l.named] || 0) << 4 | how('level') << 6 : f.was === 'counters' ? ((f.counters || 1) - 1) << 4 : 0);
      out[at + 19] = l ? (l.same || []).reduce((n, k) => n | SAME_BIT[k], how('atk') | how('def') << 2) : f.was === 'counters' ? COUNTER(f.counter) : 0;
    };
    const c = more(costs) ? {} : p.cost || {}, i = more(ifs) ? null : p.if;
    out.set([WHEN[TFWriter.ANSWERS[p.timing] || p.timing], (p.optional ? 1 : 0) | (p.in_time ? 128 : 0) | ({ quick: 2, from_hand: 16, from_hand_quick: 18, from_graveyard: 32, quick_activation: 6, from_hand_activation: 22 }[p.timing] || (TFWriter.ANSWERS[p.timing] ? 64 : 0)) | ({ hand: 16, graveyard: 32, banished: 48 }[p.waits] || 0), p.do.length, more(costs) ? LIST : COST[c.kind] || 0]);
    v.setUint16(4, c.n || 0, true);
    filter(16, c.filter);
    const condition = (x, at) => {
      if (x.kind === 'card') out.set([4, OF[x.card], x.not ? 1 : 0], at);
      else if (x.kind === 'compare') out.set([6, x.of === 'life' ? 1 : 0, { more: 0, fewer: 1, equal: 2 }[x.cmp], x.from ? bits(x.from) : 0], at);
      else if (x.kind === 'phase') out.set([7, SIDE[x.side], 0, x.phases.reduce((n, k) => n | 1 << Object.keys(TFWriter.PHASES).indexOf(k), 0)], at);
      else if (x.kind === 'counters') out.set([3, ON[x.on] || 0, x.cmp === 'at_most' ? 1 : 0, COUNTER(x.counter)], at);
      else if (x.kind === 'battle') out.set([10, x.who === 'this' ? 3 : SIDE[x.who], 0, ROLE[x.role] || 0], at);
      else out.set([IF[x.kind], x.who === 'this' ? 3 : SIDE[x.side || x.who] || 0, x.cmp === 'at_most' ? 1 : 0, x.from ? bits(x.from) : 0], at);
      v.setUint16(at + 4, x.n || 0, true);
    };
    if (i) condition(i, 6);
    if (more(ifs)) out[6] = LIST;
    out.set([more(ifs), more(costs)], 90);
    filter(36, i ? i.filter : undefined);
    if (p.chance) out.set([p.chance.kind === 'coin' ? 1 : 2, p.chance.min || 0, p.chance.each ? p.chance.coins || 1 : 0], 12);
    // an answer to what a player does: 0 the opponent, 1 you, 2 both
    out.set([TFWriter.DOES.includes(p.timing) ? { self: 1, both: 2 }[p.turn] || 0 : ROLE[p.role] || SIDE[p.turn] || 0, p.one_of ? (p.chooser ? 2 : 1) : 0], 60);
    if (p.timing === 'quick_activation' || p.timing === 'from_hand_activation') out[15] = WHEN.on_activation;
    out.set([p.aims ? { this: 1, yours: 2, any: 3, player: 4 }[p.aims.card] : 0, (p.given ? 2 : p.timing === 'set_destroyed' ? 1 : 0) | (p.group || 0) << 4 | (p.group_more ? 128 : 0), (p.does || []).reduce((n, k) => n | 1 << Object.keys(TFWriter.EFFECTS).indexOf(k), 0)], 93);
    if (p.aims && p.aims.card !== 'this' && p.aims.card !== 'player') filter(116, p.aims.filter);
    out.set([LIMIT[p.limit] || 0, (BY[p.by] || 0) | (p.timing === 'other_destroyed' ? 4 : 0)], 64);
    /* include/host_cards.h, HOST_CAUSE_BLOCK: whose card, why, from where, how, to where, the filters of that card and of the monsters used */
    const cause = (c, at, to, doer, used) => {
      if (!c) return;
      out.set([{ self: 1, opponent: 2, this: 3 }[c.by] || 0, all(c.why, WHY), bits(c.from || []), all(c.how, HOW)], at);
      out[to] = bits(c.to || []);
      if (c.card) filter(doer, c.card);
      if (c.used) filter(used, c.used);
    };
    filter(66, p.which);
    cause(p.cause, 86, 92, 96, 116);
    v.setUint32(56, textAt(TFWriter.effectQuestion(p, nameOfCard)), true);
    p.do.forEach((s, k) => {
      const o = HEAD + STEP * k, number = s.number || {}, per = s.against || (s.per && s.per.from ? s.per : s.of && s.of.from ? s.of : number.from ? number : null);
      out.set([VERB[s.verb], SIDE[s.side] || 0, PICK[s.pick] || 0, s.count || 0, s.from ? bits(s.from) : s.verb === 'fusion' ? bits(TFWriter.FUSION_FROM) : s.pick === 'used' ? bits(['graveyard', 'banished', 'hand', 'deck'].filter((z) => TFWriter.VERBS[s.verb].from.slice(0, TFWriter.VERBS[s.verb].usual).includes(z))) : s.pick === 'chosen' || s.pick === 'culprit' || s.pick === 'other' || s.later ? bits((TFWriter.VERBS[s.verb].from || []).slice(0, TFWriter.VERBS[s.verb].usual)) : 0, per ? SIDE[per.side] : 0, per ? (per.from ? bits(per.from) : 0) : s.per || s.number ? PER[Object.keys(s.per || s.number)[0]] : 0, (s.until && s.until !== 'damage_step' && !(s.until === 'next_turn' && s.verb !== 'forbid') ? 1 : 0) | ({ set: 1, until: 1, double: 2, half: 3 }[s.mode] || 0) << 1], o);
      v.setInt16(o + 8, s.n || 0, true);
      if (s.of) out.set([OF[s.of.card], (STAT[s.of.stat] || 0) | (s.of.stat === 'counters' ? COUNTER(s.of.counter) << 3 : 0)], o + 10);
      if (s.per && s.per.counters) out[o + 11] = COUNTER(s.per.counter) << 3;

      v.setUint32(o + 12, TFWriter.RULES.reduce((n, x, b) => n | (s.rules && s.rules.includes(x.key) ? 1 << b : 0), 0), true);
      const flags = (s.if_did ? FLAG.if_did : 0) | (s.keep ? FLAG.keep : 0) | (FLAG[s.place] || 0) | (FLAG[s.position] || 0) | ((s.by && s.by !== 'self') || (s.verb === 'discard' && s.side === 'opponent' && s.pick === 'choose' && !s.by) ? FLAG.they_choose : 0) | (s.verb === 'place' && !s.face_up ? FLAG.face_down : 0) | (s.no_target ? FLAG.no_target : 0);
      const value = (names, name) => (name === 'declared' ? 31 : code(names, name)), attribute = value(TFCompile.tables.ATTRIBUTE, s.attribute), race = value(TFCompile.tables.RACE, s.race);
      if (s.verb === 'token' || s.verb === 'become_monster') { out.set([race || 1, s.level || 1], o + 12); v.setUint16(o + 14, s.def || 0, true); }
      if (s.verb === 'battle_damage') out.set([CHANGE[s.change], s.whose ? 1 : 0], o + 12);
      if (s.pay || (s.alone && !s.uses) || s.onto) out[o + 12] = 1;
      if (s.verb === 'ritual' && s.from) out[o + 12] = bits(s.where || ['hand']);
      if (s.verb === 'fusion' || s.verb === 'ritual') out[o + 13] = (s.exact ? 1 : 0) | (s.both ? 2 : 0) | (s.itself ? 4 : 0) | (s.without_spell ? 8 : 0);
      if (s.verb === 'name') out.set([(s.where || []).reduce((n, z) => n | (z === 'field' ? 1 : 2), 0), s.as ? 1 : 0], o + 12);
      if (s.verb === 'ritual_material') out[o + 12] = s.way === 'graveyard' ? 2 : 1;
      if (s.verb === 'counter') out.set([COUNTER(s.counter), s.all ? 1 : 0], o + 12);
      if (s.verb === 'block') out[o + 4] = ZONE[s.zone || 'monster'];
      if (s.uses) out.set([Object.keys(TFWriter.USES).reduce((n, key, b) => n | (s.uses.includes(key) ? 1 << b : 0), 0), (s.never ? 1 : 0) | (s.alone ? 2 : 0)], o + 12);
      if (s.verb === 'one_kind') out[o + 12] = 1 + Object.keys(TFWriter.ONE_KINDS).indexOf(s.what);
      if (s.verb === 'declare') out[o + 12] = 1 + Object.keys(TFWriter.DECLARES).indexOf(s.what);
      if (s.verb === 'excavate') { out[o + 2] = PICK.all; out[o + 4] = ZONE.deck; out[o + 13] = s.stop ? 1 : 0; }
      if (s.verb === 'damage_rule') out.set([CHANGE[s.change], BY[s.damage] || 0], o + 12);
      filter(o + 64, s.only && s.only.filter);
      if (s.only) { out.set([OF[s.only.card], s.only.not ? 1 : 0], o + 84); out[o + 90] = ROLE[s.only.role] || 0; }
      if (s.on) out[o + 85] |= s.on.reduce((n, x) => n | 2 << x, 0);
      out.set([s.ignore ? 1 : 0, { banish: 2, deck: 3 }[s.consume] || 0, LATER[s.later] || 0, s.up_to ? 1 : 0], o + 86);
      out.set([s.until === 'damage_step' ? 14 : s.until === 'next_turn' && s.verb !== 'forbid' ? 1 : 0, s.except ? 1 : 0, s.number ? 1 : 0, Object.keys(TFWriter.LINKS).indexOf(s.link) + 1, s.maybe ? 1 : 0], o + 91);
      if (s.forbid) v.setUint32(o + 12, Object.keys(TFWriter.FORBIDS).reduce((n, key, b) => n | (s.forbid.includes(key) ? 1 << b : 0), 0), true);
      if (p.one_of) v.setUint32(o + 56, textAt(TFWriter.stepQuestion(s, p.chooser, nameOfCard)), true);
      out.set([flags, s.verb === 'race' ? race : s.verb === 'token' || s.verb === 'become_monster' ? attribute || 1 : attribute, s.top || 0, s.dest ? 1 : 0], o + 60);
      filter(o + 16, s.token ? { named: s.token } : s.verb === 'token' ? { original: s.original } : s.filter);
      filter(o + 36, per ? per.filter : s.fits || (s.of && s.of.filter) || (s.per && s.per.filter));
      if (s.verb === 'tributes') { out.set([s.instead ? 1 : 0, s.no_set ? 1 : 0], o + 12); v.setUint32(o + 56, textAt(TFWriter.stepQuestion(s, undefined, nameOfCard)), true); }
      if (s.summons) v.setUint16(o + 12, Object.keys(TFWriter.FORBIDS).reduce((n, key, b) => n | (s.summons.includes(key) ? 1 << b : 0), 0), true);
    });
    const list = HEAD + STEP * p.do.length;
    if (more(ifs)) ifs.forEach((x, k) => {
      const o = list + CLAUSE * k;
      condition(x, o);
      if (x.kind === 'did') out.set([DID[x.what], DURING[x.when]], o + 6);
      out[o + 8] = x.join === 'or' ? 1 : 0;
      filter(o + 16, x.filter);
      cause(x.cause, o + 36, o + 40, o + 44, o + 64);
    });
    const ways = TFWriter.waysOf(costs);
    if (more(costs)) costs.forEach((x, k) => {
      const o = list + CLAUSE * (more(ifs) + k), way = ways.length > 1 && ways.find((w) => w[0] === x);
      out[o] = COST[x.kind];
      if (x.kind === 'move') out.set([SIDE[x.side], Object.keys(TFWriter.GOES).indexOf(x.to), bits(x.from)], o + 1);
      if (x.kind === 'counters') out.set([ON[x.on] || 0, 0, COUNTER(x.counter)], o + 1);
      v.setUint16(o + 4, x.n || 0, true);
      out.set([x.join === 'or' ? 1 : 0, x.up_to ? 1 : 0], o + 8);
      if (way) v.setUint32(o + 12, textAt(TFWriter.wayQuestion(way, p, nameOfCard)), true);
      filter(o + 16, x.filter);
    });
    return out;
  }

  /* The texts between quotes in a script: the archetypes and cards it can name are among them. */
  const stringsOf = (text) => [...new Set([...text.matchAll(/"([^"\n\\]*)"|'([^'\n\\]*)'/g)].map((m) => m[1] || m[2] || ''))].filter(Boolean);
  /* A script written by hand, as platform/pc/card_script.c reads it: 31, kind of card (0 monster, 3 Spell, 4 Trap), u16 number of names, u32 length
     of the text, 64 bytes for its name; the text and a 0; the names: 1 archetype or 2 card, u16 its number, text and a 0. */
  function scriptBlock(p, head, slots, archetypes) {
    const enc = new TextEncoder(), bytes = [], names = [];
    for (const s of stringsOf(new TextDecoder().decode(p.script))) {
      if (archetypes.includes(s)) names.push([1, archetypes.indexOf(s) + 1, s]);
      if (slots.has(s)) names.push([2, slots.get(s) + 1, s]);
    }
    const u16 = (n) => [n & 255, n >> 8], n = p.script.length;
    bytes.push(31, head[0] === 1 ? 0 : head[0] + 1, ...u16(names.length), ...u16(n & 0xFFFF), ...u16(n >>> 16));
    const file = enc.encode(p.name).slice(0, 63);
    bytes.push(...file, ...new Array(64 - file.length).fill(0), ...p.script, 0);
    names.forEach(([kind, number, s]) => bytes.push(kind, ...u16(number), ...enc.encode(s), 0));
    return Uint8Array.from(bytes);
  }

  /* { programs: [at most 8], like: the card of the game whose effect it uses or 0, archetypes: those the programs ask for, named: the cards of
     the player they name, tokens: the Token cards they put on the field, rules: bits, problems: [text] } of a decoded card */
  function effects(c, like = 0) {
    const out = { programs: [], files: [], like: like >= 4000 && like <= 6957 ? like : 0, archetypes: [], named: [], tokens: [], rules: 0, problems: [] };
    const moments = [], decoder = new TextDecoder();
    const head = c.head || [1, 0];
    const card = { type: head[0] === 1 ? 'monster' : head[0] === 2 ? 'spell' : 'trap', subtype: ['normal', 'continuous', 'equip', 'field', 'quick-play', 'ritual', 'counter'][head[1]], token: c.token, ability: c.ability };
    for (const [name, bytes] of c.scripts) {
      if (!name.startsWith('effect-')) continue;
      const r = TFWriter.parse(decoder.decode(bytes)), bad = (why) => out.problems.push(`${name}: ${why}`);
      if (!r) {                                          // by hand: the game reads it itself (platform/pc/card_script.c)
        if (out.programs.length + (out.like ? 1 : 0) === EFFECTS) { bad(`the game takes at most ${EFFECTS} effects, a borrowed one included`); continue; }
        out.programs.push({ script: bytes, name: `${c.id}/${name}` });
        out.files.push(name);
        const text = decoder.decode(bytes), asked = (key) => [...text.matchAll(new RegExp(`\\b${key}\\s*[=(]\\s*["']([^"'\\n]+)["']`, 'g'))].map((m) => m[1]);
        out.archetypes.push(...asked('archetype').filter((x) => TFWriter.archetype(x) === x));
        out.named.push(...asked('named'));
        out.tokens.push(...asked('token'));
        continue;
      }
      if (!r.program && TFWriter.rulesOf(r).length) { out.rules |= TFWriter.RULES.reduce((n, x, i) => n | (TFWriter.rulesOf(r).includes(x.key) ? 1 << i : 0), 0); continue; }
      const p = TFWriter.upgrade(card, r);
      if (!p || !WHEN[TFWriter.ANSWERS[p.timing] || p.timing]) { bad('this effect does not work in the game yet'); continue; }
      const clash = (t) => SAME.some((group) => t !== p.timing && group.includes(t) && group.includes(p.timing));
      if (moments.some(clash)) { bad('the game cannot tell a Flip Summon from being flipped: one effect for both'); continue; }
      if (out.programs.length + (out.like ? 1 : 0) === EFFECTS) { bad(`the game takes at most ${EFFECTS} effects, a borrowed one included`); continue; }
      moments.push(p.timing);
      out.programs.push(p);
      out.files.push(name);
      out.archetypes.push(...filtersOf(p).flatMap((f) => TFWriter.listOf(f.archetype)));
      out.tokens.push(...p.do.map((s) => s.token).filter(Boolean));
      out.named.push(...filtersOf(p).flatMap((f) => TFWriter.cardsOf(f)).filter((x) => typeof x === 'string'));
    }
    return out;
  }

  // ---- pictures: RGBA in, the game's formats out
  function dxt1(rgba, w, h) {
    const out = new Uint8Array(w * h / 2), v = new DataView(out.buffer), px = new Int32Array(64);
    const near = (x, most) => Math.max(0, Math.min(most, Math.round(x * most / 255))), pack565 = (c) => near(c[0], 31) << 11 | near(c[1], 63) << 5 | near(c[2], 31);
    const wide = (c) => [(c >> 11) * 255 / 31, (c >> 5 & 63) * 255 / 63, (c & 31) * 255 / 31];
    for (let by = 0, at = 0; by < h; by += 4) for (let bx = 0; bx < w; bx += 4, at += 8) {
      const solid = [];
      for (let i = 0; i < 16; i++) {
        const o = ((by + (i >> 2)) * w + bx + (i & 3)) * 4;
        for (let k = 0; k < 4; k++) px[i * 4 + k] = rgba[o + k];
        if (px[i * 4 + 3] >= 128) solid.push(i);
      }
      // the two colors that are farthest apart are a first guess for the ends; then the ends that leave the smallest error
      let a = solid[0] || 0, b = a, far = -1;
      for (const i of solid) for (const j of solid) {
        const d = (px[i * 4] - px[j * 4]) ** 2 + (px[i * 4 + 1] - px[j * 4 + 1]) ** 2 + (px[i * 4 + 2] - px[j * 4 + 2]) ** 2;
        if (j > i && d > far) { far = d; a = i; b = j; }
      }
      const holes = solid.length < 16;                   // the first color not above the second: 3 colors and transparent
      let best = null;
      const attempt = (u, w) => {
        let [c0, c1] = [pack565(u), pack565(w)];
        if (holes ? c0 > c1 : c0 < c1) [c0, c1] = [c1, c0];
        const p = wide(c0), q = wide(c1), shares = c0 > c1 ? [1, 0, 2 / 3, 1 / 3] : [1, 0, 0.5], colors = shares.map((t) => p.map((x, k) => x * t + q[k] * (1 - t)));
        const picks = new Uint8Array(16).fill(3);
        let error = 0;
        for (const i of solid) {
          let low = Infinity;
          for (let n = 0; n < colors.length; n++) {
            const d = (px[i * 4] - colors[n][0]) ** 2 + (px[i * 4 + 1] - colors[n][1]) ** 2 + (px[i * 4 + 2] - colors[n][2]) ** 2;
            if (d < low) { low = d; picks[i] = n; }
          }
          error += low;
        }
        if (!best || error < best.error) best = { error, c0, c1, picks, shares };
        return { picks, shares };
      };
      /* The two ends that fit these picks best (least squares); null when all pixels have the same. */
      const fitted = ({ picks, shares }) => {
        let aa = 0, ab = 0, bb = 0;
        const x = [0, 0, 0], y = [0, 0, 0];
        for (const i of solid) {
          const t = shares[picks[i]], u = 1 - t;
          aa += t * t; ab += t * u; bb += u * u;
          for (let k = 0; k < 3; k++) { x[k] += t * px[i * 4 + k]; y[k] += u * px[i * 4 + k]; }
        }
        const det = aa * bb - ab * ab;
        return Math.abs(det) < 1e-6 ? null : [[0, 1, 2].map((k) => (x[k] * bb - y[k] * ab) / det), [0, 1, 2].map((k) => (y[k] * aa - x[k] * ab) / det)];
      };
      if (solid.length) {
        const color = (i) => [px[i * 4], px[i * 4 + 1], px[i * 4 + 2]], mean = [0, 1, 2].map((k) => solid.reduce((n, i) => n + px[i * 4 + k], 0) / solid.length);
        let axis = color(a).map((x, k) => x - color(b)[k]);
        for (let n = 0; n < 4; n++) {                    // the direction in which the colors of the block differ most
          const to = [0, 0, 0];
          for (const i of solid) { const d = color(i).map((x, k) => x - mean[k]), t = d[0] * axis[0] + d[1] * axis[1] + d[2] * axis[2]; for (let k = 0; k < 3; k++) to[k] += d[k] * t; }
          const size = Math.hypot(...to);
          if (!size) break;
          axis = to.map((x) => x / size);
        }
        const size = Math.hypot(...axis) || 1, along = solid.map((i) => color(i).reduce((n, x, k) => n + (x - mean[k]) * axis[k] / size, 0));
        const at = (t) => mean.map((x, k) => x + axis[k] / size * t);
        for (let start of [[color(a), color(b)], [at(Math.max(...along)), at(Math.min(...along))]]) {
          for (let n = 0; n < 4 && start; n++) start = fitted(attempt(...start));
        }
      } else best = { c0: 0, c1: 0, picks: new Uint8Array(16).fill(3) };
      const { c0, c1 } = best;
      let bits = 0;
      for (let i = 0; i < 16; i++) bits |= best.picks[i] << 2 * i;
      v.setUint32(at, bits >>> 0, true);                 // the PSP has the indices first
      v.setUint16(at + 4, c0, true);
      v.setUint16(at + 6, c1, true);
    }
    return out;
  }

  function rgb565(rgba, w, h) {                          // red in the low bits, unlike DXT1
    const out = new Uint8Array(w * h * 2);
    for (let i = 0; i < w * h; i++) {
      const c = rgba[i * 4] >> 3 | (rgba[i * 4 + 1] >> 2) << 5 | (rgba[i * 4 + 2] >> 3) << 11;
      out[i * 2] = c; out[i * 2 + 1] = c >> 8;
    }
    return out;
  }

  /* One image: magic, root, picture and image blocks, pixels at 0x80. */
  function gim(format, bpp, w, h, pixels) {
    const out = new Uint8Array(0x80 + pixels.length), v = new DataView(out.buffer);
    out.set(new TextEncoder().encode('MIG.00.1PSP'));
    const block = (at, id, size, child) => { v.setUint16(at, id, true); v.setUint32(at + 4, size, true); v.setUint32(at + 8, child, true); v.setUint32(at + 12, 0x10, true); };
    block(0x10, 2, out.length - 0x10, 0x10);
    block(0x20, 3, out.length - 0x20, 0x10);
    block(0x30, 4, out.length - 0x30, out.length - 0x30);
    [[0, 0x30], [4, format], [6, 0], [8, w], [10, h], [12, bpp], [14, 16], [16, 1], [18, 2], [0x2A, 1], [0x2C, 1], [0x2E, 1]]
      .forEach(([at, n]) => v.setUint16(0x40 + at, n, true));
    v.setUint32(0x58, 0x30, true);                       // where the offset of the only frame is
    v.setUint32(0x5C, 0x40, true);
    v.setUint32(0x60, pixels.length + 0x40, true);
    v.setUint32(0x70, 0x40, true);                       // that offset
    out.set(pixels, 0x80);
    return out;
  }

  /* 78x78 picture and 96x12 name strip -> the 128x64 texture. [source, sx, sy, w, h, x, y], from cardlist_v_pict and cardlist_v_pict2. */
  const PIECES = [[0, 0, 0, 78, 60, 0, 0], [0, 0, 60, 48, 18, 80, 0], [0, 48, 60, 30, 18, 80, 20],
    [1, 0, 0, 48, 12, 80, 40], [1, 48, 0, 48, 8, 80, 52], [1, 48, 8, 48, 4, 0, 60]];
  function cutUp(picture, strip) {
    const out = new Uint8ClampedArray(128 * 64 * 4), from = [[picture, 78], [strip, 96]];
    for (const [k, sx, sy, w, h, x, y] of PIECES) {
      const [src, sw] = from[k];
      for (let r = 0; r < h; r++) out.set(src.subarray(((sy + r) * sw + sx) * 4, ((sy + r) * sw + sx + w) * 4), ((y + r) * 128 + x) * 4);
    }
    return out;
  }

  const archetypesOf = (cards, ids) => {
    const all = [...new Set(cards.flatMap((c) => [...summoning(c.card, ids).materials.flatMap((m) => TFWriter.listOf(m.archetype)), ...effects(c.card, c.like).archetypes]))].filter(Boolean).sort();
    if (all.length > ARCHETYPES) throw new Error(`the materials and effects of all installed cards ask for ${all.length} archetypes, the game takes ${ARCHETYPES}`);
    return all;
  };
  /* What a material or a filter that names it has, less 1: its slot, or for an edited card of the game the number of that card. */
  const placeOf = (c) => (c.card.replaces ? c.card.replaces - 1 : c.slot);
  function collect(cards, sets) {
    const slots = new Map(cards.map((c) => [c.card.id, placeOf(c)])), archetypes = archetypesOf(cards, new Set(slots.keys()));
    for (const c of cards) {
      const found = effects(c.card, c.like);
      found.programs.forEach((p) => { if (!p.script) encode(p, found.rules, slots, archetypes, undefined, sets); });
      putSummoning(new Uint8Array(RECORD), 0, c.card, slots, archetypes, sets);
    }
  }

  // ---- the file. cards: [{ slot, card (decoded, card_patch.js), picture 78x78, strip 96x12, medium 64x64, small 22x30 }], RGBA
  function build(cards) {
    if (!cards.length) return new Uint8Array(0);
    const parts = [], records = [];
    /* the offsets in the file depend on whether it has sets, so a first pass only collects them */
    const sets = newSets(), first = 16 + RECORD * cards.length + 4 * ARCHETYPES;
    collect(cards, sets);
    const some = sets.masks.length > 1 || sets.lists.length > 0, start = first + (some ? SETS : 0);
    let at = start;
    const add = (bytes, align) => { const pad = -at & (align - 1); if (pad) parts.push(new Uint8Array(pad)); at += pad; const o = at; parts.push(bytes); at += bytes.length; return o; };
    const text = (s, max) => {
      const chars = Array.from(s.replace(/\r\n?/g, '\n').replace(/[\u0000-\u0009\u000b-\u001f]/g, ' ')).slice(0, max).join('');
      const b = new Uint8Array(chars.length * 2 + 2), v = new DataView(b.buffer);
      for (let i = 0; i < chars.length; i++) v.setUint16(i * 2, chars.charCodeAt(i), true);
      return b;
    };
    const texts = new Uint8Array(2 * NAMES * cards.length);
    const textsAt = add(texts, 16);        // first of all, so that a u16 can hold a 16th of the place: the cards each one names, filled in below
    const PAGE = 8 * TILES, atlases = Array.from({ length: Math.floor(Math.max(...cards.map((c) => c.slot)) / PAGE) + 1 }, () => new Uint8ClampedArray(512 * 256 * 4));
    for (const c of cards) for (let y = 0; y < TILE_H; y++) {
      const at = c.slot % PAGE;
      atlases[Math.floor(c.slot / PAGE)].set(c.small.subarray(y * TILE_W * 4, (y + 1) * TILE_W * 4), (((at / TILES | 0) * TILE_H + y) * 512 + at % TILES * TILE_W) * 4);
    }
    const slots = new Map(cards.map((c) => [c.card.id, placeOf(c)])), ids = new Set(slots.keys());
    const archetypes = archetypesOf(cards, ids);
    const names = archetypes.map((a) => (TFWriter.ARCHETYPES.includes(a) ? add(new TextEncoder().encode(a + '\0'), 1) : 0));
    const nameOf = new Map(cards.map((c) => [c.card.id, c.card.name])), named = (t) => t.replace(/"([^"]+)"/g, (all, id) => (nameOf.has(id) ? `"${nameOf.get(id)}"` : all));
    // in Lua the questions have the names between \" \", and nothing else has
    const withNames = (p) => ({ ...p, script: new TextEncoder().encode(new TextDecoder().decode(p.script).replace(/\\"([^"\\\n]+)\\"/g, (all, id) => (nameOf.has(id) ? `\\"${nameOf.get(id).replace(/["\\\n]/g, ' ')}\\"` : all))) });
    const [atlasAt] = atlases.map((atlas) => add(gim(0, 16, 512, 256, rgb565(atlas, 512, 256)), 16));
    for (const c of cards) {
      const found = effects(c.card, c.like);
      records.push([c, add(text(c.card.name, NAME_MAX), 2), add(text(c.card.description, TEXT_MAX), 2),
        add(gim(8, 4, 128, 64, dxt1(cutUp(c.picture, c.strip), 128, 64)), 16), add(dxt1(c.medium, 64, 64), 16),
        found.programs.map((p) => add(p.script ? scriptBlock(withNames(p), c.card.head, slots, archetypes) : encode(p, found.rules, slots, archetypes, (t) => add(text(named(t), 120), 2), sets), 4)), found]);
    }
    const out = new Uint8Array(at), v = new DataView(out.buffer), stat = (n) => (n < 0 ? 0x1FF : n / 10);
    out.set(new TextEncoder().encode('TFGC'));
    v.setUint32(4, some ? VERSION_SETS : VERSION, true); v.setUint32(8, cards.length, true); v.setUint32(12, atlasAt, true);
    if (some) {
      sets.masks.forEach((m, k) => v.setUint32(first + 4 * k, m, true));
      sets.lists.forEach((l, k) => l.forEach((n, i) => v.setUint16(first + 4 * MASKS + 2 * (LIST_CARDS * k + i), n, true)));
    }
    records.forEach(([c, name, description, picture, medium, programs, found], i) => {
      const o = 16 + RECORD * i;
      const monster = c.card.head[0] === 1;              // a Spell or Trap has the codes the game gives them
      out.set(monster ? [0, c.card.head[4], c.card.head[2], c.card.head[3]] : [0, 0, c.card.head[0] + 20, c.card.head[0] + 6], o);
      if (monster) { v.setUint16(o + 4, stat(c.card.atk), true); v.setUint16(o + 6, stat(c.card.def), true); }
      putSummoning(out, o, c.card, slots, archetypes, sets);
      const belongs = (list) => list.reduce((bits, a, bit) => (bits | (((c.card.archetypes || []).includes(a) || (a === 'toon' && c.card.ability === 'toon')) ? 1 << bit : 0)) >>> 0, 0);
      v.setUint32(o + 104, belongs(archetypes), true);
      out[o + 108] = c.card.token ? 0 : 3 - (c.card.copies ?? 3);
      out[o + 109] = c.card.head[0] === 1 && !c.card.token && !(c.card.head[5] & 6) ? ({ toon: 1, spirit: 2, union: 3, gemini: 4 }[c.card.ability] || 0) : 0;
      const others = (c.card.names || []).slice(0, NAMES);
      v.setUint16(o + 110, others.length, true); v.setUint16(o + 126, others.length ? (textsAt >> 4) + NAMES / 8 * i : 0, true);
      others.forEach((m, k) => new DataView(texts.buffer).setUint16(2 * (NAMES * i + k), slots.has(m) ? slots.get(m) + 1 : Number(m) || 0, true));
      v.setUint32(o + 112, belongs(TFWriter.FAMILIES), true);
      v.setUint32(o + 116, found.rules, true);
      if (!c.card.token) { v.setUint32(o + 128, Number(c.card.password || 0), true); v.setUint32(o + 132, c.card.obtain === 'found' ? 1 : 0, true); }
      out[o + 133] = c.card.counters_max || 0;
      v.setUint16(o + 134, c.slot, true);
      v.setUint16(o + 168, c.card.replaces || 0, true); out[o + 170] = c.card.replaces && keepsEffect(c.card) ? 1 : 0;
      out[o + 171] = c.card.head[0] === 1 && !c.card.token ? Object.keys(FRAME_COLORS).indexOf(c.card.frame) + 1 : 0;
      out[o + 63] = (TFWriter.RARITIES[c.card.rarity] || TFWriter.RARITIES.common).raw;
      [name, description, picture, medium].forEach((n, k) => v.setUint32(o + 8 + 4 * k, n, true));
      const effectAt = (k) => o + (k < 4 ? 24 : 104) + 8 * k;
      programs.forEach((n, k) => v.setUint32(effectAt(k), n, true));
      if (found.like) v.setUint32(effectAt(programs.length) + 4, found.like, true);
      TFWriter.GENRES.forEach((g, bit) => {                // the filters of the deck editor, three words of 16 bits
        if ((c.card.filters || []).includes(g.key)) v.setUint16(o + 120 + 2 * (bit + 1 >> 4), v.getUint16(o + 120 + 2 * (bit + 1 >> 4), true) | 1 << (bit + 1 & 15), true);
      });
    });
    names.forEach((n, k) => v.setUint32(first - 4 * (ARCHETYPES - k), n, true));
    let pos = start;
    for (const p of parts) { out.set(p, pos); pos += p.length; }
    return out;
  }

  // ---- booster packs, sold in the game's shop. The file: docs/features/F434/FEATURE.md, 5.3; platform/pc/packs.c reads it
  const PACKS = 48, PACK_CARDS = 10, PACK_LIST = 1000, PACK_RARITIES = ['common', 'rare', 'super-rare', 'ultra-rare', 'ultimate-rare', 'secret-rare', 'ghost-rare'], PACK_RECORD = 44;
  /* packs: tables of pack.toml (card_patch.js), in the order of the shop. cards: [{ slot, card }], those that are in the game.
     -> { packs: those that can be sold, with their cards by rarity as numbers of the file, out: [[name, why]], notes: [[name, text]] } */
  /* clips.bin for platform/pc/clip.c: "TFCS", version, number of videos, 0, then 16 bytes for each (slot, moment, number of the effect, offset, size, 0)
     and the videos. cards: [{ slot, card, clips: { summon: bytes, "effect-a": bytes ... } }]. Returns { parts, out: [[card, what is left out]] }. */
  const CLIP_MOMENTS = ['summon', 'attack', 'activate', 'field'], CLIPS_MAX = 128 * 1024 * 1024;
  function buildClips(cards, most = CLIPS_MAX, people = []) {
    const list = [], out = [];
    let size = 16;
    for (const { slot, card, clips } of [...cards].sort((a, b) => a.slot - b.slot)) {
      if (!clips) continue;
      const files = effects(card).files;
      for (const name of Object.keys(clips).sort()) {
        const effect = files.indexOf(name + '.lua'), moment = CLIP_MOMENTS.indexOf(name), bytes = clips[name], room = 16 + (bytes.length + 15 & ~15);
        if (moment < 0 && effect < 0) { out.push([card.name, `${name}.clip is not shown: nobody activates this effect, or it does not work in the game yet`]); continue; }
        if (size + room > most) { out.push([card.name, `no room for ${name}.clip: the videos of all cards can have ${most >> 20} MB together`]); continue; }
        size += room;
        list.push({ slot, moment: moment < 0 ? 4 : moment, effect: Math.max(0, effect), bytes });
      }
    }
    for (const { number, character, scenes } of people) for (const name of Object.keys(scenes || {}).sort()) {        // in the scenes of a duel in place of him
      const bytes = scenes[name], room = 16 + (bytes.length + 15 & ~15);
      if (size + room > most) { out.push([character.name, `no room for his video "${name}": all videos can have ${most >> 20} MB together`]); continue; }
      size += room;
      list.push({ slot: 0x8000 + number, moment: TFPatch.SCENES.indexOf(name), effect: 0, bytes });
    }
    if (!list.length) return { parts: [], out };
    const head = new Uint8Array(16 + 16 * list.length), v = new DataView(head.buffer), parts = [head];
    head.set([0x54, 0x46, 0x43, 0x53]);                  // TFCS
    v.setUint32(4, 1, true); v.setUint32(8, list.length, true);
    let at = head.length;
    list.forEach((c, i) => {
      const o = 16 + 16 * i;
      v.setUint16(o, c.slot, true); head[o + 2] = c.moment; head[o + 3] = c.effect;
      v.setUint32(o + 4, at, true); v.setUint32(o + 8, c.bytes.length, true);
      parts.push(c.bytes, new Uint8Array(-c.bytes.length & 15));
      at += c.bytes.length + (-c.bytes.length & 15);
    });
    return { parts, out };
  }

  function shopPacks(packs, cards) {
    const good = [], out = [], notes = [], known = new Map(packs.map((p) => [p.id, p])), own = new Map(packs.map((p) => [p.id, []]));
    for (const { slot, card } of [...cards].sort((a, b) => a.slot - b.slot)) {
      for (const d of card.distribution || []) {
        const p = known.get(d.pack), offered = p && (d.rarity === 'common' || p.rarity.some((r) => r.name === d.rarity));
        if (!p) notes.push([card.name, `the pack ${d.pack} is not among the installed packs`]);
        else if (!offered) notes.push([card.name, `the pack ${p.name} has no odds for ${d.rarity} cards, so the card is not in it`]);
        else if (card.token) notes.push([card.name, `a Token cannot be in the pack ${p.name}`]);
        else if (!own.get(p.id).some((x) => x[0] === (0x8000 | slot) && x[1] === d.rarity)) own.get(p.id).push([0x8000 | slot, d.rarity]);
      }
    }
    for (const p of packs) {
      const all = [...own.get(p.id), ...(p.game_card || []).map((c) => [c.number, c.rarity])], list = PACK_RARITIES.map((r) => all.filter((c) => c[1] === r).map((c) => c[0]));
      const odds = PACK_RARITIES.map((r) => (p.rarity.find((x) => x.name === r) || { weight: 0 }).weight), n = list.flat().length, different = new Set(list.flat()).size, empty = PACK_RARITIES.find((r, i) => odds[i] && !list[i].length);
      const why = p.price > 65535 ? 'the price can be at most 65535'
        : p.slots > PACK_CARDS ? `a pack of the game has at most ${PACK_CARDS} cards` : n > PACK_LIST ? `more than ${PACK_LIST} cards` : empty ? `it has odds for ${empty} cards, but no such card`
          : different < p.slots ? `it needs at least ${p.slots} different cards and has ${different}` : p.slots > 1 && !list[0].length && !p.replaces ? 'it needs a common card' : !p.replaces && good.filter((x) => !x.replaces).length === PACKS ? `the shop has room for ${PACKS}` : null;
      if (why) { out.push([p.name, why]); continue; }
      const top = Math.max(...odds);                       // the file has room for odds up to 255
      good.push({ ...p, list, odds: top > 255 ? odds.map((w) => (w ? Math.max(1, Math.round(w * 255 / top)) : 0)) : odds });
    }
    return { packs: good, out, notes };
  }
  const PACK_PICTURES = [['box', 128, 64], ['side', 32, 64], ['front', 128, 256], ['icon', 32, 64]];
  /* What the shop shows of a pack, from one upright picture (twice as high as wide; of another shape its middle), each as a canvas: the pack, the
     lower half of it on the front of the box, a strip of it on the side, small for the shelf. */
  function packCanvases(image, larger = 1) {
    const h = Math.min(image.height, image.width * 2), w = h / 2, x = (image.width - w) / 2, y = (image.height - h) / 2;
    const make = (cw, ch, paint) => { const c = Object.assign(document.createElement('canvas'), { width: cw, height: ch }), g = c.getContext('2d'); g.imageSmoothingQuality = 'high'; paint(g); return c; };
    const part = (g, px, py, pw, ph, ...to) => g.drawImage(image, x + px * w, y + py * h, pw * w, ph * h, ...to);       // in parts of the picture
    const white = (g, ...r) => { g.fillStyle = '#f4f4f4'; g.fillRect(...r); };
    const front = (g, fw, fh) => {
      part(g, 0, 0, 1, 1, 0, 0, fw, fh);
      const light = g.createLinearGradient(0, 0, fw, 0);
      [[0, 0.32], [0.05, 0], [0.12, 0.18], [0.2, 0], [0.85, 0], [0.95, 0.12], [1, 0.3]].forEach(([at, a]) => light.addColorStop(at, `rgba(255,255,255,${a})`));
      g.fillStyle = light; g.fillRect(0, 0, fw, fh);
      for (const [top, high] of [[0, 0.055], [0.965, 0.035]]) for (let i = 0; i < high * fh; i += 2) { g.fillStyle = 'rgba(0,0,0,0.22)'; g.fillRect(0, Math.round(top * fh) + i, fw, 1); }       // the seams
    };
    const pack = make(128 * larger, 256 * larger, (g) => front(g, 128 * larger, 256 * larger));
    return {
      box: make(128, 64, (g) => { white(g, 0, 0, 128, 64); part(g, 0, 0.6, 1, 0.25 * 60 / 64, 4, 0, 120, 60); }),
      side: make(32, 64, (g) => { white(g, 0, 0, 32, 64); part(g, 0.4, 0.6, 0.2, 0.24, 4, 0, 24, 60); }),
      front: pack,
      icon: make(32, 64, (g) => { g.drawImage(pack, 0, 0, 20, 40); }),
    };
  }
  async function packPictures(art) {
    let image;
    try { image = await createImageBitmap(new Blob([art.bytes], { type: art.type })); } catch (e) { return null; }
    const all = packCanvases(image);
    return Object.fromEntries(PACK_PICTURES.map(([name, w, h]) => [name, all[name].getContext('2d').getImageData(0, 0, w, h).data]));
  }
  function buildPacks(packs) {
    if (!packs.length) return new Uint8Array(0);
    const blocks = [], places = [];
    let at = 12 + PACK_RECORD * packs.length;
    const words = (list) => { blocks.push(list); const o = at; at += 2 * list.length; return o; };
    const text = (s, max) => words(String(s || '').replace(/[\u0000-\u001f]/g, ' ').slice(0, max).split('').map((c) => c.charCodeAt(0)).concat(0));
    for (const p of packs) places.push([text(p.name, 40), text(p.message, 120), words(p.list.flat())]);
    for (const [i, p] of packs.entries()) {              // after all texts: { box, side, front, icon }, RGBA, from packPictures
      if (!p.pictures) continue;
      at = at + 15 & ~15;
      places[i].push(at);
      at += PACK_PICTURES.reduce((n, [, w, h]) => n + 0x80 + w * h * 2, 0);
    }
    const out = new Uint8Array(at), v = new DataView(out.buffer);
    out.set(new TextEncoder().encode('TFPK'));
    v.setUint32(4, 2, true); v.setUint32(8, packs.length, true);
    packs.forEach((p, i) => {
      const o = 12 + PACK_RECORD * i;
      places[i].forEach((x, k) => v.setUint32(o + 4 * k, x, true));
      v.setUint16(o + 16, p.price, true); out[o + 18] = p.slots; out[o + 19] = (p.look || 1) - 1; out[o + 41] = p.replaces || 0;
      p.list.forEach((l, k) => v.setUint16(o + 20 + 2 * k, l.length, true));
      p.odds.forEach((w, k) => { out[o + 34 + k] = w; });
    });
    let pos = 12 + PACK_RECORD * packs.length;
    for (const b of blocks) for (const w of b) { v.setUint16(pos, w, true); pos += 2; }
    packs.forEach((p, i) => {
      if (!p.pictures) return;
      let to = places[i][3];
      for (const [name, w, h] of PACK_PICTURES) { const g = gim(0, 16, w, h, rgb565(p.pictures[name], w, h)); out.set(g, to); to += g.length; }
    });
    return out;
  }

  // ---- drawing (needs a canvas): a plain card of our own, no image of the game
  function canvas(w, h, draw) {
    const c = Object.assign(document.createElement('canvas'), { width: w, height: h }), g = c.getContext('2d', { willReadFrequently: true });
    draw(g);
    return g.getImageData(0, 0, w, h).data;
  }
  function picture(g, image, x, y, w, h) {               // the middle square of the image
    if (!image) { g.fillStyle = '#6d6a78'; g.fillRect(x, y, w, h); return; }
    const s = Math.min(image.width, image.height);
    g.imageSmoothingQuality = 'high';
    g.drawImage(image, (image.width - s) / 2, (image.height - s) / 2, s, s, x, y, w, h);
  }
  // for each kind of card the color behind the name on the game's own large card
  const FRAMES = { normal: 0xc99e3e, effect: 0xc97533, fusion: 0x9d5eba, token: 0x96979c, ritual: 0x4695ca, spell: 0x31a888, trap: 0xc5629c };
  const FRAME_COLORS = { red: 0xb64a34, blue: 0x3454be, yellow: 0xe2d63e };      // those an author can choose: include/host_cards.h, platform/pc/frames.c
  const toneOf = (c, kind) => (c.head[0] === 1 && !c.token && FRAME_COLORS[c.frame]) || FRAMES[kind];
  /* The colors of the game's own small pictures, from that color of the frame: the name bar, the edge, the sides beside the illustration, the
     box of the text. Measured on an Effect Monster of the game; the other kinds follow the same rule. */
  const mixed = (color, other, part) => '#' + [16, 8, 0].map((b) => Math.round((color >> b & 255) * (1 - part) + (other >> b & 255) * part).toString(16).padStart(2, '0')).join('');
  const shades = (c) => ({ frame: mixed(c, 0x804000, 0.12), bar: mixed(c, 0xffffff, 0.16), edge: mixed(c, 0x47464c, 0.7), side: mixed(c, 0x6c847a, 0.45), box: mixed(c, 0xbdb7a8, 0.65) });
  /* Those of its medium pictures (hand, field): the full color of the frame, and a blue gray around the card and the illustration. Measured on a Normal and
     an Effect Monster of the game in a duel. */
  const mediumShades = (c, kind) => ({ frame: mixed(c, 0xffffff, 0.02), bar: kind === 'normal' ? mixed(c, 0xffffff, 0.06) : mixed(c, 0xb8b0a8, 0.4), edge: '#4a4b64', line: '#4b4a5c', box: mixed(c, 0xbdb7a8, 0.65) });
  function frameOf(c) {
    if (c.head[0] !== 1) return c.head[0] === 2 ? 'spell' : 'trap';
    if (c.token) return 'token';
    return c.head[5] & 2 ? 'fusion' : c.head[5] & 4 ? 'ritual' : c.ability ? 'effect' : c.head[6] || c.scripts.some(([name]) => name.startsWith('summon-')) || effects(c).programs.length || effects(c).like || effects(c).rules ? 'effect' : 'normal';
  }
  const SERIF = '"Palatino Linotype", Palatino, "Book Antiqua", "Noto Serif", Georgia, serif';
  const SYMBOLS = { light: ['#e8c02c', '光'], dark: ['#7b3fa0', '闇'], water: ['#2f7fd0', '水'], fire: ['#d8392b', '炎'], earth: ['#8a6a3c', '地'], wind: ['#3a9b4a', '風'], divine: ['#c9a227', '神'], spell: ['#16907c', '魔'], trap: ['#b0307c', '罠'] };
  /* A whole card for the hand, the field and the lists, with everything a card of the game has in its frame: name, attribute, stars or kind,
     text, ATK and DEF. Units: the 108x154 of a card on the screen; drawn large and made small in halves, so that small letters stay gray lines. */
  function wholeCard(w, h, image, tone, c, kind) {
    const { frame, bar, edge, line: border, box } = mediumShades(tone, kind);
    const S = 4, monster = c.head[0] === 1;
    let from = Object.assign(document.createElement('canvas'), { width: 108 * S, height: 154 * S });
    const g = from.getContext('2d'), fill = (color, ...r) => { g.fillStyle = color; g.fillRect(...r); };
    const write = (font, text, x, y, width, align = 'left') => { g.font = `${font} ${SERIF}`; g.textAlign = align; g.fillText(text, x, y, width); };
    g.scale(S, S);
    fill(edge, 0, 0, 108, 154); fill(frame, 3, 3, 102, 148); fill(bar, 8, 8, 92, 14);
    fill(border, 13, 32, 82, 82); picture(g, image, 15, 34, 78, 78);
    fill(border, 8, 117.5, 92, 30); fill(box, 9, 118.5, 90, 28);

    const ink = TFWriter.nameInk({ type: monster ? 'monster' : 'spell' }), name = Array.from(c.name).slice(0, NAME_MAX).join('');
    g.font = `bold 11px ${SERIF}`;
    g.fillStyle = ink.fill; write('bold 11px', name, 10, 18.8, 74);
    const [color, sign] = SYMBOLS[monster ? TFCompile.tables.ATTRIBUTE[c.head[3]] : kind] || ['#777', ''];
    g.beginPath(); g.arc(93, 15, 7, 0, 7); g.fillStyle = '#fff'; g.fill();
    g.beginPath(); g.arc(93, 15, 6.2, 0, 7); g.fillStyle = color; g.fill();
    g.fillStyle = '#fff'; write('bold 8.5px', sign, 93, 18.1, 12, 'center');

    if (monster) {
      const n = Math.min(12, c.head[4]), step = n > 11 ? 7.4 : 8;
      for (let i = 0; i < n; i++) {
        const x = 93 - i * step, points = Array.from({ length: 10 }, (_, k) => [x + Math.sin(k * Math.PI / 5) * (k % 2 ? 1.5 : 3), 27.2 - Math.cos(k * Math.PI / 5) * (k % 2 ? 1.5 : 3)]);
        g.beginPath(); g.arc(x, 27, 3.8, 0, 7); g.fillStyle = '#c8281c'; g.fill();
        g.beginPath(); points.forEach((p) => g.lineTo(...p)); g.closePath(); g.fillStyle = '#ffd83a'; g.fill();
      }
    } else { g.fillStyle = '#111'; write('bold 7.5px', kind === 'spell' ? '[Spell Card]' : '[Trap Card]', 97, 29.5, 86, 'right'); }

    g.fillStyle = '#111';
    let y = 124.5, line = '';
    const last = monster ? 135.3 : 145, words = String(c.description || '').split(/\s+/).filter(Boolean);
    if (monster) {
      const race = String(TFCompile.tables.RACE[c.head[2]] || '').replace(/(^|-)[a-z]/g, (x) => x.toUpperCase());
      write('bold 5.6px', `[${race}${kind === 'normal' ? '' : '/' + kind[0].toUpperCase() + kind.slice(1)}]`, 11, y, 86); y += 5.4;
    }
    g.font = `5px ${SERIF}`;
    for (const word of words.concat(null)) {
      const longer = line && word ? line + ' ' + word : word || '';
      if (word && g.measureText(longer).width <= 86) { line = longer; continue; }
      if (y <= last) write('5px', line, 11, y, 86);
      y += 5.2; line = word || '';
    }
    if (monster) {
      const stat = (v) => (v < 0 ? '?' : v);
      fill('#5c4426', 11, 137, 86, 0.6);
      g.fillStyle = '#111'; write('bold 8.6px', `ATK/${stat(c.atk)} DEF/${stat(c.def)}`, 97, 145, 86, 'right');
    }
    return smaller(from, w, h);
  }
  /* In halves, so that small letters stay gray lines. */
  function smaller(from, w, h) {
    while (from.width > 2 * w && from.height > 2 * h) {
      const half = Object.assign(document.createElement('canvas'), { width: Math.ceil(from.width / 2), height: Math.ceil(from.height / 2) }), to = half.getContext('2d');
      to.imageSmoothingQuality = 'high'; to.drawImage(from, 0, 0, half.width, half.height);
      from = half;
    }
    return canvas(w, h, (to) => { to.imageSmoothingQuality = 'high'; to.drawImage(from, 0, 0, w, h); });
  }
  /* The one of the lists, 22x30: as the game's own, which is not the card made small. The illustration is larger, the name bar lower, and of the
     letters only a shade is left. The same units. */
  function smallCard(w, h, image, tone, c, kind) {
    const S = 4, from = Object.assign(document.createElement('canvas'), { width: 108 * S, height: 154 * S }), g = from.getContext('2d'), monster = c.head[0] === 1;
    const { frame, bar, edge, side, box } = shades(tone), fill = (color, ...r) => { g.fillStyle = color; g.fillRect(...r); };
    g.scale(S, S);
    fill(edge, 0, 0, 108, 154); fill(frame, 5, 5, 98, 144); fill(bar, 5, 5, 98, 13);
    fill(side, 5, 25, 98, 93); fill(edge, 9, 117, 90, 5);
    if (image) {
      const s = Math.min(image.width, image.height);
      g.imageSmoothingQuality = 'high';
      g.drawImage(image, (image.width - s) / 2, (image.height - s) / 2, s, s, 9, 25, 90, 92);
    } else fill('#6d6a78', 9, 25, 90, 92);
    fill(box, 5, 122, 98, 20);
    const ink = TFWriter.nameInk({ type: monster ? 'monster' : 'spell' });
    g.globalAlpha = 0.4; g.fillStyle = ink.fill; g.font = `bold 10px ${SERIF}`; g.fillText(Array.from(c.name).slice(0, NAME_MAX).join(''), 9, 15, 74); g.globalAlpha = 1;
    const [color] = SYMBOLS[monster ? TFCompile.tables.ATTRIBUTE[c.head[3]] : kind] || ['#777'];
    g.beginPath(); g.arc(94, 11.5, 5.5, 0, 7); g.fillStyle = '#fff'; g.fill();
    g.beginPath(); g.arc(94, 11.5, 4, 0, 7); g.fillStyle = color; g.fill();
    if (monster) for (let i = 0; i < Math.min(12, c.head[4]); i++) { g.beginPath(); g.arc(95 - i * 7.4, 21.5, 3.3, 0, 7); g.fillStyle = '#ffd23a'; g.fill(); }
    if (monster) { g.fillStyle = 'rgba(30,30,30,0.55)'; g.font = `bold 8px ${SERIF}`; g.textAlign = 'right'; g.fillText(`ATK/${c.atk < 0 ? '?' : c.atk} DEF/${c.def < 0 ? '?' : c.def}`, 98, 141, 60); }
    return smaller(from, w, h);
  }
  /* The name on the large card. A pixel of this texture is there or not, nothing between: the soft edges of the letters are mixed with the
     color behind them, instead of turning into black steps. */
  function nameStrip(name, behind, ink) {
    const data = canvas(96, 12, (g) => {
      g.font = '600 11px "Palatino Linotype", Palatino, "Book Antiqua", "Noto Serif", Georgia, serif';
      if ('fontVariantCaps' in g) g.fontVariantCaps = 'small-caps';
      g.textBaseline = 'alphabetic';
      g.fillStyle = ink.fill; g.fillText(name, 1.5, 9.6, 76);
    });
    return softEdges(data, behind);
  }
  function softEdges(data, behind) {
    for (let i = 0; i < data.length; i += 4) {
      const a = data[i + 3];
      for (let k = 0; k < 3; k++) data[i + k] = a < 40 ? 0 : (data[i + k] * a + (behind >> 16 - 8 * k & 255) * (255 - a)) / 255;
      data[i + 3] = a < 40 ? 0 : 255;
    }
    return data;
  }
  async function draw(card, art, like) {
    const kind = like && card.head[0] === 1 && frameOf(card) === 'normal' ? 'effect' : frameOf(card), frame = toneOf(card, kind);
    let image = null;
    if (art) try { image = await createImageBitmap(new Blob([art.bytes], { type: art.type })); } catch (e) { image = null; }
    return {
      picture: canvas(78, 78, (g) => picture(g, image, 0, 0, 78, 78)),
      strip: nameStrip(Array.from(card.name).slice(0, NAME_MAX).join(''), frame, TFWriter.nameInk({ type: card.head[0] === 1 ? 'monster' : 'spell' })),
      medium: wholeCard(64, 64, image, frame, card, kind), small: smallCard(TILE_W, TILE_H, image, frame, card, kind),
    };
  }

  // ---- installed patches: state.json { order, disabled, slots: { card id: slot }, packs: { in: [name], out: [[name, why]] } }, one file per patch, and the results
  // cards.bin and packs.bin
  const dir = async () => (await navigator.storage.getDirectory()).getDirectoryHandle('tagforce-cards', { create: true });
  const read = async (name) => (await (await dir()).getFileHandle(name)).getFile();
  async function write(name, data) {
    const w = await (await (await dir()).getFileHandle(name, { create: true })).createWritable();
    await w.write(data); await w.close();
  }
  async function state() {
    let text;
    try { text = await (await read('state.json')).text(); } catch (e) { return { order: [], disabled: [], slots: {} }; }
    return JSON.parse(text);                             // a damaged list is an error: guessing the slots again would mix up the decks
  }
  const fileOf = (name) => 'patch-' + encodeURIComponent(name) + '.zip';
  async function open(name) { return TFPatch.open(await TFPatch.unzip(new Uint8Array(await (await read(fileOf(name))).arrayBuffer()))); }

  /* The cards of the patches that are on; for equal ids the patch installed last wins. packs gets their booster packs in the same way. */
  async function cards(s, packs = new Map(), decks = new Map(), people = new Map(), events = new Map(), banlists = new Map(), styles = new Map()) {
    const byId = new Map();
    for (const name of s.order) {
      if (s.disabled.includes(name)) continue;
      const p = await open(name);
      p.catalog.cards.forEach((c) => byId.set(c.id, { card: c, art: p.art[c.id], like: (p.like || {})[c.id] || 0, clips: (p.clips || {})[c.id] }));
      (p.packs || []).forEach((x) => packs.set(x.id, x));
      (p.decks || []).forEach((x) => decks.set(x.id, x));
      (p.events || []).forEach((x) => events.set(x.id, x));
      (p.styles || []).forEach((x) => styles.set(x.id, { ...x, art: (p.outfits || {})[x.id] }));
      (p.banlists || []).forEach((x) => { banlists.delete(x.id); banlists.set(x.id, x); });
      (p.characters || []).forEach((x) => people.set(x.id, { character: x, art: p.faces[x.id], figure: (p.figures || {})[x.id], looks: (p.looks || {})[x.id], scenes: (p.scenes || {})[x.id] }));
    }
    const monsters = new Set([...byId.values()].filter((c) => c.card.head[0] === 1).map((c) => c.card.id));
    byId.forEach((c) => { c.why = refusal(c.card, monsters); });
    const edits = new Map();                             // two that edit the same card of the game: the one installed last
    byId.forEach((c) => { const n = !c.why && c.card.replaces, old = n && edits.get(n); if (old) old.why = `${c.card.name} edits the same card of the game`; if (n) edits.set(n, c); });
    return byId;
  }
  /* Gives a slot to every card that has none; returns the ids that found no room. */
  function giveSlots(slots, ids) {
    const used = new Set(Object.values(slots)), left = [];
    let next = 0;
    for (const id of [...ids].sort()) {
      if (id in slots) continue;
      while (used.has(next)) next++;
      if (next >= SLOTS) { left.push(id); continue; }
      slots[id] = next; used.add(next);
    }
    return left;
  }
  /* ---- the numbers a save remembers: which place each card, character, event and deck has. Each browser gives them in its own order, so they go with a copy of the saves. */
  async function copyNumbers() {
    const s = await state(), r = typeof TFRecipes === 'undefined' ? { list: [] } : await TFRecipes.state();
    return { v: 1, cards: s.slots || {}, characters: s.people || {}, events: s.events || {}, decks: TFRecipes.numbers(r) };
  }
  /* What a file says, or an error: ids with numbers that are allowed, none of them twice. */
  function readNumbers(text) {
    const m = JSON.parse(text), out = {};
    if (!m || m.v !== 1) throw new Error('its numbers of the cards are of another version');
    const good = { cards: (n) => n < SLOTS, characters: (n) => TFCharacters.NUMBERS.includes(n), events: (n) => n < TFEvents.MOST, decks: (n) => n >= TFRecipes.FIRST && n < TFRecipes.END };
    for (const [k, fits] of Object.entries(good)) {
      const list = Object.entries(m[k] || {});
      if (list.some(([id, n]) => typeof id !== 'string' || id.length > 200 || id === '__proto__' || !Number.isInteger(n) || n < 0 || !fits(n)) || new Set(list.map(([, n]) => n)).size !== list.length) throw new Error('its numbers of the cards are damaged');
      out[k] = Object.fromEntries(list);
    }
    return out;
  }
  /* Theirs count; what only this browser knows keeps its number when it is free, else rebuild gives another. */
  function mergeNumbers(mine, theirs) {
    const used = new Set(Object.values(theirs));
    return { ...Object.fromEntries(Object.entries(mine || {}).filter(([id, n]) => !(id in theirs) && !used.has(n))), ...theirs };
  }
  async function useNumbers(text) {
    const theirs = readNumbers(text), s = await state(), before = JSON.stringify([s.slots, s.people, s.events]);
    s.slots = mergeNumbers(s.slots, theirs.cards); s.people = mergeNumbers(s.people, theirs.characters); s.events = mergeNumbers(s.events, theirs.events);
    const r = await TFRecipes.state();
    TFRecipes.adopt(r, theirs.decks);
    await TFRecipes.save(r);
    await rebuild(s);
    return { changed: before !== JSON.stringify([s.slots, s.people, s.events]), missing: Object.keys(theirs.cards).length > 0 && !s.order.length };
  }
  const hash = async (data) => Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256', data)), (b) => b.toString(16).padStart(2, '0')).join('').slice(0, 24);
  /* What two players must have alike, said without the pictures: each computer draws those a little differently. Kept for the file it belongs to, because the game plays with that of its start. */
  async function sumOf(list, bytes) {
    const text = new TextEncoder(), cards = list.map((c) => [c.card.id, c]).sort(([a], [b]) => (a < b ? -1 : 1));
    const each = await Promise.all(cards.map(async ([id, c]) => [id, c.card.name, (await hash(text.encode(JSON.stringify([c.card, c.like || 0])))).slice(0, 8)]));       // for the words when they differ
    return { file: await hash(bytes), list: each, cards: cards.length ? await hash(text.encode(JSON.stringify(cards.map(([, c]) => [c.card, c.like || 0])))) : '', numbers: cards.length ? await hash(text.encode(JSON.stringify(cards.map(([id, c]) => [id, c.slot])))) : '' };
  }
  /* bytes: the cards.bin of the running game -> { cards, numbers, list } */
  async function sameAs(bytes) {
    const file = await hash(bytes), found = ((await state()).sums || []).find((x) => x.file === file);
    if (!found || !found.list) throw new Error('they were changed after the game started');
    return { cards: found.cards, numbers: found.numbers, list: found.list };
  }

  async function rebuild(s, step = () => {}) {
    const packs = new Map(), decks = new Map(), people = new Map(), events = new Map(), banned = new Map(), styles = new Map(), all = await cards(s, packs, decks, people, events, banned, styles), ready = [...all].filter(([, c]) => !c.why), full = giveSlots(s.slots, ready.map(([id]) => id)), list = [];
    let done = 0;
    for (const [id, c] of ready) {
      step(done++, ready.length + 3, `Preparing card ${done} of ${ready.length}`);
      if (id in s.slots) list.push({ slot: s.slots[id], card: c.card, like: c.like, clips: c.clips, ...await draw(c.card, c.art, c.like) });
    }
    step(ready.length, ready.length + 3, 'Packs, characters and videos');
    s.count = list.length;
    ownNames = new Map(list.map((x) => [x.card.id, x.card.name]));
    const bytes = build(list.sort((a, b) => a.slot - b.slot)), sum = await sumOf(list, bytes), shop = shopPacks([...packs.values()], list);
    for (const p of shop.packs) if (p.picture) p.pictures = await packPictures(p.picture);
    s.packs = { in: shop.packs.map((p) => p.name), out: shop.out };
    s.drawn = DRAWN;
    s.sums = [sum, ...(s.sums || []).filter((x) => x.file !== sum.file)].slice(0, 4);
    const numbers = s.people = s.people || {}, own = [...people.keys()].filter((id) => !people.get(id).character.changes), noRoom = typeof TFCharacters === 'undefined' ? [...people.keys()] : TFCharacters.giveNumbers(numbers, own);
    const changes = new Map([...people].filter(([id, x]) => x.character.changes && !noRoom.includes(id)).map(([, x]) => [x.character.like, { number: x.character.like, ...x }]));        // two changes to the same one: the last holds
    const met = [...own.filter((id) => !noRoom.includes(id)).map((id) => ({ number: numbers[id], ...people.get(id) })), ...[...changes.values()].slice(0, 38)];
    for (const x of met) x.pixels = x.art ? await TFCharacters.picture(x.art) : null;
    for (const x of met) x.large = x.figure && TFCharacters.big(x.character) ? await TFCharacters.picture(x.figure, true) : null;
    s.characters = met.map((x) => x.character.name + (x.character.changes ? ' (changed)' : ''));
    const films = buildClips(s.noClips ? [] : list, CLIPS_MAX, s.noClips ? [] : met);
    s.clips = { cards: list.filter((c) => c.clips).length + met.filter((x) => x.scenes).length, out: films.out };
    await write('state.json', JSON.stringify(s));        // first the slots: a file must never use one that is not remembered
    step(ready.length + 1, ready.length + 3, 'Writing the files of the game');
    await write('cards.bin', bytes);
    await write('packs.bin', buildPacks(shop.packs));
    await write('clips.bin', new Blob(films.parts));
    if (typeof TFStyles !== 'undefined') {               // the outfits of the author; what characters say and events can look at them
      const outfits = [...styles.keys()].filter((id) => !id.startsWith('game.')), without = TFStyles.giveNumbers(s.outfits = s.outfits || {}, outfits);
      TFStyles.know(outfits.filter((id) => !without.includes(id)).map((id) => ({ id, number: s.outfits[id], name: styles.get(id).name, kind: styles.get(id).kind })));
      s.outfitNames = outfits.map((id) => styles.get(id).name);
      s.looks = { out: without.map((id) => [styles.get(id).name, 'there is room for no more outfits']) };
      if (typeof TFLooks !== 'undefined') {
        const looks = await TFLooks.build(met.map((x) => ({ number: x.number, name: x.character.name, portrait: x.art, figure: TFCharacters.big(x.character) ? x.figure : null, ...(x.looks || {}), ...(TFCharacters.big(x.character) ? {} : { faces: {} }) })), TFStyles.all().filter((x) => x.drawn).map((x) => ({ number: x.number, name: x.name, kind: x.kind, sheet: styles.get(x.id).art })));
        s.looks.out.push(...looks.out);
        await write('looks.bin', looks.bytes);
      }
    }
    if (typeof TFEvents !== 'undefined') for (const x of met) { const way = TFEvents.ofCharacter(x.character); if (way) events.set(way.id, way); }      // how he becomes a partner goes as an event of its own
    const given = s.events = s.events || {}, noPlace = typeof TFEvents === 'undefined' ? [...events.keys()] : TFEvents.giveNumbers(given, [...events.keys()]);      // what characters say can depend on an event
    await write('characters.bin', met.length ? TFCharacters.build(met, gim, (id) => (events.has(id) && !noPlace.includes(id) ? given[id] : undefined)) : new Uint8Array(0));
    if (typeof TFBanlists !== 'undefined') {             // the lists of forbidden and limited cards: resolved here, so that choosing another one needs no patch
      const slots = Object.fromEntries(ready.map(([id]) => [id, s.slots[id]]).filter(([, n]) => n !== undefined));
      s.banlists = [];
      for (const x of banned.values()) {
        const { list, lost } = TFBanlists.ofPatch(x, slots), own = typeof x.cover === 'string' ? all.get(x.cover) : null;
        s.banlists.push({ ...list, lost: lost.length, ...(own ? { coverName: own.card.name, picture: await small(own.art) } : {}) });
      }
      await write('state.json', JSON.stringify(s));
      await write('banlists.bin', TFBanlists.build(TFBanlists.all(s.banlists), s.banlist || ''));
    }
    let played = { in: [], out: [] };
    if (typeof TFRecipes !== 'undefined') {              // the decks of the characters: ui/lib/recipes.js keeps them with those given by hand
      const r = await TFRecipes.state(), slots = Object.fromEntries(ready.map(([id]) => [id, s.slots[id]]).filter(([, n]) => n !== undefined));
      if (decks.size || r.list.length) {
        played = TFRecipes.sync(r, [...decks.values()].map((d) => TFRecipes.ofPatch(d, slots, (c) => c.id !== undefined && Boolean(all.get(c.id).card.head[5] & 2), Object.fromEntries([...met.map((x) => [x.character.id, x.number]), ...[...people].filter(([, x]) => x.character.changes).map(([id, x]) => [id, x.character.like])]))));
        await TFRecipes.save(r);
      }
    }
    let scenes = { in: [], out: [] };
    if (typeof TFEvents !== 'undefined') {               // the events, after the decks: a duel of one can be with a deck of the author
      const number = new Map([...met.map((x) => [x.character.id, x.number]), ...[...people].filter(([, x]) => x.character.changes).map(([id, x]) => [id, x.character.like])]);
      const recipes = typeof TFRecipes === 'undefined' ? [] : (await TFRecipes.state()).list.filter((r) => !r.off);
      const ask = { person: (who) => (typeof who === 'number' ? who : number.get(who) || 0), card: (c) => (c.number !== undefined ? c.number : c.id in s.slots && all.has(c.id) && !all.get(c.id).why ? 0x8000 + s.slots[c.id] : 0),
        event: (id) => (events.has(id) && !noPlace.includes(id) ? given[id] : undefined), style: typeof TFStyles === 'undefined' ? () => undefined : TFStyles.number };
      const music = typeof TFMusic === 'undefined' ? { bytes: new Uint8Array(0), number: () => undefined, out: [] } : await TFMusic.collect(events);
      await write('music.bin', music.bytes);
      ask.music = music.number;
      const pictures = typeof TFPictures === 'undefined' ? { bytes: new Uint8Array(0), number: () => undefined, out: [] } : await TFPictures.collect(events);
      await write('pictures.bin', pictures.bytes);
      ask.picture = pictures.number;
      scenes = TFEvents.build([...events].filter(([id]) => !noPlace.includes(id)).map(([id, event]) => ({ number: given[id], event })), { ...ask, deck: (d) => (typeof d === 'number' ? d : (recipes.find((r) => r.key === d) || {}).id || 0) });
      [...music.out, ...pictures.out, ...((s.looks || {}).out || [])].forEach((x) => scenes.out.push(x));
      noPlace.forEach((id) => scenes.out.push([events.get(id).name, `there is room for ${TFEvents.MOST} events`]));
      s.scenes = { in: scenes.in, out: scenes.out };
      await write('state.json', JSON.stringify(s));
      await write('events.bin', scenes.bytes);
      if (typeof TFStyles !== 'undefined') {             // without a change the game has the same list itself
        const worn = TFStyles.build(styles, ask);
        worn.out.forEach(([name, why]) => scenes.out.push([name, `stays locked: ${why}`]));
        await write('styles.bin', styles.size ? worn.bytes : new Uint8Array(0));
      }
    }
    const tokens = new Set([...all.values()].filter((c) => c.card.token).map((c) => c.card.id));
    return { scenes, shop, films, played, met, noRoom: noRoom.map((id) => people.get(id).character.name), count: list.length, full, tokens, monsters: new Set([...all.values()].filter((c) => c.card.head[0] === 1).map((c) => c.card.id)) };
  }
  /* The picture of a card as an address for the page, 96 points wide; '' without one. */
  async function small(art) {
    if (!art) return '';
    try {
      const image = await createImageBitmap(new Blob([art.bytes], { type: art.type })), c = Object.assign(document.createElement('canvas'), { width: 96, height: 96 });
      c.getContext('2d').drawImage(image, 0, 0, 96, 96);
      return c.toDataURL('image/jpeg', 0.85);
    } catch (e) { return ''; }
  }
  /* The banlists there are, and the id of the one chosen as the default: '' none, also when it is not there any more. */
  async function banlists() {
    const s = await state(), list = TFBanlists.all(s.banlists || []);
    return { list, chosen: list.some((l) => l.id === s.banlist) ? s.banlist : '' };
  }
  async function setBanlist(id) {
    const s = await state(), list = TFBanlists.all(s.banlists || []);
    if (id && !list.some((l) => l.id === id)) throw new Error('this banlist is not there');
    if (id) s.banlist = id; else delete s.banlist;
    await write('state.json', JSON.stringify(s));
    await write('banlists.bin', TFBanlists.build(list, id));
  }
  /* step(done, total, text): how far it is, for a window. */
  async function install(file, step = () => {}) {
    if (/\.tfcards$/i.test(file.name)) throw new Error('choose the .zip: a .tfcards file has no pictures');
    step(0, 100, 'Reading the patch');
    const bytes = new Uint8Array(await file.arrayBuffer()), p = TFPatch.open(await TFPatch.unzip(bytes));
    step(15, 100, 'Storing it in this browser');
    if (!p.catalog.cards.length && !p.packs.length && !(p.decks || []).length && !(p.characters || []).length && !(p.events || []).length && !(p.styles || []).length && !(p.banlists || []).length) throw new Error('no card in it can be read. ' + p.refused.map((r) => r.join(': ')).join('; '));
    const name = file.name.replace(/\.zip$/i, '').replace(/ \(\d+\)$/, ''), s = await state();
    await write(fileOf(name), bytes);
    s.order = s.order.filter((x) => x !== name).concat(name);
    s.disabled = s.disabled.filter((x) => x !== name);
    const r = await rebuild(s, (n, t, text) => step(20 + 80 * n / t, 100, text)), why = (c) => refusal(c, r.monsters), skipped = p.catalog.cards.filter(why).map((c) => [c.name, why(c)]);
    const silent = p.catalog.cards.filter((c) => !why(c)).flatMap((c) => [...effects(c, p.like[c.id]).problems, ...summoning(c, r.monsters).problems,
      ...effects(c).tokens.filter((id) => !r.tokens.has(id)).map((id) => `the Token ${id} is not among the installed cards`)].map((text) => [c.name, text]));
    const mine = new Set(p.packs.map((x) => x.name)), theirs = new Set((p.decks || []).map((x) => x.name.trim())), names = new Set(p.catalog.cards.map((c) => c.name)), known = new Set((p.characters || []).map((c) => c.id)), told = new Set((p.events || []).map((e) => e.name));
    return { name, styles: (p.styles || []).filter((x) => !x.id.startsWith('game.')).map((x) => x.name), banlists: (p.banlists || []).map((x) => x.name.trim()), added: p.catalog.cards.length - skipped.length, packs: r.shop.packs.filter((x) => mine.has(x.name)).map((x) => x.name), decks: r.played.in.filter((n) => theirs.has(n)), characters: r.met.filter((x) => known.has(x.character.id) && !x.character.changes).map((x) => x.character.name), changed: r.met.filter((x) => known.has(x.character.id) && x.character.changes).map((x) => x.character.like_name || x.character.name), events: r.scenes.in.filter((n) => told.has(n)), full: r.full,
      skipped: p.refused.concat(skipped, silent, (p.characters || []).filter((c) => r.noRoom.includes(c.name)).map((c) => [c.name, 'there is room for 26 characters: remove one first']), r.shop.out.filter(([n]) => mine.has(n)).map(([n, text]) => [n, 'not in the shop: ' + text]), r.played.out.filter(([n]) => theirs.has(n)).map(([n, text]) => [n, 'the character does not play it: ' + text]), r.shop.notes.filter(([n]) => names.has(n)), r.scenes.out.filter(([n]) => told.has(n)).map(([n, text]) => [n, 'the event does not happen: ' + text]), r.films.out.filter(([n]) => names.has(n) || (p.characters || []).some((c) => c.name === n))) };
  }
  async function remove(name) {
    const s = await state();
    s.order = s.order.filter((x) => x !== name); s.disabled = s.disabled.filter((x) => x !== name);
    await rebuild(s);
    try { await (await dir()).removeEntry(fileOf(name)); } catch (e) { /* already gone */ }
  }
  async function setEnabled(name, on) {
    const s = await state();
    s.disabled = s.disabled.filter((x) => x !== name);
    if (!on) s.disabled.push(name);
    await rebuild(s);
  }
  /* The videos of the cards, all of them on or off. */
  async function setClips(on) {
    const s = await state();
    if (on) delete s.noClips; else s.noClips = true;
    await rebuild(s);
  }
  /* The file of an older version of this page is written again from the patches. */
  const DRAWN = 10;                                         // how the pictures are made: those of an older page are drawn again
  async function refresh() {
    let head;
    try { head = new DataView(await (await read('cards.bin')).slice(0, 8).arrayBuffer()); } catch (e) { head = { byteLength: 0 }; }      // nothing installed
    if (!head.byteLength && !(typeof TFRecipes !== 'undefined' && (await TFRecipes.state()).list.length)) return;
    const there = async (name) => read(name).then(() => true, () => false);     // a page before the packs, or before the videos, did not write theirs
    if ((head.byteLength === 8 && head.getUint32(4, true) !== VERSION) || (await state()).drawn !== DRAWN || !((await state()).sums || [{}])[0].list || !await there('packs.bin') || !await there('clips.bin') || !await there('characters.bin') || !await there('events.bin') || (typeof TFBanlists !== 'undefined' && !await there('banlists.bin'))
      || (typeof TFRecipes !== 'undefined' && (await TFRecipes.state()).list.some((r) => !r.key || r.v !== TFRecipes.MADE))) await rebuild(await state());
  }
  /* "4007 Name" of every card of the disc. nameAt(id): where its UTF-16 text is in the game's memory, 0 = none */
  function numbers(nameAt, memory) {
    const out = [];
    for (let id = 4000; id <= 6957; id++) {
      let at = nameAt(id), name = '';
      if (!at) continue;
      for (let c; name.length < 200 && (c = memory[at] | memory[at + 1] << 8); at += 2) name += String.fromCharCode(c);
      if (name) out.push(`${id} ${name}`);
    }
    return out;
  }
  /* What writes the files waits for what is writing them: an installation beside the preparation at the start would mix the old patch and the new one. */
  let last = Promise.resolve();
  const alone = (f) => (...args) => { const r = last.then(() => f(...args)); last = r.catch(() => {}); return r; };
  return { banlists, setBanlist: alone(setBanlist), copyNumbers, readNumbers, mergeNumbers, useNumbers, sameAs, SLOTS, shopPacks, buildPacks, packCanvases, packPictures, PACK_PICTURES, numbers, frameOf, draw, softEdges, refusal, keepsEffect, effects, encode, newSets, scriptBlock, summoning, refresh: alone(refresh), dxt1, rgb565, gim, cutUp, build, giveSlots, state, open, install: alone(install), remove: alone(remove), setEnabled: alone(setEnabled), buildClips, setClips: alone(setClips) };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = GC;
