"use strict";
const assert = require("node:assert/strict");
const test = require("node:test");
const {compile, keyed} = require("../gclsubset/encode");
const decode = require("../gclsubset/decode");
const {parse} = require("../gclsubset/source");
const {processBank} = require("./compiler");

test("16-bit keys are opt-in, including nested blocks, references and calls", () => {
  const proc = parse("proc 65535 { if (1) { @42395(ref(65535)); } }");
  const bytes = keyed().compile(proc);
  assert.throws(() => compile(proc), /procedure ID/);
  assert.throws(() => decode.decode(bytes, 1, 0), /call/);
  assert.deepEqual(decode.keyed().decode(bytes, 65535, 0), proc);
  for (const n of [0, 65536]) assert.throws(() => keyed().compile({...proc, id:n}), /procedure ID/);
});

test("key order is independent of physical order, offsets follow new source", () => {
  const first = {id:50001, source:"proc 50001 locals 2 { @1(); }"};
  const last = {id:1, source:"proc 1 { print(text(12)); }"};
  const main = {id:0, source:"main { @50001(); }"};
  const link = x => processBank({keyed:true, units:[x, last, main]});
  const bank = link(first);
  const words = b => {
    const data = Buffer.from(b.directory, "base64");
    return Array.from({length:data.length / 4}, (_,i) => data.readUInt32LE(i*4));
  };
  assert.deepEqual(words(bank), [1, bank.records[0].size, 50001, 0x02000000, 0, 0]);
  assert.deepEqual(bank.records[2].calls, [50001]);
  assert.deepEqual(bank.records[1].texts, [12]);
  const bigger = link({id:50001, source:"proc 50001 locals 2 { @1(); @1(); }"});
  assert.ok(words(bigger)[1] > words(bank)[1]);
  assert.throws(() => link(last), /duplicate/);
  assert.throws(() => link({...first, id:50002}), /identity/);
});
