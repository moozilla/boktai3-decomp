// Only synthetic source, invented metadata and hand-specified expectations.
"use strict";
const assert = require("node:assert/strict");
const {parse,print} = require("./source");
const {compile,integer,packet,statement} = require("./encode");
const {decode,Reader} = require("./decode");
const {link} = require("./bank");
const {audit} = require("./audit");
const {hash,operators} = require("./model");
const hex = bytes => Buffer.from(bytes).toString("hex");
const run = s => compile(parse(s));
const tests = [];
function test(name, fn) { tests.push([name,fn]); }
function round(source) {
  const proc = parse(source);
  const bytes = compile(proc);
  const ast = decode(bytes, proc.id, proc.locals);
  assert.deepEqual(ast,proc);
  const normalized = print(ast);
  assert.deepEqual(parse(normalized), proc);
  assert.deepEqual(run(normalized),bytes);
  return hex(bytes);
}
const small = "proc 42 { eval(62); @7(arg0); }";
const bigger = small.replace("62","63");
test("native hash, direct call, two nested width transitions", () => {
  assert.equal(hash("eval"),0x64c0);
  assert.equal(hash("switch"),0x4a6f);
  assert.equal(round(small),"8c65c06401ff00740700400000");
  assert.equal(round(bigger),"8d0d66c06402023f00740700400000");
});
test("precedence and postfix assignment", () => {
  assert.equal(round("proc 42 locals 1 { local1 = arg1 + 3 * 2; }"),"8a389141c4c3a6a4b6a000");
  assert.notEqual(round("main { 4 - (5 - 6); }"),round("main { 4 - 5 - 6; }"));
  round("proc 2 locals 2 { local2 = local1 = (4 + 5) * (3 - -1); }");
  round("main { !(arg1 || 2) && ~(arg3 & 17); -(3); }");
  for (const op of operators.slice(4,22)) round("main { arg1 " + op + " arg2; }");
});
test("Unicode, escaping, hash spelling and comments", () => {
  assert.equal(round('main { print("空"); }'),"8b696eb9050703b6f5000000");
  assert.equal(round('main { command(key("eval")); }'),round("main { command(key(0x64c0)); }"));
  round('main { print("ｶﾅ # \\"quote\\"\\n", ""); # ignored\n }');
});
test("branches, keyword order, indexed flags and block values", () => {
  round('proc 27 locals 1 {\n' +
    '  local1 = { command(key("demo")) -p(4, -2, 512) -p() -P(text(8)); } >> 2;\n' +
    '  if (arg1 == 1) { r708.bit[0x2345, 6](20, local1) = 1; }\n' +
    '  elif (arg2) { trap(arg1, key(5)) -e({ @5(ref(4)); }); }\n' +
    '  else { switch (gs.byte[45]) { case -1 {} case 3 { return(0); } default {} } }\n' +
    '  @3(r700.word[12], r708.key[2], gs.int[0xabcd], expr(4), expr(expr(1)));\n' +
    '}');
  assert.equal(hex(statement(parse("main { @258(r708.bit[0x2345, 6](3,arg1)); }").block.body[0])),
               "79020124062345c44100");
});
test("short and extended arguments", () => {
  assert.equal(round("main { @1(arg0,arg14,arg15,arg270); }"),"8b790100404e4f004fff0000");
});
test("shortest signed literal boundaries", () => {
  for (const [n,gold] of [[-2147483648,"0900000080"],[-32769,"09ff7fffff"],
    [-32768,"010080"],[-2,"01feff"],[-1,"c0"],[0,"c1"],[62,"ff"],[63,"023f"],
    [255,"02ff"],[256,"010001"],[32767,"01ff7f"],[32768,"0900800000"],
    [2147483647,"09ffffff7f"]]) {
    assert.equal(hex(integer(n)),gold);
    round("main { eval(" + n + "); }");
  }
});
test("little-endian packet sizes", () => {
  for (const [n,prefix] of [[0,"80"],[12,"8c"],[13,"8d0d"],[255,"8dff"],
    [256,"8e0001"],[65535,"8effff"],[65536,"8f000001"]]) {
    const bytes = Uint8Array.from(packet(8,Array(n).fill(0)));
    assert.equal(hex(bytes.subarray(0,bytes.length-n)),prefix);
    const r = new Reader(bytes), q = r.packet(8);
    assert.equal(q.end-q.p,n);
    r.done();
  }
});
test("big-endian positional lengths including 127/128", () => {
  for (const [n,field] of [[127,"7f"],[128,"8080"],[257,"8101"]]) {
    const src = 'main { print("' + "a".repeat(n-3) + '"); }';
    round(src);
    const bytes = Uint8Array.from(statement(parse(src).block.body[0]));
    const r = new Reader(bytes).packet(6);
    assert.equal(hex(bytes.slice(r.p+2,r.p+2+field.length/2)),field);
  }
});
test("reject source syntax, ranges and overflow", () => {
  const bad = ["unknown();","@0();","@32768();","@1(1,);","eval(arg271);","eval(local1);",
    "eval(2147483648);","eval(-2147483649);","eval(text(65536));","eval(ref(0));",
    "eval(key(-1));","eval(key(65536));","raw(3);","1 = arg1;","arg1 = 3;",
    "eval(gs.bit[1,8]);","eval(gs.byte[1](4));","eval(gs.byte[65536]);","return(3)",
    "eval(1) -ab();","1 + ;",'print("🌱");','print("\\u0000");','print("'+"x".repeat(255)+'");',
    "eval("+"1+(".repeat(8)+"1"+")".repeat(8)+");","@1("+"1,".repeat(16)+"1);"];
  for (const body of bad) assert.throws(() => run("main { " + body + " }"),Error,body);
  for (const src of ["proc 0 {}","proc 2 locals 16 {}","proc 1 locals 1 { local0 = 1; }",
                     "main {} main {}","main { @1();","proc 7.5 {}"]) assert.throws(()=>run(src));
});
test("reject truncated blocks and malformed bytecode", () => {
  const b = run(bigger);
  for (let n=0; n<b.length; n++) assert.throws(() => decode(b.slice(0,n),42,0));
  for (const s of [
    "810000", "8d0100", "8101", "8331a000", "8432a4a000", "8533c1c1a000",
    "8533c1a0a000","8634c2c3a2a000","8634c2c3b6a000","8634c1c2b7a000",
    "856300000000", "8664c064010000","8765c06480000000","857301000100",
    "85330201a000","8634013400a000","8634070101a000","853300c1a000"
  ]) assert.throws(()=>decode(Buffer.from(s,"hex"),1,0),Error,s);
});
test("link in physical order, retain holes, recompute offsets after edit", () => {
  const unit = s => ({...parse(s), bytes:run(s)});
  const first = unit("proc 1 {}"), last = unit("proc 2 locals 3 { local3 = arg1; }");
  const main = run("main { @1(); }");
  const old = link(42,[first,unit(small),last],main);
  const edited = link(42,[first,unit(bigger),last],main);
  assert.equal(old.directory.readUInt32LE(0),0);
  assert.equal(old.directory.readUInt32LE(4),0x0300000f);
  assert.equal(edited.directory.readUInt32LE(4),0x03000011);
  assert.equal(edited.directory.readUInt32LE(8),0);
  assert.equal(edited.directory.readUInt32LE(4*41),2);
  assert.equal(edited.directory.readUInt32LE(4*42),0xffffffff);
  assert.equal(edited.size.readUInt32LE(),old.body.length+2);
  assert.throws(()=>link(3,[first,first],main));
  assert.throws(()=>link(1,[first,last],main));
  const bank = {...old, slots:42, order:[
    {id:1,locals:0,start:0,end:2},
    {id:42,locals:0,start:2,end:15},
    {id:2,locals:3,start:15,end:old.body.length}
  ]};
  assert.equal(audit(bank).linked,true);
  bank.body[2] = 0;
  const bad = audit(bank);
  assert.equal(bad.linked,false);
  assert.equal(bad.rejected,1);
  assert.equal(bad.excludedBytes,13);
  assert.equal(bad.counts.native,undefined);
});

for (const [name,fn] of tests) {
  fn();
  console.log("ok",name);
}
console.log(tests.length,"groups passed");
