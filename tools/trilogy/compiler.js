// The linker below only sees code that has been printed as editable source,
// parsed again and compiled. No input offsets survive that boundary.
"use strict";
const fs = require("node:fs");
const {check, range} = require("../gclsubset/model");
const decode = require("../gclsubset/decode");
const encode = require("../gclsubset/encode");
const {print, parse} = require("../gclsubset/source");
const indexed = require("../gclsubset/bank");

function keyed(units, main) {
  const directory = Buffer.alloc((units.length + 1) * 8);
  const chunks = [], entries = [];
  let length = 0;
  for (const {id, locals, bytes} of units) {
    range(id, 1, 65535, "procedure key");
    range(locals, 0, 15, "local count");
    entries.push([id, locals * 0x1000000 + length]);
    chunks.push(bytes);
    length = range(length + bytes.length, 1, 0xffffff, "bank length");
  }
  entries.sort((a, b) => a[0] - b[0]);
  entries.forEach(([key, word], i) => {
    check(!i || entries[i-1][0] !== key, "duplicate procedure key");
    directory.writeUInt32LE(key, i * 8);
    directory.writeUInt32LE(word, i * 8 + 4);
  });
  const size = Buffer.alloc(4), mainSize = Buffer.alloc(4);
  size.writeUInt32LE(length);
  mainSize.writeUInt32LE(range(main.length, 1, 0xffffff, "main size"));
  return {directory, size, body:Buffer.concat(chunks), mainSize, main};
}

// Numeric evidence only. Equal identifiers across different games need
// independent verification before they can share names.
function references(proc) {
  const calls = new Set(), actors = new Set(), texts = new Set(), refs = new Set();
  function visit(x) {
    if (!x || typeof x !== "object") return;
    if (x.kind === "call") calls.add(x.id);
    if (x.kind === "ref") refs.add(x.value);
    if (x.kind === "text") texts.add(x.value);
    if (x.kind === "native" && ["chara", "command"].includes(x.name) && x.args[0]?.kind === "key")
      actors.add(x.args[0].value);
    for (const child of Object.values(x)) visit(child);
  }
  visit(proc.block);
  return {calls:[...calls], refs:[...refs], actors:[...actors], texts:[...texts]};
}

function processBank(req) {
  const reader = req.keyed ? decode.keyed() : decode;
  const writer = req.keyed ? encode.keyed() : encode;
  const records = [], units = [];
  let main;
  for (const unit of req.units) {
    const id = unit.id || null;
    try {
      const original = unit.code ? Buffer.from(unit.code, "base64") : null;
      const source = original ? print(reader.decode(original, id, unit.locals)) : unit.source;
      const proc = parse(source);
      check(proc.id === id, "declaration changed identity");
      const bytes = writer.compile(proc);
      check(!original || original.equals(bytes), "source does not reproduce original packet");
      records.push({id:unit.id, locals:proc.locals, source, size:bytes.length, ...references(proc)});
      if (id === null) {
        check(!main, "second main");
        main = bytes;
      } else units.push({id, locals:proc.locals, bytes});
    } catch (e) {
      throw new Error((id ? "proc " + id : "main") + " " + e.message);
    }
  }
  check(main && units.length, "empty script bank");
  const result = req.keyed ? keyed(units, main) : indexed.link(req.slots, units, main);
  const code = Buffer.concat([result.size, result.body, result.mainSize, result.main]);
  return {records, directory:result.directory.toString("base64"), code:code.toString("base64")};
}

if (require.main === module) {
  try {
    const input = JSON.parse(fs.readFileSync(0, "utf8"));
    process.stdout.write(JSON.stringify(processBank(input)));
  } catch (e) {
    console.error(e.message);
    process.exitCode = 1;
  }
}
module.exports = {processBank};
