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

test("pair integer tokens with byte operands through nested callbacks and options", () => {
  const text = `proc 4 { # 😀 leave quotes, comments and grouping untouched
    command Menu(7) -choices((0x0D), 1 + 2, ref(start)) -after({
      @choose(index: (- 32000));
    });
  }`;
  const [outer, inner] = record(text).packets;
  const args = [...outer.arguments, ...inner.arguments];
  assert.deepEqual(args.map(a => text.slice(a.start, a.end)), ["7", "0x0D", "- 32000"]);
  assert.deepEqual(args.map(({name, letter, option, index, value, line, size}) =>
    [name,letter,option,index,value,line,size]), [
    [null,null,null,0,7,2,1], [null,"A","choices",0,13,2,1], ["index",null,null,0,-32000,3,3]
  ]);
  assert.ok(inner.offset < args[2].offset && args[2].offset + 3 < inner.offset + inner.size);
  assert.deepEqual(record("proc 4 { @choose(- # preserve\n 5); }").packets[0].arguments, []);
});

test("single-result calls preserve execution wrappers, callbacks and source positions", () => {
  const text = `proc 4 choose locals 1 {
  if (@start()) {
    local.value = Menu(9, choices: 12) * 5 + @choose(index: 13);
    @choose(index: @start());
    command Menu() -after({
      @start();
    });
  }
}`;
  const explicit = `proc 4 locals 1 {
    if (expr({ @1(); })) {
      local1 = { command(key(0xa013), 9) -A(12); } * 5 + { @4(13); };
      @4(expr({ @1(); }));
      command(key(0xa013)) -a({ @1(); });
    }
  }`;
  const symbols = new Symbols(names);
  assert.deepEqual(source.parse(text, symbols), source.parse(explicit));
  assert.equal(source.print(source.parse(explicit), symbols), text);
  const packets = record(text).packets;
  assert.deepEqual(packets.map(p => p.kind), ["if","call","expr","command","call","call","call","command","call"]);
  for (const p of packets.filter(p => p.kind === "call"))
    assert.equal(text.split("\n")[p.line-1][p.column-1], "@");
  assert.deepEqual(packets[3].arguments.map(a => text.slice(a.start, a.end)), ["9", "12"]);
  assert.throws(() => record(text.replace("choices: 12", "choices: 12, 10")), /positional/);
  assert.throws(() => record(text.replace("choices: 12", "missing: 12")), /unknown query option/);
});

test("trap and task argument frames are distinct from the calling procedure", () => {
  const text = `proc 4 choose locals 1 {
  trap(key(0x22), key(0x14c9)) -e({
    @choose(index: callback.actor);
    @choose(index: callback.box);
    @choose(index: callback.index);
  }) -s(arg.index);
  chara 0x430d(key(0x31)) -a(local.value) -e({
    @choose(index: callback.value);
  });
  command 0x7636() -a(2) -r(2) -d(0, local.value, 1, local.value) -e({
    @choose(index: callback.index + callback.value);
  });
}`;
  const symbols = new Symbols(names), proc = source.parse(text, symbols);
  const [trap, task, repeat] = proc.block.body;
  const body = x => x.options.find(o => o.letter === "e").args[0].body;
  assert.deepEqual(body(trap).map(x => x.args[0].value), [1,2,11]);
  assert.equal(body(task)[0].args[0].value, 1);
  assert.equal(body(repeat)[0].args[0].tree.right.value, 2);
  assert.deepEqual(source.parse(source.print(proc, symbols), symbols), proc);
  assert.throws(() => source.parse(text.replace("callback.actor","arg.index"), symbols), /unknown arg/);
  assert.throws(() => source.parse(text.replace("callback.actor","local.value"), symbols), /outer local/);
  assert.throws(() => source.parse(text.replace("-s(arg.index)","-s(callback.index)"), symbols), /unknown callback/);
});

test("scratch storage follows the active procedure, including naming credit", () => {
  const scoped = structuredClone(names);
  const storage = "r700:0x2.4:t4";
  const contexts = [{name:"found", procedures:[4], verified:true},
                    {name:"started", procedures:[1], verified:true}];
  scoped.fields[storage] = {contexts};
  const symbols = new Symbols(scoped);
  const print = id => source.print(source.parse("proc " + id + " { r700.bit[2,4] = 1; }"), symbols);
  assert.match(print(4), /\$found/);
  assert.match(print(1), /\$started/);
  assert.match(print(3), /r700\.bit/);
  assert.equal(record(sample, scoped).status, "matched");
  assert.throws(() => record(sample.replace("$found", "$started"), scoped), /out-of-scope/);
  contexts[0].procedures = [3];
  assert.deepEqual(record(sample.replace("$found", "r700.bit[2,4]"), scoped).blockers, ["field:" + storage]);
  contexts[0].procedures = [1];
  assert.throws(() => new Symbols(scoped), /ambiguous field/);
});

test("keyword vectors preserve unnamed holes, optional source labels and integer spans", () => {
  const symbols = structuredClone(names);
  symbols.vectors = {A013:{A:{1:"width", 3:"height"}}};
  const code = "proc 4 { command Menu() -choices(width: 64, 0, height: 128); }";
  const r = record(code, symbols);
  const packet = r.packets[0];
  assert.deepEqual(packet.arguments.map(a => [a.index,a.name,a.option,code.slice(a.start,a.end)]),
                   [[0,"width","choices","64"],[1,null,"choices","0"],[2,"height","choices","128"]]);
  const instance = new Symbols(symbols);
  const plain = "proc 4 { command(key(0xa013)) -A(64, 0, 128); }";
  assert.deepEqual(source.parse(plain), source.parse(code, instance));
  assert.match(source.print(source.parse(plain), instance), /-choices\(width: 64, 0, height: 128\)/);
  assert.throws(() => record(code.replace("height:", "width:"), symbols));
  symbols.vectors.A013.A[3] = "width";
  assert.throws(() => new Symbols(symbols), /ambiguous name/);
});

test("long native slot lists wrap without affecting editable argument spans", () => {
  const bindings = structuredClone(names);
  bindings.vectors = {A013:{A:{1:"first_destination",2:"second_destination",3:"third_destination",
                               4:"fourth_destination",5:"fifth_destination"}}};
  const symbols = new Symbols(bindings);
  const input = source.parse("proc 4 { command(key(0xa013)) -A(10, 20, 30, 40, 50); }");
  const text = source.print(input, symbols);
  assert.match(text, /-choices\(\n +first_destination: 10,\n +second_destination: 20/);
  assert.deepEqual(source.parse(text, symbols), input);
  const rec = record(text, bindings);
  const args = rec.packets[0].arguments;
  for (const arg of args) {
    assert.equal(+rec.source.slice(arg.start, arg.end), arg.value);
    assert.match(rec.source.split("\n")[arg.line - 1], new RegExp(arg.name + ": " + arg.value));
  }
  assert.equal(args.length, 5);
});

test("existing scripts can still use a unique C callback after a GCL rename", () => {
  const registry = {0xa013:{name:"Menu", callback:"Menu_Open", verified:true}};
  const symbols = new Symbols({...names, registry});
  const before = sample.replace("command Menu(", "command Menu_Open(");
  assert.deepEqual(source.parse(before, symbols), source.parse(sample, symbols));
  assert.match(source.print(source.parse(before, symbols), symbols), /command Menu\(/);
  registry[0xa014] = {name:"OtherMenu", callback:"Menu_Open"};
  assert.throws(() => source.parse(before, new Symbols({...names, registry})), /unknown registry name/);
});

test("old rider callbacks are input aliases only when the registry agrees", () => {
  const registry = {0x055a:{name:"CoffinBike_SaveRiderLife", verified:true}};
  const symbols = new Symbols({...names, registry});
  const old = "proc 4 { command Player_SaveCurrentHealth(); }";
  assert.match(source.print(source.parse(old, symbols), symbols), /command CoffinBike_SaveRiderLife\(/);
  const wrong = new Symbols({...names, registry:{0x1111:registry[0x055a]}});
  assert.throws(() => source.parse(old, wrong), /unknown registry name/);
});
test("old EAB4 mirror means screen coordinates. ED1F still flips the image", () => {
  const registry = {0xeab4:{name:"Add", verified:true}, 0xed1f:{name:"Flip", verified:true}};
  const options = {EAB4:{m:"screen_space"}, ED1F:{f:"mirror"}};
  const symbols = new Symbols({...names, registry, options});
  const old = "proc 4 { command Add() -mirror(1); command Flip() -mirror(1); }";
  const code = source.parse(old, symbols);
  assert.deepEqual(code, source.parse("proc 4 { command Add() -m(1); command Flip() -f(1); }", symbols));
  assert.match(source.print(code, symbols), /-screen_space\(1\);\s+command Flip\(\) -mirror\(1\)/);
});
