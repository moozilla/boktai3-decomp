#!/usr/bin/env node
// Regression for notes/port-differences-8_2026-12-07.md (solar schedules for every recipe, the
// depth of a nested call, the handler's access order).
//
//   node tools/portcov/tests/port_differences_8.mjs [--wasm build/port/game/game-blocks.wasm] [--long]
//
// 1. The compact schedule format round-trips and keeps the exposure recipe small.
// 2. solar-sensor-midroom: one of its 145 nested calls interrupts a call that is itself nested
//    (depth 2). With the recorded depths the port delivers all 145 and the sensor state agrees at
//    every poll; with every depth taken as 1 the port misses that one.
// 2b. staged-numeric-overlay: calls taken inside the other solar functions (depth 0) keep the
//    interrupt counter the ROM's; without them it differs from poll 1428.
// 3. solar-sensor-midroom: every handler call makes the same data accesses (count and address
//    hash) on both engines.
// --long: lane9-solar-exposure-timestamp through frame 129,000, where two nested calls interrupt
// the same call at the same access (the second after the first returned): call by call the same
// accesses on both engines (it differed at call 2,637,009 before the depth was recorded).
// Needs baserom.gba, build/emu/harness and the recipes' batteries (tools/portcov/rebuild.py).
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setFlagsFromString } from 'node:v8';
import { decodeSolarSchedule, encodeSolarSchedule } from '../../../port/agent/session.mjs';
import { diff, order } from '../solar_irqs.mjs';

setFlagsFromString('--wasm-enforce-bounds-checks');
const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname), '../../..');
const opt = (k) => { const i = process.argv.indexOf(k); return i < 0 ? undefined : process.argv[i + 1]; };
const wasm = opt('--wasm');
const OUT = path.join(ROOT, 'build/portcov/tests/port-differences-8');
const MIDROOM = path.join(ROOT, 'tools/portcov/recipes/solar-sensor-midroom.json');
const EXPOSURE = path.join(ROOT, 'tools/portcov/recipes/lane9-solar-exposure-timestamp.json');
const OVERLAY = path.join(ROOT, 'tools/portcov/recipes/staged-numeric-overlay.json');
fs.mkdirSync(OUT, { recursive: true });

// 1
const exposure = JSON.parse(fs.readFileSync(EXPOSURE, 'utf8'));
const schedule = decodeSolarSchedule(exposure.solarIrqs);
assert.equal(exposure.solarIrqs.format, 'varint-brotli-2');
assert.deepEqual(decodeSolarSchedule(encodeSolarSchedule(schedule)), schedule);
assert.ok(fs.statSync(EXPOSURE).size < 64 * 1024, 'the exposure recipe stays small');
assert.equal(schedule.syncs.length, 393944);
const twice = schedule.nested.findIndex(([n, k, a, d], i) => {
  const next = schedule.nested[i + 1];
  return next && next[0] === n + 1 && next[1] === k && next[3] === d && d === 1;
});
assert.ok(twice >= 0, 'two nested calls at the same access of the same outer call');
console.log(`1. exposure schedule: ${schedule.syncs.length} syncs, ${schedule.nested.length} nested calls ` +
  `(${schedule.nested.filter((x) => x[3] > 1).length} at depth 2 or more) in a ${fs.statSync(EXPOSURE).size}-byte recipe`);

// 2
const midroom = JSON.parse(fs.readFileSync(MIDROOM, 'utf8'));
const mid = decodeSolarSchedule(midroom.solarIrqs);
const deep = mid.nested.filter((x) => x[3] > 1).length;
assert.ok(deep > 0, 'midroom has a nested call inside a nested call');
const withDepth = await diff(MIDROOM, { wasm, out: path.join(OUT, 'depth') });
assert.equal(withDepth.stats.nestMissed, 0);
assert.equal(withDepth.stats.nested, mid.nested.length);
assert.equal(withDepth.differing, 0, 'the sensor state agrees at every poll');
const flat = path.join(OUT, 'solar-sensor-midroom-depth1.json');
fs.writeFileSync(flat, JSON.stringify({ ...midroom, solarIrqs: { ...mid, format: undefined, nested: mid.nested.map(([n, k, a, d, s]) => [n, k, a, Math.min(d, 1), s]) } }));
const without = await diff(flat, { wasm, out: path.join(OUT, 'depth1') });
assert.ok(without.stats.nestMissed > 0, 'with every depth 1 the port misses a nested call');
console.log(`2. midroom: ${deep} nested call(s) at depth 2; with depths all ${withDepth.stats.nested} delivered and the ` +
  `sensor agrees at ${withDepth.polls} polls; as depth 1 the port misses ${without.stats.nestMissed}`);

// 2b. staged-numeric-overlay: calls taken inside the other solar functions (depth 0). Without
// them the port's interrupt counter is one ahead from poll 1428 (Solar_StartMeasurement clears it
// after Solar_InitTimer enabled the interrupt: a call between the two is undone).
const overlay = JSON.parse(fs.readFileSync(OVERLAY, 'utf8'));
const top = decodeSolarSchedule(overlay.solarIrqs);
assert.ok(top.nested.some((x) => x[3] === 0), 'the overlay recipe has nests at depth 0');
const withTop = await diff(OVERLAY, { wasm, out: path.join(OUT, 'depth0') });
assert.equal(withTop.stats.nestMissed, 0);
assert.equal(withTop.differing, 0, 'the sensor state agrees at every poll');
const noTop = path.join(OUT, 'staged-numeric-overlay-no-depth0.json');
fs.writeFileSync(noTop, JSON.stringify({ ...overlay, solarIrqs: { ...top, format: undefined, nested: top.nested.filter((x) => x[3] !== 0) } }));
const withoutTop = await diff(noTop, { wasm, out: path.join(OUT, 'no-depth0') });
assert.ok(withoutTop.differing > 0, 'without the depth-0 calls the sensor state differs');
console.log(`2b. overlay: ${top.nested.filter((x) => x[3] === 0).length} calls at depth 0; with them the sensor agrees at ` +
  `${withTop.polls} polls; without, it differs at ${withoutTop.differing} (first ${withoutTop.first})`);

// 3
const accesses = await order(MIDROOM, { wasm, out: path.join(OUT, 'order') });
assert.equal(accesses.portCalls, accesses.romCalls, 'both engines make the same number of handler calls');
assert.equal(accesses.differing, 0, 'every call makes the same accesses on both engines');
assert.ok(accesses.calls > 120000);

if (process.argv.includes('--long')) {
  const long = await order(EXPOSURE, { wasm, out: path.join(OUT, 'order-exposure'), frames: 129000 });
  assert.equal(long.portCalls, long.romCalls, 'both engines make the same number of handler calls');
  assert.equal(long.differing, 0);
  assert.ok(long.calls > 2637010);
}
console.log('port_differences_8: ok');
