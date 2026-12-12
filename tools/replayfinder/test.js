// Read-only tests over a real generated snapshot. No runner imports or game data fixtures.
'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');
const zlib = require('node:zlib');
const vm = require('node:vm');
const F = require('./engine.js');
const root = process.argv[2] || path.resolve(__dirname,'../..');
const html = fs.readFileSync(process.argv[3],'utf8');
const raw = html.match(/octet-stream">([A-Za-z0-9+/=]+)<\/script>/)[1];
const data = JSON.parse(zlib.gunzipSync(Buffer.from(raw,'base64')));
const db = F.create(data);
const ok = label => console.log('PASS',label);
const text = file => fs.readFileSync(path.join(root,file),'utf8');
const get = name => db.names.get(name.toLowerCase());
const pair = [get('Skeleton_UpdateDefeat'),get('Player_AddExperience')];

function inventory() {
  const lines = text('coverage/ledger.tsv').trimEnd().split('\n').slice(1);
  assert.equal(lines.length,db.funcs.length);
  const outcomes=JSON.parse(text('tools/testbench/staged_outcomes.json')).outcomes;
  const audits=JSON.parse(text('tools/portcov/tests/outcome_audit_c.json'));
  const staged=JSON.parse(text('tools/testbench/catalog.json')).entries
    .filter(a=>a.role==='spawn' && !a.stageFixture && !a.key.startsWith('native:'))
    .map(a=>'staged/'+a.key);
  assert.deepEqual(db.recipes.filter(r=>r.id.startsWith('staged/')).map(r=>r.id).sort(),staged.sort());
  const slugs=db.recipes.map(r=>F.slug(r).toLowerCase());
  assert.equal(new Set(slugs).size,slugs.length);
  for (const id of staged) {
    const r=db.ids.get(id);
    assert.deepEqual(r.observer,outcomes[id.slice(7)] ?? null);
    assert.equal(r.judgment,audits[id]?.[0]);
    assert.deepEqual(r.notShown || [],audits[id]?.[2]?.notShown || []);
  }
  let hits=0, early=0;
  for (const [i,line] of lines.entries()) {
    const [addr,name,,,ids,witness] = line.split('\t'), f=db.funcs[i];
    assert.equal(f.addr,addr);
    assert.equal(db.address('0x'+addr),f);
    if (f.size>1) assert.equal(db.address('sub_'+(f.rom+1).toString(16)),f);
    assert.equal(get(name),f);
    assert.equal(f.hits.map(i=>db.recipes[i].id).join(','),ids);
    assert.equal(f.witness == null?'':db.recipes[f.witness].id+'@'+f.close,witness);
    if (witness) {
      const r=db.recipes[f.witness];
      assert.equal(db.routes(f)[0],r);
      const expected=r.id.startsWith('staged/') ? outcomes[r.id.slice(7)].samples.at(-1).tick : r.end;
      assert.equal(f.close,expected);
      if (expected<r.end) early++;
      assert.ok(!audits[r.id.replace(/^auto\//,'')]?.[2]?.notShown?.includes(name));
    }
    assert.ok(f.shim == null || !f.hits.length);
    hits+=f.hits.length;
  }
  for (const s of db.shims) assert.ok(!db.funcs.some(f=>f.trace===s.trace));
  assert.equal(db.resolve(pair.map(f=>f.name).join(', ')).targets.length,2);
  assert.equal(db.resolve('0x00000000').unknown.length,1);
  assert.equal(db.resolve(pair[0].file+':'+pair[0].line).targets[0].file,pair[0].file);
  assert.ok(db.search(pair[0].name)[0]===pair[0]);
  assert.ok(db.search(pair[0].refs[0]).includes(pair[0]));
  for (const f of db.funcs.filter(x=>x.aliases?.length))
    for (const alias of f.aliases) assert.equal(get(alias),f);
  ok(staged.length+' staged IDs, '+early+' early witnesses, all review cutoffs and exclusions');
  ok(db.funcs.length+' addresses, '+hits+' original entries, '+db.shims.length+' replacement IDs');
}

function recipes() {
  let exports=0, archives=0;
  for (const r of db.recipes) {
    const regex = new RegExp(F.command([r]).split("'")[1]);
    assert.deepEqual(db.recipes.filter(other=>regex.test(other.id)).map(x=>x.id),[r.id]);
    if (r.archive) {
      archives++;
      assert.equal(r.archive,text(r.path));
      assert.equal(r.sha,crypto.createHash('sha256').update(r.archive).digest('hex'));
    }
    if (r.movie?.skipPollFrames) {
      const skipped = new Set(r.movie.skipPollFrames);
      let t=0;
      for (let frame=0;frame<r.frames;frame++) {
        if (skipped.has(frame)) continue;
        if (frame%151===0 || frame===r.frames-1 || skipped.has(frame-1))
          assert.equal(F.frameAt(r,t),frame);
        t++;
      }
      assert.equal(F.frameAt(r,t),null);
    } else assert.equal(F.frameAt(r,0),null);
    assert.equal(F.frameAt(r,null),null);
    if (F.recorder(r).blocked) {
      assert.throws(()=>F.movieInput(r));
      continue;
    }
    exports++;
    const movie=F.movieInput(r);
    assert.ok(!r.movie.commands?.length && !r.movie.cablePeer && !r.movie.rtcFault);
    assert.equal(movie.frames,movie.movie.length);
    assert.ok(movie.save.endsWith(r.movie.save.sha256+'.sav'));
    let pos=0;
    for (const [k,n] of r.movie.keyRuns) {
      assert.equal(r.movie.keyRuns[F.atFrame(r,pos)][0],k);
      for (let j=0;j<n;j++) assert.equal(movie.movie[pos++],k);
    }
    assert.equal(movie.frames,pos);
  }
  ok(db.recipes.length+' anchored selectors, '+archives+' byte-identical archives, '+exports+' recorder streams');
}

function timing() {
  const untimed = db.funcs.find(f=>f.witness!=null && !db.recipes[f.witness].run);
  if (untimed) assert.equal(db.evidence(untimed,db.recipes[untimed.witness]).first,null);
  for (const r of db.timed) {
    const record=data.digest[r.id];
    const hits=new Map(record.firstTicks);
    for (const i of r.entered) {
      const f=db.funcs[i], e=db.evidence(f,r);
      assert.equal(e.first,hits.get(f.trace));
      if (e.withheld) assert.equal(e.grade,'raw');
      if (e.grade==='paired') {
        assert.ok(record.rom.entries.includes(f.rom));
        assert.ok(e.first<=e.close && F.credited(r));
      }
    }
  }
  if (db.timed.length) {
    const r=db.timed[0],d=data.digest[r.id];
    const hangs=db.recipes.filter(x=>x.status==='hang' && !x.traces);
    const skipped=Object.fromEntries(hangs.map(h=>[h.id,{status:h.status,kind:null,firstTicks:null,rom:null}]));
    assert.equal(db.attach({...skipped,[r.id]:d},data.digestHash),1);
    for (const h of hangs) assert.ok(!h.run);
    const current=r.run;
    const rejected={...d,rom:{...d.rom,outcomeRejected:true}};
    if (F.credited(r)) assert.throws(()=>db.attach({[r.id]:rejected}));
    const duplicate={...d,firstTicks:d.firstTicks.concat(d.firstTicks.slice(0,1))};
    assert.throws(()=>db.attach({[r.id]:duplicate}));
    assert.throws(()=>db.attach({[r.id]:{...d,firstTicks:d.firstTicks.slice(1)}}));
    assert.equal(current,r.run);
    const n=db.timed.length;
    db.attach(data.digest,data.digestHash);
    assert.equal(db.timed.length,n);
    const p=db.plan(db.funcs.filter(f=>f.timed),{timed:true});
    const checks=db.compare(p,data.digest);
    assert.ok(checks.length);
    assert.ok(checks.every(r=>r.checks.every(t=>t.status==='both' && t.delta===0)));
    assert.ok(db.compare(p,{}).every(r=>r.error));
  }
  const rows=db.together(pair,{ordered:true});
  for (const r of rows) assert.ok(r.sequence[0].first<r.sequence[1].first);
  const [f,g]=pair;
  const exclude=db.together([f],{avoid:[g]});
  assert.ok(exclude.every(row=>!g.hits.includes(db.ids.get(row.id).i)));
  const r=db.routes(f)[0];
  for (const c of db.controls(f,r)) {
    const alt=db.ids.get(c.id);
    assert.ok(!f.hits.includes(alt.i));
    assert.equal(r.movie.save.sha256,alt.movie.save.sha256);
    const left=F.movieInput(r).movie;
    const right=alt.movie.keyRuns.flatMap(([k,n])=>Array(n).fill(k));
    assert.equal(left.findIndex((k,i)=>right[i]!==k),c.frame);
  }
  ok('Timing gates, drift checks, ordered and exclusion queries, controller split');
}

function planning() {
  // Independently enumerate all possible unions for small real questions.
  const set=db.funcs.filter(f=>f.witness!=null);
  for (const start of [0,40,300,650,1900,3600,6900]) {
    const targets=set.slice(start,start+8);
    const costs=new Map([[0,0]]);
    for (const r of db.recipes) {
      let mask=0;
      targets.forEach((f,i)=>{
        if (f.hits.includes(r.i) && ['ledger','paired'].includes(db.grade(f,r))) mask|=1<<i;
      });
      if (!mask) continue;
      for (const [prior,value] of [...costs]) costs.set(prior|mask,
        Math.min(costs.get(prior|mask)??Infinity,value+r.end+1));
    }
    const p=db.plan(targets);
    assert.equal(p.method,'minimum');
    assert.equal(p.polls,costs.get((1<<targets.length)-1));
  }
  const all=db.plan(db.funcs);
  assert.equal(all.covered,all.suite.flatMap(s=>s.targets).length);
  assert.equal(new Set(all.suite.flatMap(s=>s.targets.map(t=>t.address))).size,all.covered);
  assert.equal(all.covered+all.gaps.length,db.funcs.length);
  const ids=all.suite.map(s=>s.id).sort();
  const re=new RegExp(all.command.split("'")[1]);
  assert.deepEqual(db.recipes.filter(r=>re.test(r.id)).map(r=>r.id).sort(),ids);
  const ledger=db.plan(db.funcs,{policy:'ledger'});
  assert.equal(ledger.covered,set.length);
  assert.ok(all.polls<=ledger.polls);
  const ordinary=db.plan(db.funcs,{play:true,budget:5000});
  assert.ok(ordinary.polls<=5000 && ordinary.suite.every(s=>s.kind==='play'));
  const peer=db.funcs.filter(f=>f.kind===F.PEER);
  assert.equal(db.plan(peer).covered,0);
  assert.equal(db.plan(peer,{policy:'linked'}).covered,peer.length);
  const missing=db.funcs.filter(f=>!f.hits.length);
  assert.equal(db.plan(missing,{policy:'entry',objective:'runs'}).covered,0);
  ok('Minimum costs, budgets, linked and gap policies. Full paired suite '+all.suite.length+
    ' runs / '+all.polls+' polls vs ledger '+ledger.suite.length+' / '+ledger.polls);
}

// Exercise the shipped scripts in a clean JS context with a minimal render
// target. This checks state transitions and markup, not visual layout.
async function ui() {
  const elements=new Map(), events={};
  const noop=()=>{};
  const canvas={scale:noop,fillRect:noop,fillText:noop,measureText:()=>({width:20})};
  function el(id) {
    if (!elements.has(id)) elements.set(id,{id,value:'',innerHTML:'',textContent:'',
      clientWidth:720,clientHeight:108,remove:noop,getContext:()=>canvas,
      classList:{toggle:noop},focus:noop,scrollIntoView:noop,showModal:noop,close:noop});
    return elements.get(id);
  }
  el('catalog').textContent=raw;
  const scripts=[...html.matchAll(/<script>([\s\S]*?)<\/script>/g)].map(m=>m[1]);
  assert.equal(scripts.length,2);
  const ctx=vm.createContext({atob,Blob,Response,DecompressionStream,URLSearchParams,console,
    innerWidth:1400,window:{addEventListener:noop,scrollTo:noop},location:{hash:''},
    history:{pushState:noop,replaceState:noop},
    document:{getElementById:el,addEventListener:(n,fn)=>{events[n]=fn;}}});
  const run=s=>vm.runInContext(s,ctx);
  for (const s of scripts) await run(s);
  assert.ok(el('view').innerHTML.includes(pair[0].name),el('view').innerHTML.slice(0,200));
  assert.ok(el('readout').innerHTML.includes('Frame'));
  run("action('tab','record')");
  assert.match(el('detail').innerHTML,/tools.recorder record/);
  run("action('tab','proof')");
  assert.match(el('detail').innerHTML,/Outcome checks/);
  run("action('tab','contrast')");
  assert.match(el('detail').innerHTML,/Same start/);
  run("action('open',db.funcs.find(f=>f.witness!=null && f.close<db.recipes[f.witness].end).i)");
  assert.match(el('view').innerHTML,/ROM coverage spans the full run/);
  run("action('open',db.funcs.find(f=>!f.hits.length).i)");
  assert.match(el('view').innerHTML,/No recorded scenario/);
  run("action('open',db.funcs.find(f=>f.hits.length && !db.recipes[f.hits[0]].movie).i)");
  run("action('suite');action('duo');action('shared')");
  assert.match(el('sharedList').innerHTML,/shared runs/);
  run("action('example')");
  assert.match(el('view').innerHTML,/Copy suite command/);
  el('q').value='0x'+pair[0].addr;
  el('q').oninput();
  events.keydown({target:el('q'),key:'Enter'});
  assert.match(el('view').innerHTML,/Skeleton_UpdateDefeat/);
  ok('HTML boot, scrubber, address search, views and suite interactions in Node');
}
async function main() {
  inventory();
  recipes();
  timing();
  planning();
  await ui();
}
main().catch(e=>{console.error(e);process.exitCode=1;});
