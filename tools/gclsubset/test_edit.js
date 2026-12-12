// One reversible source edit in a local procedure. No linked image is made.
"use strict";
const assert = require("node:assert/strict");
const {readBank} = require("./bank");
const {decode} = require("./decode");
const {compile} = require("./encode");
const {parse, print} = require("./source");

function findLiteral(x) {
  if (!x || typeof x !== "object") return;
  if (x.kind === "number" && x.value === 62) return x;
  for (const child of Object.values(x)) {
    const match = findLiteral(child);
    if (match) return match;
  }
}
function edit(bank) {
  for (const r of bank.order) {
    const original = bank.body.subarray(r.start,r.end);
    const source = print(decode(original, r.id, r.locals));
    const ast = parse(source);
    const literal = findLiteral(ast);
    if (!literal) continue;
    assert(original.equals(compile(ast)));
    literal.value = 63;
    const changed = print(ast);
    assert.notEqual(changed,source);
    const bytes = compile(parse(changed));
    assert(bytes.length > original.length);
    assert.equal(print(decode(bytes,r.id,r.locals)),changed);
    literal.value = 62;
    assert.equal(print(ast),source);
    assert(original.equals(compile(parse(print(ast)))));
    console.log("edit and restore passed, size delta",bytes.length-original.length);
    return;
  }
  throw new Error("no suitable literal");
}
if (process.argv.length !== 3) throw new Error("usage: node test_edit.js baserom.gba");
edit(readBank(process.argv[2]));
