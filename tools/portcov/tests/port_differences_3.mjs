#!/usr/bin/env node
// Regression for notes/port-differences-3_2026-12-06.md: the three places where the port
// stopped or differed from the ROM in the staged registry recipes.
//
//   node tools/portcov/tests/port_differences_3.mjs [--wasm build/port/game/game.wasm]
//
// 1. Ghost restore (staged-registry-ghosts, handler 0): Path_GetPointData reads NULL->pointOffset.
//    Before the BIOS open-bus model the ROM differed at poll 7012 (Ghost x).
// 2. Crow target reset (staged-registry-crows): ProximityVolume_TranslateBounds stores through the
//    route pointer FFFFFFFF. Before GBA alignment the port trapped (memory access out of bounds)
//    at poll 4067.
// 3. Bat movement setters (bat_movement_crash.json): a call to 0000000C. Both engines crash: the port
//    stops with "call into the BIOS region" after poll 2450; the ROM never polls again.
// Needs baserom.gba, build/emu/harness and the bank saves (run tools/portcov/rebuild.py once).
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';

const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname), '../../..');
const wasmAt = process.argv.indexOf('--wasm');
const wasm = wasmAt >= 0 ? ['--wasm', process.argv[wasmAt + 1]] : [];
const OUT = path.join(ROOT, 'build/portcov/tests/port-differences-3');
const diff = (recipe, name, ...extra) => execFileSync('node',
  [path.join(ROOT, 'tools/portcov/diagnostics/staged_diff.mjs'), recipe, path.join(OUT, name), ...wasm, ...extra],
  { cwd: ROOT, encoding: 'utf8', maxBuffer: 1 << 26 });
const polls = (recipe) => {
  const r = JSON.parse(fs.readFileSync(recipe, 'utf8'));
  return r.keyRuns.reduce((n, [, c]) => n + c, 0) - r.skipPollFrames.length;
};

for (const name of ['staged-registry-ghosts', 'staged-registry-crows']) {
  const recipe = path.join(ROOT, 'tools/portcov/recipes', `${name}.json`);
  const out = diff(recipe, name);
  const n = polls(recipe);
  assert.match(out, new RegExp(`^port: ${n} polls`, 'm'), `${name}: the port completes ${n} polls\n${out}`);
  assert.match(out, new RegExp(`^rom: complete, ${n} polls`, 'm'), `${name}: the ROM agrees through the close\n${out}`);
  console.log(`${name}: port and ROM agree through poll ${n - 1}`);
}

const bat = path.join(ROOT, 'tools/portcov/tests/bat_movement_crash.json');
const out = diff(bat, 'bat', '--save', '2450');
assert.match(out, /^port: 2451 polls, .*call into the BIOS region \(the GBA crashes here\) 0xc$/m, out);
const free = path.join(OUT, 'bat/free');
fs.mkdirSync(free, { recursive: true });
fs.writeFileSync(path.join(free, 'harness.txt'),
  'trace off\nloadstate ../rom/at.ss\nprobe vector 0000000C\nprobe agbmain 0800145C\nprobe poll 08219B24\nwait 600\n');
execFileSync(path.join(ROOT, 'build/emu/harness'), [path.join(ROOT, 'baserom.gba'), path.join(free, 'harness.txt'), free],
  { cwd: ROOT, env: { ...process.env, BOKTAI3_HEADLESS: '1', BOKTAI3_NO_COVERAGE: '1' }, stdio: 'ignore' });
const rows = fs.readFileSync(path.join(free, 'probes.tsv'), 'utf8').trim().split('\n').slice(1).map((l) => l.split('\t')[3]);
const count = (p) => rows.filter((r) => r === p).length;
// The savestate is the entry of poll 2450 itself, so its poll is the one probe hit.
assert.equal(count('vector'), 1, 'the ROM calls 0000000C once');
assert.equal(count('poll'), 1, 'the ROM never polls input after the call');
assert.ok(count('agbmain') > 1000, `the ROM reboots repeatedly (${count('agbmain')} AgbMain entries in 600 frames)`);
console.log(`bat: port stops at the call to 0000000C; ROM: ${count('agbmain')} AgbMain entries, no poll in 600 frames`);
