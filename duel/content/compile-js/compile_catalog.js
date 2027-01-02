/* JavaScript port of duel/content/compile/compile_catalog.py (and the rules it uses), so that a page can compile a card folder itself.
 *
 * compile(files) -> { bytes: Uint8Array | null, count, refused: [[folder, reason]], warnings: [[folder, text]] }
 *   files: [{ path: "folder/card.toml", bytes: Uint8Array }]  paths are relative to the cards root, with "/" separators.
 * It follows the Python compiler: card folders are the directories that hold a card.toml (no deeper than 4 levels, a card folder is
 * not searched further), the path rules and the schema of card.schema.json judge each folder, two ids that fold to the same text
 * quarantine both cards, scripts are copied, and the TFCC file is the same bytes. The tests compile the same folders with both and
 * compare the files byte for byte, and compare which folders each one refuses.
 *
 * Differences, all in the safe direction (this port may refuse a folder Python accepts, not the other way):
 *   - the TOML reader is a strict subset: no multi-line strings, no inline tables, no floats, no dates, no hex or octal numbers;
 *   - the reason texts are shorter than the Python diagnostics;
 *   - case folding is toLowerCase plus the few extra mappings below, not the whole Unicode casefold (it only matters for the file
 *     names that are not ids; ids are limited to ASCII by the schema).
 * Only the Python compiler is authoritative: this port exists so that the page needs no Python.
 * No dependency, no DOM, no Node API: it runs in a browser and under Node. */
(function (root) {
  "use strict";

  var SCHEMA = {
 "version": 1,
 "title": "card.toml, schema version 1",
 "notes": [
  "The file is the parsed TOML table. `schema` is optional; a missing value means 1. A different value is rejected until a migration exists.",
  "atk and def are an integer from 0 to 5100 in steps of 10, or the text \"?\" for an unknown stat. The original database stores value/10 in 9 bits and reserves 511 for the unknown stat (W01-B), so a value that cannot be stored is rejected and an unknown stat is never coerced to 0.",
  "Monsters need race, attribute, level, atk and def. Spells and traps must not carry them.",
  "summon is optional and for monsters only. normal = false forbids the ordinary summon and, since both are one rule of the engine, the set: set must then be false or absent. special = \"restricted\" asks for a proper first summon before any effect may summon the monster. special = \"exclusive\" is for a Fusion Monster: no effect may summon it, not even after a proper summon. forbidden (specification 7.3) is not supported yet and is refused.",
  "counters_max: how many counters of a kind the card can have, 1 to 99; no limit when it is missing. The compiled catalog does not have the field.",
  "copies is how many the forbidden and limited list of the game allows in a deck: 0 forbidden, 1 limited, 2 semi-limited, 3 when it is missing. The compiled catalog does not have the field.",
  "names: the cards its text names, as the id of a card or the number of one of the game. Effects can look for them. The compiled catalog does not have the field.",
  "token = true makes the monster a Token: it is never in a deck, an effect Summons it. The compiled catalog does not have the field.",
  "password: 8 digits as text, not all 0. The password machine of the game finds the card with it. The compiled catalog does not have the field.",
  "obtain: \"start\", the player has three copies, also when it is missing; \"found\", the player has to find the card in a pack or by its password. The compiled catalog does not have the field.",
  "replaces: the number of a card of the game, 4007 to 6957. The card takes its place: in the collection, in every deck and in every pack. With the same number in original-effect.txt and no effect of its own it keeps the effect it has. The compiled catalog does not have the field."
 ],
 "fields": {
  "schema": {
   "type": "integer",
   "const": 1
  },
  "id": {
   "type": "string",
   "required": true,
   "pattern": "^[a-z][a-z0-9_-]*[.][a-z0-9][a-z0-9._-]*$",
   "maxLength": 96
  },
  "name": {
   "type": "string",
   "required": true,
   "minLength": 1,
   "maxLength": 64
  },
  "description": {
   "type": "string",
   "maxLength": 2000
  },
  "type": {
   "type": "string",
   "required": true,
   "enum": [
    "monster",
    "spell",
    "trap"
   ]
  },
  "subtype": {
   "type": "string",
   "enum": [
    "normal",
    "continuous",
    "equip",
    "field",
    "quick-play",
    "ritual",
    "counter"
   ]
  },
  "race": {
   "type": "string",
   "monster": true,
   "enum": [
    "aqua",
    "beast",
    "beast-warrior",
    "dinosaur",
    "divine-beast",
    "dragon",
    "fairy",
    "fiend",
    "fish",
    "insect",
    "machine",
    "plant",
    "pyro",
    "reptile",
    "rock",
    "sea-serpent",
    "spellcaster",
    "thunder",
    "warrior",
    "winged-beast",
    "zombie"
   ]
  },
  "attribute": {
   "type": "string",
   "monster": true,
   "enum": [
    "light",
    "dark",
    "earth",
    "water",
    "fire",
    "wind",
    "divine"
   ]
  },
  "level": {
   "type": "integer",
   "monster": true,
   "minimum": 1,
   "maximum": 12
  },
  "atk": {
   "stat": true,
   "monster": true
  },
  "def": {
   "stat": true,
   "monster": true
  },
  "rarity": {
   "type": "string",
   "enum": [
    "common",
    "rare",
    "super",
    "ultra",
    "ultimate",
    "secret",
    "ghost"
   ]
  },
  "frame": {
   "type": "string",
   "monster": true,
   "enum": [
    "red",
    "blue",
    "yellow"
   ]
  },
  "abilities": {
   "type": "array",
   "item": {
    "type": "string",
    "enum": [
     "normal",
     "effect",
     "fusion",
     "ritual",
     "spirit",
     "union",
     "gemini",
     "flip",
     "toon"
    ]
   },
   "maxItems": 8,
   "unique": true
  },
  "archetypes": {
   "type": "array",
   "item": {
    "type": "string",
    "pattern": "^[a-z][a-z0-9-]{0,31}$"
   },
   "maxItems": 16,
   "unique": true
  },
  "filters": {
   "type": "array",
   "item": {
    "type": "string",
    "enum": [
     "banish",
     "destroy_spell_trap",
     "destroy_monster",
     "deck_destruction",
     "hand_destruction",
     "lv",
     "toon",
     "spirit",
     "union",
     "fusion_material",
     "token",
     "flip",
     "position",
     "control",
     "negate",
     "attribute",
     "type",
     "return",
     "draw",
     "search",
     "recover",
     "stat_change",
     "piercing",
     "indestructible",
     "attack_restriction",
     "direct_attack",
     "multiple_attacks",
     "damage",
     "lp_recovery",
     "spell_counter",
     "chance",
     "special_summon",
     "summon_restriction",
     "original"
    ]
   },
   "maxItems": 34,
   "unique": true
  },
  "names": {
   "type": "array",
   "item": {
    "type": "string",
    "pattern": "^([a-z][a-z0-9_-]*[.][a-z0-9][a-z0-9._-]*|[4-6][0-9][0-9][0-9])$"
   },
   "maxItems": 8,
   "unique": true
  },
  "copies": {
   "type": "integer",
   "minimum": 0,
   "maximum": 3
  },
  "replaces": {
   "type": "integer",
   "minimum": 4007,
   "maximum": 6957
  },
  "counters_max": {
   "type": "integer",
   "minimum": 1,
   "maximum": 99
  },
  "password": {
   "type": "string",
   "pattern": "^(?!0{8}$)[0-9]{8}$"
  },
  "obtain": {
   "type": "string",
   "enum": [
    "start",
    "found"
   ]
  },
  "token": {
   "type": "boolean",
   "monster": true
  },
  "summon": {
   "type": "table",
   "monster": true,
   "fields": {
    "normal": {
     "type": "boolean"
    },
    "set": {
     "type": "boolean"
    },
    "special": {
     "type": "string",
     "enum": [
      "standard",
      "restricted",
      "exclusive"
     ]
    }
   }
  },
  "distribution": {
   "type": "table-array",
   "maxItems": 64,
   "fields": {
    "pack": {
     "type": "string",
     "required": true,
     "pattern": "^[a-z][a-z0-9_-]*[.][a-z0-9][a-z0-9._-]*$"
    },
    "rarity": {
     "type": "string",
     "required": true,
     "enum": [
      "common",
      "rare",
      "super-rare",
      "ultra-rare",
      "ultimate-rare",
      "secret-rare",
      "ghost-rare"
     ]
    }
   },
   "unique_by": "pack"
  }
 },
 "subtypes_by_family": {
  "spell": [
   "normal",
   "field",
   "equip",
   "continuous",
   "quick-play",
   "ritual"
  ],
  "trap": [
   "normal",
   "continuous",
   "counter"
  ]
 },
 "monster_only": [
  "race",
  "attribute",
  "level",
  "atk",
  "def"
 ]
};

  var MAX_PATH_BYTES = 240, MAX_COMPONENT_BYTES = 100, MAX_DEPTH = 3, MAX_ENTRIES = 64;
  var MAX_FILE_BYTES = 8 * 1024 * 1024, MAX_FOLDER_BYTES = 64 * 1024 * 1024, MAX_CARD_FILE_BYTES = 256 * 1024;
  var SCAN_DEPTH = 4, MAX_FOLDERS = 10000;
  var MAX_ARCHETYPES = 32, MAX_SCRIPTS = 12, MAX_SCRIPT_BYTES = 65536, VERSION = 1;
  var KIND = { monster: 1, spell: 2, trap: 3 };
  var SUBTYPE = { normal: 0, continuous: 1, equip: 2, field: 3, "quick-play": 4, ritual: 5, counter: 6 };
  var RACE_NAMES = { 1: "dragon", 2: "zombie", 3: "fiend", 4: "pyro", 5: "sea-serpent", 6: "rock", 7: "machine", 8: "fish", 9: "dinosaur",
    10: "insect", 11: "beast", 12: "beast-warrior", 13: "plant", 14: "aqua", 15: "warrior", 16: "winged-beast", 17: "fairy",
    18: "spellcaster", 19: "thunder", 20: "reptile", 21: "divine-beast" };
  var ATTRIBUTE_NAMES = { 1: "light", 2: "dark", 3: "water", 4: "fire", 5: "earth", 6: "wind", 7: "divine" };
  var ABILITY = { effect: 1, fusion: 2, ritual: 4 };
  var UNSUPPORTED_ABILITY = [];
  var STAT_MAX = 5100;
  var RACE = invert(RACE_NAMES), ATTRIBUTE = invert(ATTRIBUTE_NAMES);

  var FILE_RULES = [
    [/^card\.toml$/, "card"], [/^artwork\.[a-z0-9]{1,8}$/, "artwork"], [/^summon\.[a-z0-9]{1,8}$/, "summon-clip"],
    [/^attack\.[a-z0-9]{1,8}$/, "attack-clip"], [/^summon-([a-z][a-z0-9-]*)\.lua$/, "summon-script"],
    [/^effect-([a-z][a-z0-9-]*)\.lua$/, "effect-script"], [/^ai\.lua$/, "ai"]
  ];

  function invert(table) {
    var out = {};
    Object.keys(table).forEach(function (k) { out[table[k]] = Number(k); });
    return out;
  }

  function utf8(text) { return new TextEncoder().encode(text); }
  function utf8Length(text) { return utf8(text).length; }
  function codePoints(text) { return Array.from(text).length; }

  function fold(text) {
    return text.normalize("NFC").replace(/\u00df/g, "ss").replace(/\u017f/g, "s").replace(/\u03c2/g, "\u03c3").toLowerCase();
  }

  // ---------------------------------------------------------------- TOML subset

  function TomlError(message) { this.message = message; }

  function parseToml(text) {
    var table = {}, current = table, defined = {}, lines = text.split(/\r\n|\n/);
    function fail(n, why) { throw new TomlError("line " + n + ": " + why); }

    function skipSpace(s, i) { while (i < s.length && (s[i] === " " || s[i] === "\t")) { i++; } return i; }

    function parseString(s, i, n) {            // s[i] is the opening quote; returns [value, next index]
      var q = s[i], out = "";
      i++;
      for (;;) {
        if (i >= s.length) { fail(n, "unterminated string"); }
        var c = s[i];
        if (c === q) { return [out, i + 1]; }
        var code = c.codePointAt(0);
        if ((code < 0x20 && c !== "\t") || code === 0x7f) { fail(n, "control character in a string"); }
        if (q === '"' && c === "\\") {
          var e = s[i + 1];
          var simple = { b: "\b", t: "\t", n: "\n", f: "\f", r: "\r", '"': '"', "\\": "\\" };
          if (e in simple) { out += simple[e]; i += 2; continue; }
          if (e === "u" || e === "U") {
            var len = e === "u" ? 4 : 8, hex = s.substr(i + 2, len);
            if (!new RegExp("^[0-9A-Fa-f]{" + len + "}$").test(hex)) { fail(n, "bad unicode escape"); }
            var cp = parseInt(hex, 16);
            if (cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff)) { fail(n, "bad unicode escape"); }
            out += String.fromCodePoint(cp);
            i += 2 + len;
            continue;
          }
          fail(n, "bad escape");
        }
        if (q === '"' && s.substr(i, 3) === '"""') { fail(n, "multi-line strings are not supported"); }
        out += c;
        i++;
      }
    }

    function parseValue(s, i, n) {
      i = skipSpace(s, i);
      var c = s[i];
      if (c === '"' || c === "'") {
        if (s.substr(i, 3) === c + c + c) { fail(n, "multi-line strings are not supported"); }
        return parseString(s, i, n);
      }
      if (c === "[") {
        var items = [];
        i = skipSpace(s, i + 1);
        while (s[i] !== "]") {
          var r = parseValue(s, i, n);
          items.push(r[0]);
          i = skipSpace(s, r[1]);
          if (s[i] === ",") { i = skipSpace(s, i + 1); } else if (s[i] !== "]") { fail(n, "bad array"); }
        }
        return [items, i + 1];
      }
      if (c === "{") { fail(n, "inline tables are not supported"); }
      var m = /^(true|false)(?![A-Za-z0-9_-])/.exec(s.slice(i));
      if (m) { return [m[1] === "true", i + m[1].length]; }
      m = /^[+-]?(0|[1-9](_?[0-9])*)(?![0-9A-Za-z_.:-])/.exec(s.slice(i));
      if (m) {
        var v = Number(m[0].replace(/_/g, ""));
        if (!Number.isSafeInteger(v)) { fail(n, "integer too large"); }
        return [v, i + m[0].length];
      }
      return fail(n, "unsupported value");
    }

    function keyPath(s, n) {
      var parts = [], i = 0;
      for (;;) {
        i = skipSpace(s, i);
        var m;
        if (s[i] === '"') { var r = parseString(s, i, n); parts.push(r[0]); i = r[1]; }
        else if ((m = /^[A-Za-z0-9_-]+/.exec(s.slice(i)))) { parts.push(m[0]); i += m[0].length; }
        else { fail(n, "bad key"); }
        i = skipSpace(s, i);
        if (s[i] === ".") { i++; continue; }
        return [parts, i];
      }
    }

    function descend(base, parts, n, createLast) {
      var t = base;
      parts.forEach(function (p, idx) {
        var last = idx === parts.length - 1;
        if (!Object.prototype.hasOwnProperty.call(t, p)) {
          if (!last || createLast) { t[p] = {}; }
        }
        if (!last || createLast) {
          if (Array.isArray(t[p])) { t = t[p][t[p].length - 1]; }
          else if (t[p] !== null && typeof t[p] === "object") { t = t[p]; }
          else { fail(n, "key " + p + " is not a table"); }
        }
      });
      return t;
    }

    for (var ln = 0; ln < lines.length; ln++) {
      var n = ln + 1, raw = lines[ln], i = skipSpace(raw, 0);
      if (i >= raw.length || raw[i] === "#") { continue; }
      var code = raw.charCodeAt(raw.length - 1);
      if (raw[i] === "[") {
        var array = raw[i + 1] === "[", start = i + (array ? 2 : 1);
        var kp = keyPath(raw.slice(start), n), rest = raw.slice(start + kp[1]);
        var closer = array ? "]]" : "]";
        if (rest.slice(0, closer.length) !== closer) { fail(n, "bad table header"); }
        rest = rest.slice(closer.length).trim();
        if (rest !== "" && rest[0] !== "#") { fail(n, "text after a table header"); }
        var parts = kp[0], name = parts.join("\u0000");
        if (array) {
          var parent = descend(table, parts.slice(0, -1), n, true), last = parts[parts.length - 1];
          if (!Object.prototype.hasOwnProperty.call(parent, last)) { parent[last] = []; }
          if (!Array.isArray(parent[last])) { fail(n, "key " + last + " is not an array of tables"); }
          var fresh = {};
          parent[last].push(fresh);
          current = fresh;
        } else {
          if (defined[name]) { fail(n, "table defined twice"); }
          defined[name] = true;
          var holder = descend(table, parts.slice(0, -1), n, true), lastKey = parts[parts.length - 1];
          if (Object.prototype.hasOwnProperty.call(holder, lastKey)) { fail(n, "table defined twice"); }
          holder[lastKey] = {};
          current = holder[lastKey];
        }
        continue;
      }
      // key = value; an array may continue over several lines
      var kv = keyPath(raw.slice(i), n), after = skipSpace(raw, i + kv[1]);
      if (raw[after] !== "=") { fail(n, "expected ="); }
      var valueText = raw.slice(after + 1);
      var depth = 0, inStr = null;
      for (;;) {
        for (var k = 0; k < valueText.length; k++) {      // count brackets outside strings to know when the array ends
          var ch = valueText[k];
          if (inStr) { if (ch === "\\" && inStr === '"') { k++; } else if (ch === inStr) { inStr = null; } }
          else if (ch === '"' || ch === "'") { inStr = ch; }
          else if (ch === "#") { break; }
          else if (ch === "[") { depth++; } else if (ch === "]") { depth--; }
        }
        if (depth <= 0 || ln + 1 >= lines.length) { break; }
        ln++;
        valueText += " " + lines[ln].replace(/^[ \t]+/, "");
        inStr = null;
        depth = 0;
        for (k = 0; k < valueText.length; k++) {
          ch = valueText[k];
          if (inStr) { if (ch === "\\" && inStr === '"') { k++; } else if (ch === inStr) { inStr = null; } }
          else if (ch === '"' || ch === "'") { inStr = ch; }
          else if (ch === "#") { break; }
          else if (ch === "[") { depth++; } else if (ch === "]") { depth--; }
        }
        if (depth <= 0) { break; }
      }
      var value = parseValue(valueText, 0, n), tail = valueText.slice(value[1]).trim();
      if (tail !== "" && tail[0] !== "#") { fail(n, "text after a value"); }
      var holderTable = descend(current, kv[0].slice(0, -1), n, true), key = kv[0][kv[0].length - 1];
      if (Object.prototype.hasOwnProperty.call(holderTable, key)) { fail(n, "duplicate key " + key); }
      holderTable[key] = value[0];
    }
    if (table.lv_names && !table.names) { table.names = table.lv_names; delete table.lv_names; }      // its name on 24 December 2026
    return table;
  }

  // ---------------------------------------------------------------- schema (port of card_schema.py)

  function isInt(v) { return typeof v === "number" && Number.isInteger(v); }
  function isTable(v) { return v !== null && typeof v === "object" && !Array.isArray(v); }

  function scalar(name, v, spec, out) {
    if (spec.type === "string") {
      if (typeof v !== "string") { out.push(name + ": expected text"); return; }
      var len = codePoints(v);
      if ("minLength" in spec && len < spec.minLength) { out.push(name + ": empty"); }
      if ("maxLength" in spec && len > spec.maxLength) { out.push(name + ": too long"); }
      if ("pattern" in spec && !new RegExp(spec.pattern).test(v)) { out.push(name + ": does not match the pattern"); }
      if ("enum" in spec && spec.enum.indexOf(v) < 0) { out.push(name + ": not one of the allowed values"); }
    } else if (spec.type === "integer") {
      if (!isInt(v)) { out.push(name + ": expected an integer"); return; }
      if ("const" in spec && v !== spec.const) { out.push(name + ": unsupported schema version"); }
      if ("minimum" in spec && v < spec.minimum) { out.push(name + ": below the minimum"); }
      if ("maximum" in spec && v > spec.maximum) { out.push(name + ": above the maximum"); }
    }
  }

  function statCheck(name, v, out) {
    if (v === "?") { return; }
    if (!isInt(v)) { out.push(name + ": expected an integer or ?"); }
    else if (v < 0 || v > STAT_MAX) { out.push(name + ": outside 0.." + STAT_MAX); }
    else if (v % 10) { out.push(name + ": not a multiple of 10"); }
  }

  function validate(card) {
    var fields = SCHEMA.fields, out = [];
    Object.keys(card).forEach(function (k) { if (!(k in fields)) { out.push(k + ": unknown field"); } });
    Object.keys(fields).forEach(function (k) { if (fields[k].required && !(k in card)) { out.push(k + ": required"); } });
    Object.keys(card).forEach(function (key) {
      var spec = fields[key], v = card[key];
      if (!spec) { return; }
      if (spec.stat) { statCheck(key, v, out); }
      else if (spec.type === "string" || spec.type === "integer") { scalar(key, v, spec, out); }
      else if (spec.type === "array") {
        if (!Array.isArray(v)) { out.push(key + ": expected a list"); return; }
        if (v.length > spec.maxItems) { out.push(key + ": too many entries"); }
        if (spec.unique && new Set(v.map(String)).size !== v.length) { out.push(key + ": duplicate entries"); }
        v.forEach(function (item, i) { scalar(key + "[" + i + "]", item, spec.item, out); });
      } else if (spec.type === "table-array") { distribution(key, v, spec, out); }
      else if (spec.type === "table") { summon(key, v, spec, out); }
    });
    var kind = card.type;
    if (kind === "monster") {
      SCHEMA.monster_only.forEach(function (k) { if (!(k in card)) { out.push(k + ": required for a monster"); } });
    } else if (kind === "spell" || kind === "trap") {
      if ("subtype" in card && SCHEMA.subtypes_by_family[kind].indexOf(card.subtype) < 0) { out.push("subtype: not allowed here"); }
      SCHEMA.monster_only.concat(["summon", "token"]).forEach(function (k) { if (k in card) { out.push(k + ": not allowed here"); } });
    }
    if (isTable(card.summon) && card.summon.special === "exclusive" && !(Array.isArray(card.abilities) && card.abilities.indexOf("fusion") >= 0)) {
      out.push('summon.special: "exclusive" is only for a Fusion Monster');
    }
    return out;
  }

  function summon(key, v, spec, out) {
    if (!isTable(v)) { out.push(key + ": expected a table"); return; }
    Object.keys(v).forEach(function (name) {
      var fs = spec.fields[name];
      if (!fs) { out.push(key + "." + name + ": unknown field"); }
      else if (fs.type === "boolean") { if (typeof v[name] !== "boolean") { out.push(key + "." + name + ": expected true or false"); } }
      else { scalar(key + "." + name, v[name], fs, out); }
    });
    if (typeof v.set === "boolean" && v.set !== ("normal" in v ? v.normal : true)) { out.push(key + ".set: must equal normal"); }
  }

  function distribution(key, v, spec, out) {
    if (!Array.isArray(v)) { out.push(key + ": expected a list of tables"); return; }
    if (v.length > spec.maxItems) { out.push(key + ": too many entries"); }
    var seen = {};
    v.forEach(function (row, i) {
      if (!isTable(row)) { out.push(key + "[" + i + "]: expected a table"); return; }
      Object.keys(row).forEach(function (name) { if (!(name in spec.fields)) { out.push(key + "[" + i + "]." + name + ": unknown field"); } });
      Object.keys(spec.fields).forEach(function (name) {
        var fs = spec.fields[name];
        if (fs.required && !(name in row)) { out.push(key + "[" + i + "]." + name + ": required"); }
        else if (name in row) { scalar(key + "[" + i + "]." + name, row[name], fs, out); }
      });
      var by = row[spec.unique_by];
      if (typeof by !== "string") { return; }
      if (seen[by]) { out.push(key + "[" + i + "]: second entry for " + spec.unique_by); }
      seen[by] = true;
    });
  }

  // ---------------------------------------------------------------- path rules (port of card_paths.py)

  function pathProblem(path) {
    if (!path) { return "empty path"; }
    if (path.indexOf("\\") >= 0) { return "backslash in path"; }
    if (/[\u0000-\u001f\u007f]/.test(path)) { return "control character in path"; }
    if (path[0] === "/" || /^[A-Za-z]:/.test(path)) { return "absolute path"; }
    if (path.normalize("NFC") !== path) { return "path is not in NFC"; }
    var parts = path.split("/");
    if (parts.some(function (p) { return p === "" || p === "." || p === ".."; })) { return "empty, . or .. component"; }
    if (parts.length > MAX_DEPTH) { return "too deep"; }
    if (utf8Length(path) > MAX_PATH_BYTES || parts.some(function (p) { return utf8Length(p) > MAX_COMPONENT_BYTES; })) { return "path or component too long"; }
    return null;
  }

  function classify(name) {
    for (var i = 0; i < FILE_RULES.length; i++) {
      var m = FILE_RULES[i][0].exec(name);
      if (m) { return [FILE_RULES[i][1], m[1] === undefined ? null : m[1]]; }
    }
    return null;
  }

  /* entries: [[path, kind, size]] with kind "file" or "dir". Returns { errors, roles } (roles: path -> [role, key]). */
  function checkFolder(entries) {
    var errors = [], warnings = [], roles = {}, seen = {}, total = 0;
    if (entries.length > MAX_ENTRIES) { errors.push("more than " + MAX_ENTRIES + " entries"); }
    entries.forEach(function (e) {
      var path = e[0], why = pathProblem(path);
      if (why) { errors.push(path + ": " + why); return; }
      var key = fold(path);
      if (Object.prototype.hasOwnProperty.call(seen, key)) { errors.push(path + ": collides after case folding"); return; }
      seen[key] = path;
      if (e[1] === "dir") { return; }
      total += e[2];
      if (e[2] > MAX_FILE_BYTES) { errors.push(path + ": file too large"); }
      if (path.indexOf("/") >= 0) { return; }
      var role = classify(path);
      if (role) { roles[path] = role; }
    });
    if (total > MAX_FOLDER_BYTES) { errors.push("folder too large"); }
    var names = Object.keys(roles);
    if (!names.some(function (p) { return roles[p][0] === "card"; })) { errors.push("card.toml is missing"); }
    ["effect-script", "summon-script"].forEach(function (kind) {
      var keys = {};
      names.forEach(function (p) { if (roles[p][0] === kind) { keys[roles[p][1]] = (keys[roles[p][1]] || 0) + 1; } });
      Object.keys(keys).forEach(function (k) { if (keys[k] > 1) { errors.push("ambiguous " + kind + " key " + k); } });
    });
    ["artwork", "summon-clip", "attack-clip"].forEach(function (role) {
      var same = names.filter(function (p) { return roles[p] && roles[p][0] === role; });
      if (same.length > 1) { warnings.push("more than one " + role + ": none is used"); same.forEach(function (p) { delete roles[p]; }); }   // C04: ambiguous media is dropped, the card stays
    });
    return { errors: errors, warnings: warnings, roles: roles };
  }

  // ---------------------------------------------------------------- SHA-256

  function sha256(data) {
    var K = new Uint32Array([0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98,
      0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
      0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351,
      0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b,
      0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3,
      0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2]);
    var h = new Uint32Array([0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19]);
    var len = data.length, padded = new Uint8Array(((len + 9 + 63) >> 6) << 6);
    padded.set(data);
    padded[len] = 0x80;
    var view = new DataView(padded.buffer), bits = len * 8;
    view.setUint32(padded.length - 8, Math.floor(bits / 4294967296));
    view.setUint32(padded.length - 4, bits >>> 0);
    var w = new Uint32Array(64);
    function rotr(x, n) { return (x >>> n) | (x << (32 - n)); }
    for (var off = 0; off < padded.length; off += 64) {
      for (var t = 0; t < 16; t++) { w[t] = view.getUint32(off + t * 4); }
      for (t = 16; t < 64; t++) {
        var s0 = rotr(w[t - 15], 7) ^ rotr(w[t - 15], 18) ^ (w[t - 15] >>> 3), s1 = rotr(w[t - 2], 17) ^ rotr(w[t - 2], 19) ^ (w[t - 2] >>> 10);
        w[t] = (w[t - 16] + s0 + w[t - 7] + s1) >>> 0;
      }
      var a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
      for (t = 0; t < 64; t++) {
        var S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25), ch = (e & f) ^ (~e & g), t1 = (hh + S1 + ch + K[t] + w[t]) >>> 0;
        var S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22), mj = (a & b) ^ (a & c) ^ (b & c), t2 = (S0 + mj) >>> 0;
        hh = g; g = f; f = e; e = (d + t1) >>> 0; d = c; c = b; b = a; a = (t1 + t2) >>> 0;
      }
      h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }
    var out = new Uint8Array(32), dv = new DataView(out.buffer);
    for (var i = 0; i < 8; i++) { dv.setUint32(i * 4, h[i]); }
    return out;
  }

  // ---------------------------------------------------------------- encoding (port of compile_catalog.py)

  function Writer() { this.parts = []; this.size = 0; }
  Writer.prototype.bytes = function (b) { this.parts.push(b); this.size += b.length; };
  Writer.prototype.u32 = function (v) { var b = new Uint8Array(4); new DataView(b.buffer).setUint32(0, v >>> 0, true); this.bytes(b); };
  Writer.prototype.i32 = function (v) { var b = new Uint8Array(4); new DataView(b.buffer).setInt32(0, v, true); this.bytes(b); };
  Writer.prototype.text = function (value) { var b = typeof value === "string" ? utf8(value) : value; this.u32(b.length); this.bytes(b); };
  Writer.prototype.done = function () {
    var out = new Uint8Array(this.size), at = 0;
    this.parts.forEach(function (p) { out.set(p, at); at += p.length; });
    return out;
  };

  function stat(v) { return v === "?" || v === undefined || v === null ? -1 : v; }

  function encodeCard(card, scripts, archetypes) {
    var bits = 0;
    (card.archetypes || []).forEach(function (a) { bits |= 1 << archetypes.indexOf(a); });
    var abilities = 0;
    Object.keys(ABILITY).forEach(function (name) { if ((card.abilities || []).indexOf(name) >= 0) { abilities |= ABILITY[name]; } });
    var monster = card.type === "monster", w = new Writer(), sm = card.summon || {};
    w.text(card.id); w.text(card.name); w.text(card.description || "");
    var flags = (sm.normal === false ? 1 : 0) | (sm.special === "restricted" ? 2 : 0) | (sm.special === "exclusive" ? 4 : 0);
    w.bytes(new Uint8Array([KIND[card.type], SUBTYPE[card.subtype || "normal"], monster ? RACE[card.race] : 0, monster ? ATTRIBUTE[card.attribute] : 0,
      card.level || 0, abilities, flags, 0]));
    w.i32(monster ? stat(card.atk) : 0); w.i32(monster ? stat(card.def) : 0);
    w.u32(bits); w.u32(scripts.length);
    scripts.forEach(function (s) { w.text(s[0]); w.text(s[1]); });
    return w.done();
  }

  function byCodePoint(a, b) { return a < b ? -1 : a > b ? 1 : 0; }      // ids are ASCII, so this equals Python's order

  function encode(cards) {
    var set = {};
    cards.forEach(function (c) { (c[0].archetypes || []).forEach(function (a) { set[a] = true; }); });
    var archetypes = Object.keys(set).sort(byCodePoint);
    if (archetypes.length > MAX_ARCHETYPES) { throw new Error(archetypes.length + " archetypes, the engine knows " + MAX_ARCHETYPES); }
    var ordered = cards.slice().sort(function (a, b) { return byCodePoint(a[0].id, b[0].id); });
    var body = new Writer();
    archetypes.forEach(function (a) { body.text(a); });
    ordered.forEach(function (c) { body.bytes(encodeCard(c[0], c[1], archetypes)); });
    var b = body.done(), head = new Writer();
    head.bytes(utf8("TFCC")); head.u32(VERSION); head.u32(ordered.length); head.u32(archetypes.length); head.u32(b.length);
    var h = head.done(), all = new Uint8Array(h.length + b.length + 32);
    all.set(h); all.set(b, h.length);
    all.set(sha256(all.subarray(0, h.length + b.length)), h.length + b.length);
    return all;
  }

  // ---------------------------------------------------------------- folders

  function normalizeScript(bytes) {          // CRLF -> LF, as the Python compiler does
    var out = [];
    for (var i = 0; i < bytes.length; i++) {
      if (bytes[i] === 13 && bytes[i + 1] === 10) { continue; }
      out.push(bytes[i]);
    }
    return Uint8Array.from(out);
  }

  function problemOf(card, scripts) {
    var bad = UNSUPPORTED_ABILITY.filter(function (a) { return (card.abilities || []).indexOf(a) >= 0; }).sort(byCodePoint);
    if (bad.length) { return "the ability " + bad[0] + " is not supported yet"; }
    if (scripts.length > MAX_SCRIPTS) { return "more than " + MAX_SCRIPTS + " scripts"; }
    for (var i = 0; i < scripts.length; i++) {
      if (scripts[i][1].length > MAX_SCRIPT_BYTES) { return scripts[i][0] + ": too large"; }
      try { new TextDecoder("utf-8", { fatal: true }).decode(scripts[i][1]); } catch (e) { return scripts[i][0] + ": not valid UTF-8"; }
    }
    return null;
  }

  function cardFolders(files) {
    var dirs = {};
    files.forEach(function (f) {
      var parts = f.path.split("/");
      for (var n = 1; n < parts.length; n++) { dirs[parts.slice(0, n).join("/")] = true; }
    });
    var holders = files.filter(function (f) { return f.path.split("/").pop() === "card.toml" && f.path.indexOf("/") >= 0 || f.path === "card.toml"; })
      .map(function (f) { return f.path === "card.toml" ? "" : f.path.slice(0, -"/card.toml".length); });
    holders.sort(byCodePoint);
    var kept = [];
    holders.forEach(function (h) {                 // a card folder is not searched further
      if (!kept.some(function (k) { return k === "" || h === k || h.indexOf(k + "/") === 0; })) { kept.push(h); }
    });
    return kept;
  }

  function compile(files) {
    var refused = [], warnings = [], found = [];
    var folders = cardFolders(files);
    if (folders.length > MAX_FOLDERS) { return { bytes: null, count: 0, refused: [[".", "more than " + MAX_FOLDERS + " card folders"]], warnings: [] }; }
    folders.forEach(function (folder) {
      var depth = folder === "" ? 0 : folder.split("/").length;
      if (depth > SCAN_DEPTH) { return; }
      var prefix = folder === "" ? "" : folder + "/", inside = files.filter(function (f) { return f.path.indexOf(prefix) === 0; });
      var entries = [], dirs = {};
      inside.forEach(function (f) {
        var rel = f.path.slice(prefix.length), parts = rel.split("/");
        for (var n = 1; n < parts.length; n++) { dirs[parts.slice(0, n).join("/")] = true; }
        entries.push([rel, "file", f.bytes.length]);
      });
      Object.keys(dirs).forEach(function (d) { entries.push([d, "dir", 0]); });
      var label = folder || ".", check = checkFolder(entries);
      if (check.errors.length) { refused.push([label, check.errors[0]]); return; }
      check.warnings.forEach(function (w) { warnings.push([label, w]); });
      var cardFile = inside.filter(function (f) { return f.path === prefix + "card.toml"; })[0];
      if (cardFile.bytes.length > MAX_CARD_FILE_BYTES) { refused.push([label, "card.toml larger than the limit"]); return; }
      var text, card;
      try { text = new TextDecoder("utf-8", { fatal: true }).decode(cardFile.bytes); } catch (e) { refused.push([label, "card.toml is not valid UTF-8"]); return; }
      try { card = parseToml(text.charCodeAt(0) === 0xfeff ? text : text); } catch (e) {
        if (e instanceof TomlError) { refused.push([label, "card.toml: " + e.message]); return; }
        throw e;
      }
      var problems = validate(card);
      if (problems.length) { refused.push([label, problems[0]]); return; }
      var scripts = [];
      Object.keys(check.roles).sort(byCodePoint).forEach(function (name) {
        var role = check.roles[name][0];
        if (role === "effect-script" || role === "summon-script") {
          var f = inside.filter(function (x) { return x.path === prefix + name; })[0];
          scripts.push([name, normalizeScript(f.bytes)]);
        }
      });
      found.push({ folder: label, card: card, scripts: scripts });
    });
    var groups = {};
    found.forEach(function (item) { (groups[fold(item.card.id)] = groups[fold(item.card.id)] || []).push(item); });
    var cards = [];
    Object.keys(groups).sort(byCodePoint).forEach(function (key) {
      var items = groups[key];
      if (items.length > 1) {
        items.forEach(function (item) { refused.push([item.folder, "id " + item.card.id + " is also claimed by another folder"]); });
        return;
      }
      var why = problemOf(items[0].card, items[0].scripts);
      if (why) { refused.push([items[0].folder, why]); } else { cards.push([items[0].card, items[0].scripts]); }
    });
    refused.sort(function (a, b) { return byCodePoint(a[0], b[0]) || byCodePoint(a[1], b[1]); });
    if (!cards.length) { return { bytes: null, count: 0, refused: refused, warnings: warnings }; }
    try { return { bytes: encode(cards), count: cards.length, refused: refused, warnings: warnings }; }
    catch (e) { return { bytes: null, count: 0, refused: refused.concat([[".", e.message]]), warnings: warnings }; }
  }

  var api = { compile: compile, parseToml: parseToml, validate: validate, checkFolder: checkFolder, pathProblem: pathProblem, classify: classify,
    sha256: sha256, fold: fold, tables: { RACE: RACE_NAMES, ATTRIBUTE: ATTRIBUTE_NAMES, SCHEMA: SCHEMA }, TomlError: TomlError };
  if (typeof module !== "undefined" && module.exports) { module.exports = api; }
  root.TFCompile = api;
})(typeof globalThis !== "undefined" ? globalThis : this);
