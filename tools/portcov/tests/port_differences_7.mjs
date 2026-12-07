#!/usr/bin/env node
// Regression for notes/port-differences-7_2026-12-06.md, section 2 (nested solar interrupts).
//
//   node tools/portcov/tests/port_differences_7.mjs [--wasm build/port/game/game-blocks.wasm]
//
// solar-sensor-midroom: the ROM runs 145 of its timer 3 handler calls nested inside the previous
// call. With the recorded nest points (movie solarIrqs.nested) the port delivers every one and the
// whole sensor state (intensity, level, phase, counter, pin, GPIO shadow, measuring flag, result)
// equals the ROM's at every poll. Without them the intensity differs (part 6: at 205 polls).
// Needs baserom.gba, build/emu/harness and the recipe's battery (tools/portcov/rebuild.py makes it).
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setFlagsFromString } from 'node:v8';
import { decodeSolarSchedule } from '../../../port/agent/session.mjs';
import { diff } from '../solar_irqs.mjs';
import { compareSchedule } from '../solar_log.mjs';

setFlagsFromString('--wasm-enforce-bounds-checks');
const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname), '../../..');
const wasmAt = process.argv.indexOf('--wasm');
const wasm = wasmAt >= 0 ? process.argv[wasmAt + 1] : undefined;
const OUT = path.join(ROOT, 'build/portcov/tests/port-differences-7');
const RECIPE = path.join(ROOT, 'tools/portcov/recipes/solar-sensor-midroom.json');
const recipe = JSON.parse(fs.readFileSync(RECIPE, 'utf8'));
const schedule = decodeSolarSchedule(recipe.solarIrqs);

const nested = await diff(RECIPE, { wasm, out: path.join(OUT, 'nested') });
assert.equal(compareSchedule(recipe.solarIrqs, nested.log), null, 'the committed schedule is the ROM\'s');
assert.equal(nested.log.end.nested, schedule.nested.length, 'every nested call is in the schedule');
assert.equal(nested.stats.nested, schedule.nested.length, 'the port delivered every nested call');
assert.equal(nested.stats.nestMissed, 0, 'the port missed no nested call');
assert.equal(nested.differing, 0, 'the sensor state agrees at every poll');
console.log(`with nest points: ${nested.stats.nested} nested calls delivered, the sensor state agrees at all ${nested.polls} polls`);

fs.mkdirSync(OUT, { recursive: true });
const flat = path.join(OUT, 'solar-sensor-midroom-flat.json');
fs.writeFileSync(flat, JSON.stringify({ ...recipe, solarIrqs: { ...schedule, nested: [] } }));
const without = await diff(flat, { wasm, out: path.join(OUT, 'flat') });
assert.ok(without.readings > 0, 'without nest points the intensity differs at some polls');
console.log(`without nest points: the reading differs at ${without.readings} polls (first ${without.firstReading})`);
