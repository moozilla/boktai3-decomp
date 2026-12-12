// Exercise the real proxy and task scheduler on tiny synthetic buffers.
// Inject the file reader and game session. No ROM or port build required.
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL, fileURLToPath } from 'node:url';
import { createHash } from 'node:crypto';
import assert from 'node:assert/strict';
import { validatePlan, pad, buttons } from '../plan.mjs';
import { classify, compare, certificate } from '../analysis.mjs';
import { bindWatches } from '../fields.mjs';
import { examples } from '../examples.mjs';
import { runExperiment as run } from '../experiment.mjs';
import { validateBook } from '../validate.mjs';
import { render } from '../report.mjs';

const root = process.argv[2] ?? fileURLToPath(new URL('../../../', import.meta.url));
const { createGame, keyMask } = await import(pathToFileURL(path.resolve(root, 'port/agent/gameapi.mjs')));
const runExperiment = (opts, plan, replay) => run(opts, plan, replay, { input, openSession });

const u16 = {k:'int',size:2,signed:false};
const db = {types:{u16},globals:{counter:{addr:16,type:'u16'},zero:{addr:24,type:'u16'}}};
const fakeGame = (types,memory) => createGame({types,memory,refresh(){},
  exports:{port_hook_state:()=>0,port_hook_flags:()=>0}});
let movie = {movie:[null,0,2],solar:[[1,175],[3,145]]}, stamp='first', drift=0;
const input = {
  readFileSync(file){
    if(file==='pilot') return JSON.stringify(movie);
    if(file.endsWith('trace.json')) return JSON.stringify({wasm_sha256:createHash('sha256').update('fixture').digest('hex')});
    if(file.endsWith('types.json')) return JSON.stringify({stamp,...db});
    return 'fixture';
  },
  statSync(){return {size:8192}},
};
let observed, delayedSave = false;
function openSession(opts) {
  observed=opts;
  const memory={buffer:new ArrayBuffer(64)}, data=new DataView(memory.buffer);
  const g=fakeGame(structuredClone(db),memory);
  let restores=0;
  const prefix=opts.movie ?? [];
  if(!opts.movie) {
    g.$={gPlayers:[null],gGameState:{flag86E:0},counter:0};
    g.lib.activeMenu=()=>({name:'GameStart_Update',view:{selection:delayedSave ? 0 : 1},spec:{ready:()=>true,decide:()=>'a'}});
  }
  const s={
    types:{stamp,...structuredClone(db)}, frame:prefix.length, movie:prefix.slice(), solarLog:opts.solarLog??[],
    snapshot(){return {frame:s.frame,sp:1,value:g.$.counter}},
    restore(snap){
      restores++;
      s.movie.length=s.frame=snap.frame;
      g.syncFrame(s.frame);
      data.setUint16(16,snap.value,true);
    },
    run(gen,{atBoundary}){
      assert.equal(atBoundary,true);
      opts.onFrame(s.frame);
      const task=g.spawn(()=>gen(g,s));
      let keys=g.currentKeys();
      const fork=s.frame;
      while(!task.done){
        if (!opts.movie && keys === 1 && !g.$.gPlayers[0]) {
          if (!g.$.gGameState.flag86E) throw new Error('Confirmed New Game');
          g.$.gPlayers[0] = {};
        }
        s.movie[s.frame++]=keys;
        data.setUint16(16,restores===drift && drift && s.frame===fork+1 ? 7 : keys,true);
        if (!opts.movie && delayedSave && s.frame === 9) g.$.gGameState.flag86E = 1;
        opts.onFrame(s.frame);
        keys=g.frame(s.frame);
      }
      if(task.error) throw task.error;
      return task.result;
    },
  };
  return s;
}
const opts={root:'.',movie:'pilot',at:3,budget:500};
const p={title:'Synthetic',frames:4,x:{label:'X',values:[2,3]},y:{label:'Y',values:[null]},
  steps:[{at:'x',keys:['A']}],watch:{value:'counter'},group:[{field:'value',op:'end'}]};
let failures=0;
async function check(label,fn){
  try {await fn(); console.log('PASS',label)}
  catch(e){failures++; console.log('FAIL',label,e.message.slice(0,180))}
}
await check('all ten buttons, examples and edge alignment',async()=>{
  for(const b of buttons) assert.equal(pad([{at:0,frames:1,keys:[b]}],1)[0],keyMask(b));
  for(const ex of Object.values(examples)) {
    const d=validatePlan(ex);
    assert.deepEqual(d.control,[{at:0,frames:1,keys:['B']}]);
    assert.equal(new Set(d.grid.map(e=>pad(e,ex.frames).join(','))).size,d.grid.length);
  }
  const b=await runExperiment(opts,p);
  assert.equal(b.fork.frame,3);
  assert.deepEqual(observed.movie,[0,0,2]);
  assert.deepEqual(observed.solarLog,[[1,175]]);
  assert.equal(compare(b,b.control,b.grid[0])[0].first,3);
  assert.equal(compare(b,b.control,b.grid[1])[0].first,4);
  await runExperiment(opts,p,certificate(b,b.grid[0]));
});
await check('aliased masks preserve the shortest event list and its omissions',async()=>{
  const q={...p,x:{label:'X',values:[['A'],['A','B']]},y:{label:'Y',values:[['B'],null]},
    steps:[{at:0,keys:'x'},{at:0,keys:'y'}],group:[{field:'value',op:'max'}]};
  const b=await runExperiment(opts,q);
  const winner=classify(b).buckets.find(v=>v.key==='[3]');
  assert.equal(winner.best,3,'cell 3 uses one chord, cell 0 uses two steps');
  assert.equal(b.runs[b.grid[3]].events.length,1);
  assert.equal(b.proofs.find(v=>v.id===b.grid[3]).variants.length,1);
});
await check('reject divergence before the first changed input on a non-focus branch',async()=>{
  drift=1;
  try {await assert.rejects(runExperiment(opts,p),/prefix|before|drift/i)}
  finally {drift=0}
});
await check('reject timestamp wrapping the unsigned 32-bit RTC',async()=>{
  assert.throws(()=>validatePlan({...p,time:'2106-02-07T06:28:16Z'}));
});
await check('replay survives only the types cache stamp changing',async()=>{
  const b=await runExperiment(opts,p);
  stamp='second';
  try {await runExperiment(opts,p,certificate(b,b.grid[0]))}
  finally {stamp='first'}
});
await check('non-null non-view pointers must not be counted as absent',()=>{
  const types={types:{u16},globals:{obj:{addr:8,type:{k:'ptr',to:{k:'struct',size:2,fields:[{name:'code',off:0,type:'u16'}]}}}}};
  const memory={buffer:new ArrayBuffer(32)}, g=fakeGame(types,memory);
  const [watch]=bindWatches(types,{code:'obj.code'});
  assert.equal(watch.read(g.$),null);
  new DataView(memory.buffer).setUint32(8,1,true);
  assert.throws(()=>watch.read(g.$));
});

await check('layout change still prevents replay',async()=>{
  const b=await runExperiment(opts,p);
  db.globals.counter.addr=18;
  try {await assert.rejects(runExperiment(opts,p,certificate(b,b.grid[0])),/type/i)}
  finally {db.globals.counter.addr=16}
});
await check('omitting a default hold cannot silently turn A into verified idle',async()=>{
  const b=await runExperiment(opts,p);
  const r=certificate(b,b.control);
  r.events=[{at:3,keys:['A']}];
  const expanded=validatePlan({...p,steps:r.events}).grid[0];
  assert.deepEqual(pad(expanded,4),[0,0,0,1]);
  await assert.rejects(runExperiment(opts,p,r),/mismatch|event|hold|duration|frame|replay/i);
});
await check('no idle omission proof and no alias overcount',async()=>{
  const q={...p,x:{label:'X',values:[null,1,2]},steps:[{at:'x',keys:[]}]};
  const b=await runExperiment(opts,q);
  assert.equal(new Set(b.grid).size,1);
  assert.deepEqual(b.proofs,[]);
});
await check('signed values, enum width, arrays, anonymous member and bitfield',()=>{
  const memory={buffer:new ArrayBuffer(64)}, d=new DataView(memory.buffer);
  const t={types:{u16,s16:{k:'int',size:2,signed:true},word:{k:'typedef',to:'s16'}},
    globals:{a:{addr:8,type:{k:'array',n:2,of:{k:'struct',size:8,fields:[
      {name:'s',off:0,type:'word'}, {name:'e',off:2,type:{k:'enum',size:1,signed:false}},
      {name:'',off:4,type:{k:'union',size:4,fields:[{name:'b',off:0,type:'u16',bits:3,bit:6}]}}
    ]}}}}};
  d.setInt16(16,-229,true);d.setUint8(18,243);d.setUint16(20,5<<6,true);
  const g=fakeGame(t,memory);
  assert.deepEqual(bindWatches(t,{s:'a[1].s',e:'a[1].e',b:'a[1].b'}).map(w=>w.read(g.$)),[-229,243,5]);
  assert.throws(()=>bindWatches(t,{x:'a[2].s'}));
});
await check('settle, fixed prefix and final hold use separate slots',async()=>{
  const q={...p,settle:2,prefix:[{keys:['B'],frames:1}]};
  const b=await runExperiment(opts,q);
  assert.equal(b.fork.frame,6);
  assert.deepEqual(b.columns[b.runs[b.grid[1]].trace[0]],[0,2,1,0,4,1]);
  await runExperiment(opts,q,certificate(b,b.grid[1]));
});
await check('numeric measure keys cannot pass validation and then fail lookup',()=>{
  assert.throws(()=>validatePlan({...p,watch:{1:'counter'},group:[{field:1,op:'end'}]}));
});

const ordered = obj => JSON.parse(JSON.stringify(obj, (_,v)=>v && typeof v==='object' && !Array.isArray(v)
  ? Object.fromEntries(Object.keys(v).sort().map(k=>[k,v[k]])) : v));
await check('sorted JSON cannot relabel the positional watches',async()=>{
  const q={...p,watch:{Z:'counter',A:'zero'},group:[{field:'Z',op:'end'}]};
  const original=await runExperiment(opts,q);
  assert.equal(classify(validateBook(original)).buckets.length,2);
  assert.ok(render(original).includes('application/json'));
  const sorted=ordered(original);
  const checked=validateBook(sorted);
  assert.equal(classify(checked).buckets.length,2,'sorting keys collapsed two outcome groups to one');
});
await check('reordered fork keys do not invalidate a valid replay',async()=>{
  const b=await runExperiment(opts,p);
  await runExperiment(opts,p,ordered(certificate(b,b.grid[1])));
});
await check('edited early divergence cannot be rerendered as a verified report',async()=>{
  const b=await runExperiment(opts,p);
  validateBook(b);
  b.runs[b.grid[0]].trace=[b.columns.push([0,0,1,7,2,0,3,1,4,0])-1];
  assert.throws(()=>validateBook(b),/drift|prefix|before/i);
});

await check('no Continue slot must not select New Game',async()=>{
  await assert.rejects(runExperiment({root:'.',budget:20},p),/continue|battery/i);
});
await check('independent control plans have both margins and unique streams',()=>{
  for(const [file,n,mask] of [['movement-control',30,16],['combo-control',100,2]]){
    const q=JSON.parse(fs.readFileSync(new URL('../plans/'+file+'.json',import.meta.url),'utf8'));
    const {grid,control}=validatePlan(q), w=q.x.values.length;
    const masks=grid.map(e=>pad(e,q.frames));
    assert.equal(new Set(masks.map(m=>m.join(','))).size,n);
    assert.deepEqual(grid[0],control);
    for(let i=0;i<n;i++){
      const x=i%w, y=i-x;
      assert.deepEqual(masks[i],masks[x].map((v,t)=>v|masks[y][t]));
      if(x) assert.equal(masks[i][q.x.values[x]],mask);
    }
  }
});

await check('explicit movie cut can replay with its stored slot count',async()=>{
  const b=await runExperiment({...opts,at:2},p);
  const record=certificate(b,b.grid[0]);
  assert.equal(record.info.movieFrames,2);
  await runExperiment({...opts,at:undefined},p,record);
  await assert.rejects(runExperiment({...opts,at:1},p,record),/mismatch/i);
});
await check('movie time is UTC and exact at the cartridge resolution',async()=>{
  for(const time of ['2000-01-01T00:00:00Z','2099-12-31T23:59:59.000Z'])
    validatePlan({...p,time});
  try{
    for(const time of ['2025-11-13T12:00:00','2025-02-30T00:00:00Z','2025-11-13T11:00:00.900Z']){
      movie.time=time;
      await assert.rejects(runExperiment(opts,p),/time|RTC|UTC/i);
    }
  } finally {delete movie.time}
});
await check('different controls cannot hide drift between two non-control streams',async()=>{
  const q={...p,y:{label:'button',values:[['B']]},steps:[{at:0,keys:'y'},...p.steps]};
  const b=await runExperiment(opts,q);
  b.runs[b.grid[0]].trace=[b.columns.push([0,0,1,2,2,7,3,1,4,0])-1];
  assert.throws(()=>validateBook(b),/drift|prefix|before/i);
});
await check('unsupported Pilot timing and a changed solar prefix are rejected',async()=>{
  try {
    movie.clock='running';
    await assert.rejects(runExperiment(opts,p),/Pilot|clock/i);
    delete movie.clock;
    const b=await runExperiment(opts,p);
    movie.solar[0][1]++;
    await assert.rejects(runExperiment(opts,p,certificate(b,b.grid[1])),/fork|prefix/i);
  } finally {delete movie.clock;movie.solar[0][1]=175}
});

await check('a menu visible during save loading waits for Continue', async () => {
  delayedSave = true;
  try {
    const b = await runExperiment({ root: '.', budget: 100 }, p);
    assert.ok(b.fork.frame > 9);
  } finally { delayedSave = false; }
});

await check('column order is required and checked for multi-watch results and replays', async () => {
  const q = { ...p, watch: { Z: 'counter', A: 'zero' }, group: [{ field: 'Z', op: 'end' }] };
  const b = await runExperiment(opts, q);
  const cert = ordered(certificate(b, b.grid[1]));
  await runExperiment(opts, cert.plan, cert);
  delete cert.watchOrder;
  await assert.rejects(runExperiment(opts, cert.plan, cert), /watch order/);
  for (const order of [undefined, [], [['Z', 'counter'], ['Z', 'counter']], [['Z', 'zero'], ['A', 'counter']]]) {
    assert.throws(() => validateBook({ ...b, watchOrder: order }), /watch/);
  }
  const damaged = certificate(b, b.grid[1]);
  damaged.trace.push([0, 7]);
  await assert.rejects(runExperiment(opts, q, damaged), /trace/);
});

await check('identical pad masks must agree through the last sample', async () => {
  const q = { ...p, x: { label: 'Buttons', values: [['B'], ['A', 'B']] },
    steps: [{ at: 0, keys: ['A'] }, { at: 0, keys: 'x' }] };
  const b = await runExperiment(opts, q);
  validateBook(b);
  b.runs[b.grid[0]].trace = [b.columns.push([0, 0, 1, 3, 2, 0, 4, 2]) - 1];
  assert.throws(() => validateBook(b), /drift/);
});

await check('preserve data containing HTML, template markers and reordered event keys', async () => {
  const note = '</script><i> & /*APP*/ /*DATA*/ $&';
  const b = await runExperiment(opts, { ...p, note });
  b.runs[b.grid[0]].events[0] = { keys: ['A'], frames: 1, at: 2 };
  const html = render(b);
  assert.equal(html.match(/<\/script>/g).length, 2);
  assert.equal(JSON.parse(html.match(/id="book">(.*?)<\/script>/s)[1]).plan.note, note);
  assert.throws(() => render({ ...b, distinct: '<i>' }), /distinct/);
});

await check('the session enforces the callback budget and cancellation', async () => {
  await assert.rejects(runExperiment({ ...opts, budget: 2 }, p), /budget/);
  await assert.rejects(runExperiment({ ...opts, checkStop() { throw new Error('cancelled'); } }, p), /cancelled/);
});

process.exitCode = failures ? 1 : 0;
