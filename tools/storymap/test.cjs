/* Run with a freshly generated Storymap HTML file. No browser dependencies. */
"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");
const {load,query} = require("./query.cjs");
const {Graph,STORY,readSave,evaluate,hex} = require("./engine.js");
const [file,bank] = process.argv.slice(2);
if (!file) throw Error("node test.cjs index.html [numbered-save-directory]");
const html = fs.readFileSync(file,"utf8");
const data = load(file);
const g = new Graph(data), rows=g.rows;
const fromProc = p => (g.byProc.get(p)||[]).map(id=>rows[id]);
const testIn = p => fromProc(p).find(x=>x.kind==="test");
const check = (label,fn) => { fn(); console.log("ok",label); };

check("storage, comparisons and arithmetic",()=>{
  assert.equal(evaluate(["!",0]),1);
  assert.equal(evaluate(["/",-7,2]),-3);
  assert.equal(evaluate([">>",-1,1]),2147483647);
  assert.equal(evaluate(["+",2147483647,1]),-2147483648);
  assert.equal(evaluate(["&&",0,STORY]),0);
  assert.equal(evaluate(["||",1,STORY]),1);
  assert.equal(evaluate(["==",STORY,0]),null);
  assert.equal(evaluate(["==","arg1",1],{},[1]),1);
  assert.equal(evaluate(["/",5,0]),null);
  assert.equal(evaluate(["?", "command"]),null);
});
check("all incoming call and reference links are reversible",()=>{
  for (const r of rows.slice(1)) {
    assert.equal(g.address.get(hex(r.at,8)),r.id);
    for (const e of r.edges) {
      assert(g.incoming.get(e.to).includes(e));
      assert(g.calls.get(r.p).includes(e));
    }
    for (const k of r.inputs) assert(g.reads.get(k).includes(r.id));
  }
});
const tested=testIn(3255), shutter=testIn(3529), scale=testIn(5737);
check("if, else, option block and computed condition remain distinct",()=>{
  assert(g.under.get(tested.id).some(i=>rows[i].kind==="trap"));
  assert(g.under.get(-tested.id).some(i=>rows[i].kind==="door"));
  const trapGuard=fromProc(tested.p).find(r=>r.trigger && r.kind==="test");
  assert.equal(g.gate(trapGuard.id,{}),null);
  assert.equal(rows[trapGuard.trigger].kind,"trap");
  assert.equal(g.gate(shutter.id,{}),null);
  assert.equal(shutter.inputs.length,3);
});
check("area setter specialization and switch exclusion",()=>{
  const call=fromProc(scale.p).find(r=>r.call===4932);
  const write=rows[call.effects[0].via];
  assert.equal(write.dest,scale.inputs[0]);
  assert.equal(call.effects[0].value,call.args[1]);
  assert.equal(g.available(write,{},call.args),true);
  assert(g.writes.get(write.dest).includes(call.id));
  const other=fromProc(4932).find(r=>r.dest && r.dest!==write.dest);
  assert.equal(g.available(other,{},call.args),false);
});
check("prior return blocks the town visit writer",()=>{
  const writer=fromProc(2566).find(r=>r.call===875);
  assert(writer.stops.length>0);
  assert.equal(g.available(writer,{[STORY]:writer.args[0]}),false);
  assert.equal(g.available(writer,{[STORY]:writer.args[0]-1}),null);
});
check("shared route, typed finish callback and director steps",()=>{
  const set=g.beats.get(56).sets[0];
  const paths=g.routes(set,{}).paths;
  assert.deepEqual(new Set(paths.map(p=>rows[p.steps[0].id].p)),new Set([3243,3254]));
  for (const {steps} of paths) {
    assert(steps.some(e=>e.kind==="on finish" && rows[e.id].event===28));
    assert.equal(steps.at(-1).id,set);
  }
  assert(g.events.get(28).some(i=>rows[i].edges.some(e=>e.kind==="director")));
  assert(g.downstream(tested.id).effects.some(e=>e.id===set));
});
check("counterfactual plans are re-evaluable",()=>{
  const base=data.bank[0]?.values||{};
  for (const r of [tested,shutter,scale]) {
    const target=g.gate(r.id,base)!==true;
    const plans=g.solve(r.id,base,target);
    assert(plans.length);
    for (const patch of plans) assert.equal(g.gate(r.id,{...base,...patch}),target);
  }
});
if (bank) check("independent EEPROM readers agree on every indexed input",()=>{
  assert(data.bank.length>0);
  for (const s of data.bank) {
    const raw=fs.readFileSync(path.join(bank,s.id+".sav"));
    const decoded=readSave(raw,data);
    const {id,...expected}=s;
    assert.deepEqual(decoded[0],expected);
    // Damage each vars region in memory only. One bad copy must not poison the other.
    const region=copy=>data.layout.copies[copy].vars*8;
    raw[region("A")]^=1;
    if (decoded.some(x=>x.copy==="B")) assert.equal(readSave(raw,data)[0].copy,"B");
    raw[region("B")]^=1;
    assert.throws(()=>readSave(raw,data),/checksums/);
    assert.throws(()=>readSave(raw.subarray(1),data),/8 KiB/);
  }
});
const a=data.bank.find(s=>s.values[STORY]===55), b=data.bank.find(s=>s.values[STORY]===58);
if (a && b) check("real snapshots, write propagation and checkpoint ranking",()=>{
  const changes=g.compare(a.values,b.values);
  assert(changes.changed.includes(STORY));
  assert(changes.flipped.includes(tested.id));
  assert(g.drivers(tested.id,a.values,b.values).some(x=>x.key===STORY && x.sufficient));
  assert.equal(g.compare(a.values,a.values).flipped.length,0);
  const route=g.routes(g.beats.get(56).sets[0],b.values).paths.find(x=>rows[x.steps[0].id].p===a.scene);
  if (route) assert.equal(g.checkpoints(route,b.values)[0].blocked,0);
  const trace=g.ripple(tested.id,a.values);
  assert(trace.effects.some(x=>x.path.some(s=>s.link==="state" && s.dest===STORY)));
  const quiz=g.ripple(scale.id,a.values);
  if (a.values[scale.inputs[0]]===0) {
    assert(quiz.effects.some(x=>rows[x.id].family==="slime" && x.links>0));
  }
  console.log("  changed",changes.changed.length,"flips",changes.flipped.length,"unresolved",changes.unknown.length);
});
check("Town visits and all native output sites use the correct direction",()=>{
  const town=fromProc(2566).find(r=>r.key===0x7935);
  assert.equal(town.outputs.length,10);
  assert.deepEqual(town.effects.map(e=>e.value),town.args.slice(2));
  assert.deepEqual(town.outputs,Array.from({length:10},(_,i)=>"r700:0x"+(0x2a1+i).toString(16)+":t2"));
  const native=rows.filter(r=>r?.outputs);
  assert.equal(native.length,84);
  for (const r of native) {
    for (const e of r.effects) {
      assert(g.writes.get(e.dest).includes(r.id));
      assert(!g.reads.get(e.dest)?.includes(r.id));
      if (r.key!==0x7935) assert.equal(e.value,null);
      if (data.fields[e.dest].outputOnly) assert(data.bank.every(s=>!(e.dest in s.values)));
    }
  }
});
check("Trap registration in scene 2759 leaves event argument 3 unknown",()=>{
  const call=fromProc(1087).find(r=>r.trigger && r.call===1088);
  const route=g.routes(call.id,{},120).paths.find(p=>rows[p.steps[0].id].p===2759);
  assert.deepEqual(route.steps.map(s=>rows[s.id].p),[2759,2762,1087]);
  assert.equal(route.steps.at(-1).args[2],0);
  assert.deepEqual(rows[call.guards[0]].expr,["==","arg3",0xdd2]);
  assert.equal(route.steps.at(-1).guarded,null);
  assert.equal(route.blocked,0);
});
check("Candle conjunction and quiz-to-monster witness work without a bank",()=>{
  const [closed,left,right]=shutter.inputs;
  const base={[closed]:0,[left]:0,[right]:0};
  assert.deepEqual(g.solve(shutter.id,base),[{[left]:1,[right]:1}]);
  const key=scale.inputs[0];
  const trace=g.ripple(scale.id,{[key]:0});
  assert(trace.effects.some(e=>rows[e.id].family==="slime" && e.path.some(h=>
    h.link==="state" && rows[h.id].p===5752 && rows[h.via]?.p===4932 && h.dest===key && h.value===2)));
});

check("Read-only queries agree with the packaged index",()=>{
  assert.equal(query(g).tests,g.gates.length);
  const [town]=query(g,"proc","2566");
  assert.equal(town.possibleWrites.length,10);
  assert(query(g,"field",town.possibleWrites[1]).possibleWriters.some(w=>w.at===town.at));
  const call=fromProc(1087).find(r=>r.trigger && r.call===1088);
  const routes=query(g,"routes",hex(call.at,8));
  assert(routes.examples.some(e=>e.steps[0].proc===2759 && e.blocked===0));
  assert.throws(()=>query(g,"field","bad"),/Unknown typed field/);
  assert.throws(()=>query(g,"proc","constructor"),/Unknown procedure/);
  assert.throws(()=>query(g,"trace","unknown","0"),/Unknown packet/);
  assert.throws(()=>query(g,"compare","bad","0"),/Unknown checkpoint/);
  if (a && b) {
    const result=query(g,"compare",a.id,b.id);
    assert.equal(result.flipped.length,g.compare(a.values,b.values).flipped.length);
    const trace=query(g,"trace",hex(tested.at,8),a.id);
    assert(trace.possibleEffects.some(e=>e.trail.some(h=>h.field===STORY && h.after===56)));
  }
});

// Run only the checked-in scripts. Refuse stale or modified inline code before
// giving the packaged app a minimal, nonvisual DOM and the real gzip payload.
async function smoke() {
  const scripts=[...html.matchAll(/<script[^>]*>([\s\S]*?)<\/script>/g)].map(m=>m[1]);
  assert.equal(scripts.length,3);
  for (const [i,name] of ["engine.js","app.js"].entries()) {
    assert.equal(scripts[i+1],fs.readFileSync(path.join(__dirname,name),"utf8"),"Regenerate the offline page");
  }
  const noop=()=>{};
  const mock=()=>({addEventListener:noop,focus:noop,setAttribute:noop,querySelector:noop,innerHTML:""});
  const elements={payload:{textContent:scripts[0]}};
  const events={};
  const document={
    getElementById:id=>elements[id]??=mock(),querySelector:mock,
    addEventListener:(name,fn)=>{events[name]=fn;}
  };
  const location={hash:""};
  const context=vm.createContext({document,window:{scrollTo:noop,addEventListener:noop},
    location,console,Blob,Response,DecompressionStream,atob,Uint8Array,setTimeout:noop,clearTimeout:noop});
  const run=code=>vm.runInContext(code,context);
  run(scripts[1]);
  await run(scripts[2]);
  assert.match(elements.main.innerHTML,/Branch decision/);
  const open=dest=>{
    location.hash="#"+dest;
    run("navigate()");
    assert.doesNotMatch(elements.main.innerHTML,/Unknown destination|\[object Object\]/);
    return elements.main.innerHTML;
  };
  assert.equal(run("find('flag','field').some(x=>dynamic(x.id))"),true);
  assert.equal(run("library.filter(x=>x.kind==='field' && dynamic(x.id)).every(x=>x.label.includes('[i]'))"),true);
  const examples=run("examples.map(e=>e[0])");
  for (const dest of [...examples,...run("categories.map(c=>'browse/'+c[0])"),
    "compare","scene/3254","event/28","actor/31029","field/"+STORY]) open(dest);
  const town=fromProc(2566).find(r=>r.outputs);
  assert.match(open("site/"+hex(town.at,8)),/Native writes/);
  assert.match(open("field/"+town.outputs[1]),/What could set it/);
  const bulk=rows.find(r=>r?.outputs?.length>100);
  assert.match(open("site/"+hex(bulk.at,8)),/data-action="page"/);
  assert.match(open("field/"+Object.keys(data.fields).find(k=>data.fields[k].outputOnly)),/Bulk output/);
  if (!data.bank.length) {
    assert.match(examples[2],/\/B$/);
    open(examples[2]);
    const click=action=>events.click({target:{closest:sel=>sel==="[data-action]"?{dataset:{action,value:"0"}}:null}});
    click("apply");
    assert.equal(run("traceModel.some(e=>R[e.id].family==='slime')"),true);
    click("reset");
    assert.equal(run("traceModel.length"),0);
  }
  console.log("ok packaged scripts, offline boot, case studies, categories and native navigation");
}
smoke().catch(error=>{ console.error(error); process.exitCode=1; });
