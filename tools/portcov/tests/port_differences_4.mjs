#!/usr/bin/env node
// Regression for notes/port-differences-4_2026-12-06.md.
//
//   node tools/portcov/tests/port_differences_4.mjs [--wasm build/port/game/game.wasm]
//
// 1. Variable shifts (port/core/armops.py): staged-armor-t5-cloud and -t11-knight run the whole
//    fight; ActorController_UpdateDecayingVelocity shifts 20 by 32 and more (ARM: 0). Before,
//    the ROM differed at polls 2604 and 3016 (Armor x off by 20).
// 2. BIOS Div by zero (port/hw/bios.c): kuro_level_jump.json sends Kuro command 42 to a target
//    at its own height, so Kuro_UpdateJumpToTarget calls Div(0, 0) (mGBA: 1). Before, the ROM
//    differed at poll 1787 (Kuro x/z 1377/1025 on the ROM, 1375/1023 on the port).
// 3. The projected Otenko created outside its scene (otenko_projected_bank0000.json):
//    Otenko_EnterProjectedIdle reads NULL->x (gSceneCamera NULL). Agrees since the BIOS
//    open-bus model (46eaf14107); the stage-5 port predated it.
// 4. The running clock (route_running_clock.json, "clock": "running"): both engines advance
//    the RTC per input poll and the scene actor manager's minute reaches 6 on both, but at
//    different polls (ROM 3605, port 3650): the sun clock ticks in the VBlank handler, and the
//    ROM runs lag VBlanks the port does not (section 4 of the note). Checked as measured.
// Needs baserom.gba, build/emu/harness and the bank saves (run tools/portcov/rebuild.py once).
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';

const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname), '../../..');
const wasmAt = process.argv.indexOf('--wasm');
const wasm = wasmAt >= 0 ? ['--wasm', process.argv[wasmAt + 1]] : [];
const OUT = path.join(ROOT, 'build/portcov/tests/port-differences-4');
const diff = (recipe, name, ...extra) => execFileSync('node',
  [path.join(ROOT, 'tools/portcov/diagnostics/staged_diff.mjs'), recipe, path.join(OUT, name), ...wasm, ...extra],
  { cwd: ROOT, encoding: 'utf8', maxBuffer: 1 << 26 });
const polls = (recipe) => {
  const r = JSON.parse(fs.readFileSync(recipe, 'utf8'));
  return r.keyRuns.reduce((n, [, c]) => n + c, 0) - r.skipPollFrames.length;
};

for (const recipe of ['recipes/staged-armor-t5-cloud.json', 'recipes/staged-armor-t11-knight.json',
  'tests/kuro_level_jump.json', 'tests/otenko_projected_bank0000.json']) {
  const file = path.join(ROOT, 'tools/portcov', recipe);
  const name = path.basename(recipe, '.json');
  const out = diff(file, name);
  const n = polls(file);
  assert.match(out, new RegExp(`^port: ${n} polls`, 'm'), `${name}: the port completes ${n} polls\n${out}`);
  assert.match(out, new RegExp(`^rom: complete, ${n} polls`, 'm'), `${name}: the ROM agrees through the close\n${out}`);
  console.log(`${name}: port and ROM agree through poll ${n - 1}`);
}

// The manager's minute (SceneActorManager + 0x23, the manager at 02010DE4 in this room).
const clock = path.join(ROOT, 'tools/portcov/tests/route_running_clock.json');
const ticks = Array.from({ length: 120 }, (_, i) => 3560 + i);
const out = diff(clock, 'clock', '--ticks', ticks.join(','), '--regions', '2010e07:1');
const rom = fs.readFileSync(path.join(OUT, 'clock/rom/rom.bin'));
const port = fs.readFileSync(path.join(OUT, 'clock/port.bin'));
const first = (bytes) => ticks[bytes.findIndex((b) => b === 6)];
assert.match(out, /^rom: different, 3654 polls/m, `the ROM still differs after the port's minute change\n${out}`);
assert.equal(first(rom), 3605, 'ROM minute 6 at poll 3605');
assert.equal(first(port), 3650, 'port minute 6 at poll 3650');
console.log('running clock: minute 6 at ROM poll 3605, port poll 3650 (lag VBlanks, not modelled)');
