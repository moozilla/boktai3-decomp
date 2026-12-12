'use strict';
// Standalone synthetic fixtures. No renderer, game, runner or build.
const assert = require('node:assert/strict');
const F = require('../engine.js');
let failed = 0;
function check(label, fn) {
  try { fn(); console.log('PASS ' + label); }
  catch(e) { console.log('FAIL ' + label + ' — ' + e.message.split('\n')[0]); failed++; }
}
const fn = (addr, name, more={}) => ({addr,name,hits:[0],file:'src/demo.c',
  size:8,trace:parseInt(addr,16),kind:'none',...more});
const target = () => fn('08001000','Probe');
function row(extra={}) {
  return {id:'staged/XXXX',kind:'staged-on-both',status:'pass',traces:1,rom:'match',
    end:7,credit:'yes: outcome:staged-task-v1',observer:{samples:[{tick:3}]},...extra};
}
function db(r=row(), functions=[target()], shims=[]) {
  return F.create({recipes:[r], functions, shims, ram:{}});
}
function sample(r, first=2, rom={}) {
  return {[r.id]:{status:'pass',kind:r.kind,polls:8,firstTicks:[[0x08001000,first]],
    rom:{status:'match',projection:'portcov-v3',through:7,entries:[0x08001000],
      reviewed:['outcome:staged-task-v1'],control:{status:'match',outcome:'fails'},close:3,...rom}}};
}
for (const tick of [3,4]) check('staged close 3, entry '+tick, () => {
  const r=row(), d=db(r);
  d.attach(sample(r,tick),'synthetic');
  assert.equal(d.plan(d.funcs).covered,tick===3 ? 1 : 0);
});
for (const [name, extra] of [
  ['omitted close',{close:undefined}], ['changed close',{close:7}],
  ['missing review',{reviewed:[]}], ['different observer',{reviewed:['outcome:staged-room-v1']}],
  ['missing control',{control:undefined}], ['omitted control holds',{control:{status:'match',outcome:'holds'},reviewed:[],close:undefined,outcomeRejected:'held'}]
]) check('no promotion with '+name, () => {
  const r=row(), d=db(r);
  try { d.attach(sample(r, name.includes('close') ? 6 : 2, extra),'synthetic'); }
  catch (error) { if (/review|control|credit|close|inventory|coverage|mismatch|disagree|observation/i.test(error.message)) return; throw error; }
  assert.equal(d.plan(d.funcs).covered,0);
});
check('unmeasured hang can coexist with successful baseline', () => {
  const r=row(), h=row({id:'actor/TEST',kind:'port-only',status:'hang',traces:0,rom:'unavailable',end:null,credit:'—'});
  const d=F.create({recipes:[r,h], functions:[target()], shims:[], ram:{}});
  d.attach({...sample(r),[h.id]:{kind:null,status:'hang',firstTicks:null,rom:null}},'synthetic');
  assert.equal(d.plan(d.funcs).covered,1); assert.ok(!h.run);
});
check('manifest archive drift must be visible', () => {
  const r=row({id:'auto/demo',kind:'play',observer:undefined,sha:'a'.repeat(64),credit:'yes: expectedOutcome'});
  const d=db(r,[fn('08001000','Probe',{witness:0,close:7})]);
  const p=d.plan(d.funcs);
  const data=sample(r,1,{close:undefined,reviewed:['expectedOutcome'],control:undefined});
  data[r.id].controls={status:'pass'};
  assert.equal(d.compare(p,data)[0].checks[0].status,'both');
  r.sha='b'.repeat(64);
  let result;
  try { result=d.compare(p,data); }
  catch(e) { if (/archive|sha|recipe|changed/i.test(e.message)) return; throw e; }
  assert.ok(result[0].error || !result[0].match);
});
check('replacement entry does not become an original hit', () => {
  const r=row({traces:2}), d=db(r,[target()],[{trace:0x08010000}]);
  const data=sample(r); data[r.id].firstTicks.push([0x08010000,0]);
  d.attach(data,'synthetic'); assert.equal(r.run.first.size,1);
});
check('linked review excluded from default policy', () => {
  const r=row({kind:F.PEER,linkCredited:['Probe']}), d=db(r);
  assert.equal(d.plan(d.funcs).covered,0);
  assert.equal(d.plan(d.funcs,{policy:'linked'}).covered,1);
});
check('notShown excluded even when both entered', () => {
  const r=row({notShown:['Probe']}), d=db(r);
  d.attach(sample(r),'synthetic'); assert.equal(d.plan(d.funcs).covered,0);
});
check('targeted conformance alone can satisfy the reviewed source', () => {
  const r=row({id:'auto/demo',kind:'play',credit:'yes: conformance:example'}), d=db(r);
  const data=sample(r,5,{reviewed:[],close:undefined,control:undefined});
  data[r.id].conformance={observer:'example',status:'pass'};
  d.attach(data,'synthetic');
  assert.equal(d.plan(d.funcs).covered,1);
});
check('wrong conformance cannot substitute for advertised observer', () => {
  const r=row({id:'auto/demo',kind:'play',credit:'yes: conformance:example'}), d=db(r);
  const data=sample(r,5,{reviewed:[],close:undefined,control:undefined});
  data[r.id].conformance={observer:'other',status:'pass'};
  assert.throws(()=>d.attach(data,'synthetic'));
});
check('successful row with absent measurements is refused', () => {
  const r=row(),d=db(r),data=sample(r);data[r.id].firstTicks=null;
  assert.throws(()=>d.attach(data,'synthetic'));
});
check('tick zero cannot produce a two-poll prefix', () => {
  const r=row({id:'auto/demo',kind:'play',archive:'{}',frames:4,movie:{skipPollFrames:[]}});
  assert.throws(()=>F.command([r],0));
  assert.match(F.command([r],1),/--through-tick 1$/);
});
check('changed planned interval is reported', () => {
  const r=row(),d=db(r,[fn('08001000','Probe',{witness:0,close:3})]);
  const p=d.plan(d.funcs);
  p.suite[0].polls=10;
  let result;
  try { result=d.compare(p,sample(r)); }
  catch(e) { if (/poll|changed|interval|manifest/i.test(e.message)) return; throw e; }
  assert.ok(result[0].error || result[0].end!==result[0].expectedEnd);
});

check('one hunk can delete in one function and add in another', () => {
  const a=fn('08001000','Old',{line:1,endLine:3}), b=fn('08001010','New',{line:4,endLine:7});
  const d=db(row(),[a,b]);
  const diff=['--- a/src/demo.c','+++ b/src/demo.c','@@ -1,7 +1,7 @@',
    ' void Old(void)',' {','-    m();',' }',' void New(void)',' {','+    n();',' }'].join('\n');
  assert.deepEqual(d.resolve(diff).targets.map(f=>f.name).sort(),['New','Old']);
});
check('ordered filter rejects equal first ticks', () => {
  const r=row({traces:2}),a=target(),b=fn('08001010','Later');
  const d=db(r,[a,b]), data=sample(r);
  data[r.id].firstTicks.push([b.trace,2]); data[r.id].rom.entries.push(b.trace);
  d.attach(data,'synthetic');
  assert.equal(d.together([a,b],{ordered:true}).length,0);
});


check('recorder names survive punctuation and case folding', () => {
  const ids=['auto/a.b','auto/a-b','auto/a_b','auto/A-b'];
  const names=ids.map(id=>F.slug({id}).toLowerCase());
  assert.equal(new Set(names).size,ids.length);
});
check('a withheld function cannot inherit ledger status from stale inputs', () => {
  const r=row({notShown:['Probe']});
  let d;
  try { d=db(r,[fn('08001000','Probe',{witness:0,close:3})]); }
  catch(e) { if (/witness|inconsistent|withheld/i.test(e.message)) return; throw e; }
  assert.equal(d.plan(d.funcs).covered,0);
});
check('archived expectedOutcome requires passing controls', () => {
  const r=row({id:'auto/test',kind:'play',credit:'yes: expectedOutcome'});
  const d=db(r), data=sample(r,2,{reviewed:['expectedOutcome'],control:undefined,close:undefined});
  assert.throws(()=>d.attach(data,'synthetic'));
  data[r.id].controls={status:'pass'}; d.attach(data,'synthetic');
  assert.equal(d.plan(d.funcs).covered,1);
});
check('one failed row cannot leak earlier timing', () => {
  const r=row(),d=db(r);
  assert.throws(()=>d.attach({...sample(r),'staged/MISSING':{}},'synthetic'));
  assert.equal(d.timed.length,0); assert.equal(r.run,undefined);
});
check('archived stageWitness needs both observed outcomes', () => {
  const movie={keyRuns:[[0,8]],commands:[{afterTick:1}],
    stageWitness:{closeTick:7,before:{value:0},after:{value:1},without:{value:0}}};
  const r=row({id:'auto/scenario',movie,credit:'yes: stageWitness'}), d=db(r);
  const before={tick:1,value:0};
  const data=sample(r,2,{reviewed:['stageWitness'],close:undefined,
    witness:{before,after:{tick:7,value:1}},control:{before,after:{tick:7,value:0}}});
  data[r.id].controls={status:'pass'};
  d.attach(data,'synthetic');
  const plan=d.plan(d.funcs);
  assert.equal(plan.covered,1);
  data[r.id].rom.control.after.value=1;
  assert.throws(()=>d.attach(data,'synthetic'),/reviewed interval/);
  assert.match(d.compare(plan,data)[0].error,/control/);
});
check('a forged conformance label cannot replace targeted results', () => {
  const r=row({id:'auto/demo',kind:'play',credit:'yes: conformance:example'}), d=db(r);
  assert.throws(()=>d.attach(sample(r,2,{reviewed:['conformance:example'],close:undefined})));
});
check('a post-poll tail entry has no matching ROM tick', () => {
  const r=row(), d=db(r);
  d.attach(sample(r,8,{entries:[]}));
  assert.equal(d.plan(d.funcs).covered,0);
  assert.throws(()=>d.attach(sample(r,9,{entries:[]})),/past run/);
});
check('an unexpected measurement on a hang aborts import', () => {
  const r=row(), h=row({id:'actor/TEST',kind:'port-only',status:'hang',traces:0,rom:'unavailable',end:null,credit:'—'});
  const d=F.create({recipes:[r,h], functions:[target()], shims:[], ram:{}});
  assert.throws(()=>d.attach({...sample(r),[h.id]:{status:'hang',firstTicks:null,polls:2}}));
  assert.equal(d.timed.length,0);
});
check('a stale staged ledger cutoff is refused before timing import', () => {
  assert.throws(()=>db(row(),[fn('08001000','Probe',{witness:0,close:7})]),/witness/);
});
check('changed manifest kind, source and target are rejected', () => {
  const r=row({path:'demo.js'}), d=db(r,[fn('08001000','Probe',{witness:0,close:3})]);
  for (const change of [{path:'other.js'},{kind:'play'},{targets:[]}]) {
    const plan=d.plan(d.funcs);
    Object.assign(plan.suite[0],change);
    assert.throws(()=>d.compare(plan,sample(r)),/changed/);
  }
});
check('a truncated plan cannot pass by comparing fewer targets', () => {
  const r=row(), d=db(r,[fn('08001000','Probe',{witness:0,close:3})]);
  const plan=d.plan(d.funcs);
  plan.suite.length=0;
  assert.throws(()=>d.compare(plan,sample(r)),/manifest/);
});
check('invalid poll metadata is rejected during comparison', () => {
  const r=row(), d=db(r,[fn('08001000','Probe',{witness:0,close:3})]);
  assert.throws(()=>d.compare(d.plan(d.funcs),sample(r,2,{through:'7'})),/invalid poll/);
});
process.exitCode = failed ? 1 : 0;
