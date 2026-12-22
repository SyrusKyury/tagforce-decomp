#!/usr/bin/env node
/* Node wrapper of compile_catalog.js for the tests and for people without Python: cli.js CARDS_ROOT OUTPUT.tfcards
 * Prints "refused <folder>: <reason>" lines and a summary like the Python compiler. Exit 0 only when nothing was refused. */
"use strict";
const fs = require("fs");
const path = require("path");
const { compile } = require("./compile_catalog.js");

function walk(root, rel, out) {
  for (const entry of fs.readdirSync(path.join(root, rel), { withFileTypes: true }).sort((a, b) => (a.name < b.name ? -1 : 1))) {
    const p = rel ? rel + "/" + entry.name : entry.name;
    if (entry.isSymbolicLink()) { continue; }                      // links are not followed
    if (entry.isDirectory()) { walk(root, p, out); }
    else if (entry.isFile()) { out.push({ path: p, bytes: new Uint8Array(fs.readFileSync(path.join(root, p))) }); }
  }
}

function main(argv) {
  if (argv.length !== 4) { console.error("usage: cli.js CARDS_ROOT OUTPUT.tfcards"); return 2; }
  const files = [];
  walk(argv[2], "", files);
  const r = compile(files);
  r.refused.forEach((x) => console.log("refused " + x[0] + ": " + x[1]));
  r.warnings.forEach((x) => console.log("warning " + x[0] + ": " + x[1]));
  if (!r.bytes) { console.error("no valid card"); return 1; }
  fs.writeFileSync(argv[3], r.bytes);
  console.log(r.count + " cards, " + r.refused.length + " problems, " + r.bytes.length + " bytes");
  return r.refused.length ? 1 : 0;
}
process.exitCode = main(process.argv);
