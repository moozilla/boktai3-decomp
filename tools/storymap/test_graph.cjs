"use strict";
// Synthetic graph regressions. Run independently of a ROM or generated page.
const {Graph,evaluate} = require("./engine.js");
const assert = require("node:assert/strict");
const A="r708:0x1.0:t4", B="r708:0x1.1:t4", C="r708:0x1.2:t4";
const data = rows => ({version:1, scenes:{1:{}}, registry:{}, bank:[],
  procs:{1:{},2:{},3:{},4:{}}, fields:{[A]:{},[B]:{},[C]:{}},
  rows:[null,...rows.map((r,i)=>({p:1,at:i+1,...r}))]});
const graph = (...rows)=>new Graph(data(rows));
const test=(expr,extra={})=>({kind:"test",expr,...extra});
const put=(dest,value,extra={})=>({kind:"write",dest,value,...extra});
const call=(p,call,args,guards)=>({kind:"call",p,call,args,guards});
function check(name,fn) {
  try {fn(); console.log("PASS",name)}
  catch(e){console.log("FAIL",name,e.message);process.exitCode=1}
}
check("Boolean tables and unknowns",()=>{
  for(const a of [0,1,null]) for(const b of [0,1,null]){
    assert.equal(evaluate(["&&",A,B],{[A]:a,[B]:b}), a===0||b===0 ? 0 : a===1&&b===1 ? 1:null);
    assert.equal(evaluate(["||",A,B],{[A]:a,[B]:b}), a===1||b===1 ? 1 : a===0&&b===0 ? 0:null);
  }
  const g=graph(test(["&&",["!",A],["&&",B,C]]));
  assert.deepEqual(g.solve(1,{[A]:1,[B]:0,[C]:0}),[{[A]:0,[B]:1,[C]:1}]);
});
check("Writer -> reader -> selected arm only",()=>{
  const g=graph(test(A),put(B,1,{guards:[1]}),test(B,{p:2}),put(C,1,{p:2,guards:[3]}),put(C,0,{p:2,guards:[-3]}));
  assert.deepEqual(g.ripple(1,{[A]:1,[B]:0}).effects.map(x=>x.id),[2,3,4]);
  assert.deepEqual(g.reads.get(B),[3]);
  assert.deepEqual(g.writes.get(B),[2]);
});
check("Return bypass negates the whole conjunction",()=>{
  const g=graph(test(A),test(B,{guards:[1]}),{kind:"return",guards:[1,2]},put(C,1,{stops:[3]}));
  for(const a of [0,1]) for(const b of [0,1]) assert.equal(g.available(g.rows[4],{[A]:a,[B]:b}),!(a&&b));
});
check("A blocked nested test cannot seed a bypass",()=>{
  const g=graph(test(A),test(B,{guards:[1]}),{kind:"return",guards:[1,2]},put(C,1,{stops:[3]}));
  assert.deepEqual(g.ripple(2,{[A]:0,[B]:0}).effects.map(e=>e.id),[]);
});
check("Distinct call arguments reaching the same forwarding procedure",()=>{
  for(const order of [[0,1],[1,0]]){
    const g=graph(test(A),...order.map(x=>call(1,2,[x],[1])),call(2,3,["arg1"]),test("arg1",{p:3}),put(B,1,{p:3,guards:[5]}));
    const result=g.ripple(1,{[A]:1,[B]:0});
    assert.equal(result.truncated,false);
    assert.ok(result.effects.some(e=>e.id===6),"lost the argument-1 path in order "+order);
  }
});
check("Different state interventions at the same depth",()=>{
  const g=graph(test(A),put(B,1,{guards:[1]}),put(C,1,{guards:[1]}),test(["||",B,C],{p:2}),
    call(2,3,[],[4]),test(["||",C,["!",B]],{p:3}),{kind:"door",p:3,guards:[6]});
  assert.ok(g.ripple(1,{[A]:1,[B]:0,[C]:0}).effects.some(x=>x.id===7),"lost C-only intervention");
});
check("Callback guard does not inherit registration arguments",()=>{
  const g=graph(call(1,2,[0]),{kind:"trap",p:2},test("arg1",{p:2,trigger:2}),put(B,1,{p:2,guards:[3],trigger:2}));
  const route=g.routes(4,{}).paths[0];
  assert.equal(route.blocked,0);
  assert.equal(route.steps.at(-1).guarded,null);
  assert.equal(route.uncertain,1);
});
check("Recursive call yields one shortest witness per site",()=>{
  const g=graph(test(A,{p:2}),put(B,1,{p:2,guards:[1]}),call(2,2,[],[1]),put(C,1,{p:2,guards:[-1]}));
  assert.deepEqual(g.downstream(1).effects.map(e=>[e.id,e.via.length]),[[2,0],[4,1]]);
});
check("Reverse routes stop at scenes and rank evidence over distance",()=>{
  const g=graph({kind:"trap",refs:[3]},call(1,2,[]),call(2,3,[]),put(A,1,{p:3}),{kind:"door",p:4,refs:[1],scene:1});
  const r=g.routes(4,{});
  assert.equal(r.count,2);
  assert.deepEqual(r.paths.map(p=>[p.refs,p.steps.length]),[[0,3],[1,2]]);
});
check("A literal call within a callback still supplies its own arguments",()=>{
  const g=graph({kind:"trap"}, {...call(1,2,[1]),trigger:1}, test("arg1",{p:2}),put(B,1,{p:2,guards:[3]}));
  const result=g.routes(4,{}).paths[0];
  assert.equal(result.steps.at(-1).guarded,true);
  assert.equal(result.uncertain,1);
});
check("Outer guard retains registration frame across a callback boundary",()=>{
  const g=graph(call(1,2,[0]),test("arg1",{p:2}),{kind:"trap",p:2,guards:[2]},put(B,1,{p:2,guards:[2],trigger:3}));
  assert.equal(g.routes(4,{}).paths[0].blocked,1);
});
check("Trigger writes cannot borrow a registration value",()=>{
  const g=graph(test(A),call(1,2,[1],[1]),{kind:"trap",p:2},put(B,"arg1",{p:2,trigger:3}),test(B,{p:3}));
  assert.ok(!g.ripple(1,{[A]:1,[B]:0}).effects.some(e=>e.id===5));
});
check("Ranked route list is a sample even when traversal is not capped",()=>{
  const g=graph(...Array.from({length:6},()=>call(1,2,[])),put(B,1,{p:2}));
  const r=g.routes(7,{});
  assert.deepEqual([r.count,r.paths.length,r.truncated],[6,5,false]);
});
check("Dynamic destination reads its index and RHS, not the assigned array",()=>{
  const family="r708:0x10.0:t4(8)";
  const g=graph(put(["index",family,A],B));
  assert.deepEqual(g.writes.get(family),[1]);
  assert.equal(g.reads.has(family),false);
  assert.deepEqual(g.reads.get(A),[1]);
  assert.deepEqual(g.reads.get(B),[1]);
});
check("A conditional helper stays indexed and is followed only when possible",()=>{
  const g=graph(test(A),call(1,2,[1],[1]),test(C,{p:2}),put(B,"arg1",{p:2,guards:[3]}),test(B,{p:3}));
  assert.ok(g.writes.get(B).includes(2));
  for (const c of [1,null,0]) {
    const effects=g.ripple(1,{[A]:1,[B]:0,[C]:c}).effects;
    assert.equal(effects.some(x=>x.id===5),c!==0);
    assert.equal(effects.some(x=>x.id===2),c!==0);
    assert.equal(new Set(effects.map(x=>x.id)).size,effects.length);
  }
});
check("Registration guards use caller args and callbacks may still pass literals",()=>{
  const g=graph(call(1,2,[0]),test("arg1",{p:2}),{kind:"trap",p:2,guards:[-2]},
    test("arg1",{p:2,trigger:3,guards:[-2]}),
    {...call(2,3,[1,"arg1"],[-2,4]),trigger:3},test("arg1",{p:3}),put(B,1,{p:3,guards:[6]}));
  const path=g.routes(7,{}).paths[0];
  assert.equal(path.blocked,0);
  assert.equal(path.uncertain,1);
  assert.deepEqual(path.steps.at(-1).args,[1,null]);
  assert.equal(path.steps.at(-1).guarded,true);
  assert.equal(g.available(g.rows[5],{},[1]),false);
  g.data.bank=[{values:{}}];
  assert.equal(g.checkpoints(path,{})[0].blocked,0);
});
check("Native reference outputs retain subscript and source reads",()=>{
  const a="r708:0x30:t2", b="r708:0x31:t2", family=a+"(2)";
  const g=graph({kind:"command",key:0x7935,args:[0x7935,a,5,8],outputs:[a,b]},
    {kind:"command",key:0x7935,args:[0x7935,["index",family,C],B],outputs:[family]});
  for (const k of [a,b]) {
    assert.equal(g.reads.has(k),false);
    assert.deepEqual(g.writes.get(k),[1]);
  }
  assert.equal(g.data.fields[b].outputOnly,true);
  assert.deepEqual(g.rows[1].effects.map(e=>e.value),[5,8]);
  assert.deepEqual(g.writes.get(family),[2]);
  assert.deepEqual(g.rows[2].inputs,[C,B]);
  assert.equal(g.rows[2].effects[0].value,null);
});
check("State links use the value read back at the destination width",()=>{
  for (const [type,value,want] of [[4,2,1],[4,-1,1],[2,257,1],[3,-1,255],[1,65535,-1],[6,32768,-32768],[8,-1,65535]]) {
    const dest=type===4?B:"r708:0x10:t"+type;
    const g=graph(test(A),put(dest,value,{guards:[1]}),test(["==",dest,want],{p:2}));
    const reader=g.ripple(1,{[A]:1,[dest]:0}).effects.find(e=>e.id===3);
    assert.equal(reader.path.at(-1).value,want);
  }
});
check("Flag and latch outputs stay unknown even with literal options",()=>{
  for (const key of [0x1e6e,0x39c6]) {
    const g=graph({kind:"command",key,args:[key,A,1,B],outputs:[A]});
    assert.deepEqual(g.writes.get(A),[1]);
    assert.deepEqual(g.rows[1].inputs,[B]);
    assert.equal(g.rows[1].effects[0].value,null);
  }
});
check("Changing a direct call input can block a helper at the same site",()=>{
  const g=graph(test(A),call(1,2,[1,C],[1]),test("arg2",{p:2}),
    put(B,"arg1",{p:2,guards:[3]}),test(B,{p:3}));
  for (const c of [0,1]) {
    const trace=g.ripple(1,{[A]:1,[B]:0,[C]:c});
    assert.equal(trace.effects.some(e=>e.id===5),!!c);
  }
});
