// Check a digest-bearing snapshot against the partial ledger from that
// measurement. Optional port package checks are static. No game execution.
'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');
const zlib = require('node:zlib');
const F = require('../engine.js');
const [page, partial, bundle] = process.argv.slice(2);
const read = (...parts) => fs.readFileSync(path.join(...parts));
const sha = bytes => crypto.createHash('sha256').update(bytes).digest('hex');
const catalog = read(page).toString().match(/octet-stream">([^<]+)</)[1];
const data = JSON.parse(zlib.gunzipSync(Buffer.from(catalog,'base64')));
const db = F.create(data);
const raw = read(partial,'digest.json');
assert.equal(sha(raw),db.hash);
const digest = JSON.parse(raw);
assert.equal(db.attach(digest,db.hash),db.timed.length);
const ledger = read(partial,'ledger.tsv').toString().trimEnd().split('\n').slice(1);
assert.equal(ledger.length, db.funcs.length);
let measured = 0, witnessed = 0;
for (const line of ledger) {
  const [address,name,,,ids,witness] = line.split('\t');
  const f = db.address(address);
  assert.equal(f.addr,address);
  const runs = f.hits.map(i=>db.recipes[i]).filter(r=>r.run);
  assert.deepEqual(runs.map(r=>r.id).sort(),ids.split(',').filter(Boolean).sort(),name);
  if (runs.length) measured++;
  const eligible = runs.filter(r=>['ledger','paired'].includes(db.grade(f,r)))
    .sort(F.by(r=>r.kind==='play'?0:1,r=>r.run.close,r=>r.id));
  const best = eligible[0];
  if (witness) witnessed++;
  assert.equal(best ? best.id+'@'+best.run.close : '',witness,name);
}
console.log('PASS partial ledger and raw digest',db.timed.length,'runs,',measured,'entered,',witnessed,'witnesses');
if (bundle) {
  const wasm = read(bundle,'game/game.wasm');
  const manifest = JSON.parse(read(bundle,'game/trace.json'));
  assert.equal(sha(wasm),manifest.wasm_sha256);
  assert.ok(WebAssembly.validate(wasm));
  const byTrace = new Map(db.funcs.filter(f=>f.trace!=null).map(f=>[f.trace,f]));
  const replacements = new Map(db.shims.map(s=>[s.trace,s]));
  const symbols = JSON.parse(read(bundle,'symbols.json')).code;
  const types = JSON.parse(read(bundle,'types.json')).functions;
  for (const e of manifest.entries) {
    const map = e.original ? byTrace : replacements;
    const f = map.get(e.trace);
    assert.ok(f && parseInt(f.addr,16)===e.rom, e.symbol);
    assert.ok(f.name===e.symbol || f.aliases?.includes(e.symbol), e.symbol);
    map.delete(e.trace);
  }
  assert.equal(byTrace.size+replacements.size,0);
  for (const f of db.funcs.filter(f=>f.timed)) {
    if (symbols[f.name]!=null) assert.equal(symbols[f.name]&~1,f.rom,f.name);
    if (types[f.name]!=null) assert.equal(types[f.name]&~1,f.rom,f.name);
  }
  console.log('PASS static WASM, trace mapping and timed symbol metadata',manifest.entries.length,'IDs');
}
