#!/usr/bin/env node
// Regression for notes/port-differences-6_2026-12-06.md, section 1 (solar sensor latency).
//
//   node tools/portcov/tests/port_differences_6.mjs [--wasm build/port/game/game.wasm]
//
// solar-sensor-midroom changes the light sensor seven times (four of them in White Forest,
// scene 3865, with Django standing in the room). With the ROM's recorded solar timer
// interrupts (movie "solarIrqs") and lag VBlanks the port's sun level equals the ROM's at
// every poll, and the ROM records the same schedule again. Without the solar schedule the
// port's sensor handler runs about 22 times a frame to the ROM's 21 and the level differs
// at some polls, among them a reviewed outcome sample. Needs baserom.gba, build/emu/harness
// and the recipe's battery (tools/portcov/rebuild.py makes it).
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setFlagsFromString } from 'node:v8';
import { decodeSolarSchedule } from '../../../port/agent/session.mjs';
import { diff } from '../solar_irqs.mjs';
import { compareSchedule, parseLog } from '../solar_log.mjs';

setFlagsFromString('--wasm-enforce-bounds-checks');
const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname), '../../..');
const wasmAt = process.argv.indexOf('--wasm');
const wasm = wasmAt >= 0 ? process.argv[wasmAt + 1] : undefined;
const OUT = path.join(ROOT, 'build/portcov/tests/port-differences-6');
const RECIPE = path.join(ROOT, 'tools/portcov/recipes/solar-sensor-midroom.json');
const recipe = JSON.parse(fs.readFileSync(RECIPE, 'utf8'));
const schedule = decodeSolarSchedule(recipe.solarIrqs);

const withSchedule = await diff(RECIPE, { wasm, out: path.join(OUT, 'with') });
assert.equal(withSchedule.levels, 0, 'with the schedule the sun level agrees at every poll');
const log = parseLog(fs.readFileSync(path.join(OUT, 'with/solarirqs.tsv'), 'utf8'));
assert.equal(compareSchedule(recipe.solarIrqs, log), null, 'the committed schedule is the ROM\'s');
assert.equal(log.end.syncs, schedule.syncs.length, 'the ROM ran every sync');
console.log(`ROM: ${log.end.handlers} solar handler calls in ${log.end.polls} polls, ${log.end.syncs} syncs, ` +
  `${log.end.nested} of them nested in the handler`);

const without = await diff(RECIPE, { wasm, out: path.join(OUT, 'without'), noSchedule: true });
assert.ok(without.levels > 0, 'without the solar schedule the sun level differs at some polls');
const reviewed = recipe.outcome.samples.map((sample) => sample.tick).filter((t) => without.levelPolls.includes(t));
assert.ok(reviewed.length > 0, 'without the solar schedule a reviewed outcome sample differs');
console.log(`without the solar schedule: the level differs at ${without.levels} polls (first ${without.levelPolls[0]}), ` +
  `among them the reviewed samples at ${reviewed.join(', ')}`);
