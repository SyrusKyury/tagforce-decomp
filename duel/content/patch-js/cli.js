#!/usr/bin/env node
/* Node wrapper of card_patch.js for the tests: cli.js OUTPUT.tfcards PATCH... ; a PATCH is a .zip, a .tfcards or a folder.
 * Later patches win. With --zip OUTPUT.zip FOLDER it packs the folder instead. Prints one JSON object. Exit 1 with { "error": ... } when a patch cannot be read. */
"use strict";
const fs = require("fs");
const path = require("path");
const patch = require("./card_patch.js");

function walk(root, rel) {
  return fs.readdirSync(path.join(root, rel), { withFileTypes: true }).flatMap((e) => {
    const p = rel ? rel + "/" + e.name : e.name;
    return e.isDirectory() ? walk(root, p) : e.isFile() ? [{ path: p, bytes: new Uint8Array(fs.readFileSync(path.join(root, p))) }] : [];
  });
}

async function read(source) {
  if (fs.statSync(source).isDirectory()) { return walk(source, ""); }
  const bytes = new Uint8Array(fs.readFileSync(source));
  return /\.zip$/.test(source) ? patch.unzip(bytes) : [{ path: path.basename(source), bytes }];
}

async function main([output, ...sources]) {
  if (output === "--zip") {                                // --zip OUTPUT.zip FOLDER
    fs.writeFileSync(sources[0], patch.zip(walk(sources[1], "")));
    return;
  }
  const opened = [];
  for (const s of sources) { opened.push(patch.open(await read(s))); }
  const merged = patch.merge(opened.map((o) => o.catalog));
  fs.writeFileSync(output, merged.bytes);
  console.log(JSON.stringify({
    count: merged.count, replaced: merged.replaced, refused: opened.map((o) => o.refused), files: opened.map((o) => o.files.map((f) => f.path).sort()),
    art: opened.map((o) => Object.fromEntries(Object.entries(o.art).map(([id, a]) => [id, [a.type, a.width, a.height, a.bytes.length]]))),
    like: opened.map((o) => o.like || {}),
  }));
}
main(process.argv.slice(2)).catch((e) => {
  if (!(e instanceof patch.PatchError)) { throw e; }
  console.log(JSON.stringify({ error: e.message }));
  process.exitCode = 1;
});
