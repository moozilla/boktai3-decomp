import {test} from "node:test";
import assert from "node:assert/strict";
import {Symbols} from "./symbols.js";
import {assemble} from "./bridge.js";
import source from "./source.js";
import encode from "./encode.js";

const names = {
  procs:{1:{name:"start",verified:true}, 4:{name:"choose",args:{1:"index"},locals:{1:"value"},verified:true}},
  fields:{"gs:0x24:t1(3)":{name:"values",verified:true}, "r700:0x2.4:t4":{name:"found",verified:true}},
  options:{"A013":{A:"choices", a:"after"}},
  registry:{0xa013:{name:"Menu",verified:true}},
  texts:{7:"comment\n@1();"},
};

const sample = `proc 4 choose locals 1 {
  local.value = $values[arg.index];
  if (local.value > 0) {
    $found = 1;
    command Menu() -choices(text(7)) -after(ref(start));
  }
}`;

function record(s, symbols = names) {
  return assemble({units:[{id:1,source:"proc 1 { @choose(index: 2); }"},
                          {id:4,source:s}, {id:0,source:"main { @start(); }"}],
                   slots:4, symbols}).records[1];
}

test("symbolic names encode the same descriptors, frame, option case and callbacks", () => {
  const symbols = new Symbols(names);
  const proc = source.parse(sample, symbols);
  const numeric = source.parse(`proc 4 locals 1 {
    local1 = gs.word[0x24](3, arg1);
    if (local1 > 0) {
      r700.bit[0x2, 4] = 1;
      command(key(0xa013)) -A(text(7)) -a(ref(1));
    }
  }`);
  assert.deepEqual(proc, numeric);
  const text = source.print(numeric, symbols);
  assert.match(text, /# text 7 comment @1\(\);/);
  assert.deepEqual(encode.compile(source.parse(text, symbols)), encode.compile(numeric));
  const r = record(sample);
  assert.equal(r.status, "matched");
  assert.deepEqual(r.packets.map(({line,column}) => [line,column]), [[2,3],[3,3],[4,5],[5,5]]);
  assert.deepEqual(r.targets, [1]);
  assert.deepEqual(r.keys, [0xa013]);
  assert.deepEqual(r.texts, [7]);
});

test("partial and speculative names are useful without contributing credit", () => {
  const partial = structuredClone(names);
  partial.registry[0xa013].verified = false;
  partial.procs[1].verified = false;
  const r = record(sample.replace("$found", "gs.byte[0x30]").replace("arg.index","arg2"), partial);
  assert.equal(r.status, "decompiled");
  assert.deepEqual(r.blockers, ["arg:2", "field:gs:0x30:t2", "procedure:1", "registry:A013"]);
});

test("reject ambiguous names, invalid storage, undeclared frame slots and malformed calls", () => {
  for (const [needle, replacement, error] of [
    ["proc 4 choose", "proc 4 start", /name does not identify/],
    ["$found", "$not_found", /unknown variable/],
    ["$found", "r700.int[0x3fe]", /outside region/],
    ["arg.index", "3", /index out of bounds/],
    ["arg.index", "arg.missing", /unknown arg/],
    ["-after", "-missing", /unknown option/],
    ["locals 1", "locals 0", /local exceeds/],
    ["command Menu()", "chara Menu()", /needs an instance/],
    ["command Menu()", "command Missing()", /unknown registry/],
  ]) assert.throws(() => record(sample.replace(needle, replacement)), error);
  assert.throws(() => new Symbols({procs:{1:{name:"foo"},2:{name:"foo"}}}), /ambiguous/);
  assert.throws(() => new Symbols({fields:{"gs:0x24:t4":{name:"flag"}}}), /bad bit/);
  assert.throws(() => new Symbols({options:{a:{a:"foo",A:"foo"}}}), /ambiguous/);
});
