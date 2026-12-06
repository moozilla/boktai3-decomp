#!/usr/bin/env node
// Regression for notes/port-differences-5_2026-12-06.md, section 1 (lag VBlanks).
//
//   node tools/portcov/tests/port_differences_5.mjs [--wasm build/port/game/game.wasm]
//
// staged-npc-story-route-clock runs the RTC from 12:05:00 (clock "running") with the ROM's
// recorded lag VBlanks (movie "vblanks", tools/portcov/vblanks.mjs). With the schedule the port
// and the ROM agree through the close (poll 3985); the scene actor manager's minute turns 6 at
// poll 3605 on both and the second route character enters state 13 there. Without it
// (--no-vblanks) the ROM differs from poll 3608 on: the port turns the minute 45 polls later.
// The ROM records the schedule again in this run and it must equal the committed one.
// The other sections have their own tests: `build/venv/bin/python port/hw/build.py --mgba-rom
// baserom.gba` (section 3, (unsigned) of a double) and `python3 port/tests/layout_check.py`
// (section 6). Needs baserom.gba, build/emu/harness and the bank saves.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { compareSchedule, parseLog, pollCounts } from '../vblank_log.mjs';

const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname), '../../..');
const wasmAt = process.argv.indexOf('--wasm');
const wasm = wasmAt >= 0 ? ['--wasm', process.argv[wasmAt + 1]] : [];
const OUT = path.join(ROOT, 'build/portcov/tests/port-differences-5');
const RECIPE = path.join(ROOT, 'tools/portcov/recipes/staged-npc-story-route-clock.json');
const recipe = JSON.parse(fs.readFileSync(RECIPE, 'utf8'));
const polls = recipe.keyRuns.reduce((n, [, c]) => n + c, 0) - recipe.skipPollFrames.length;
// The manager's minute (SceneActorManager + 0x23 at 02010E07) and the second route
// character's state, polls 3600-3609.
const ticks = Array.from({ length: 10 }, (_, i) => 3600 + i);
const diff = (name, ...extra) => execFileSync('node',
  [path.join(ROOT, 'tools/portcov/diagnostics/staged_diff.mjs'), RECIPE, path.join(OUT, name), ...wasm,
    '--ticks', ticks.join(','), '--regions', '2010e07:1', ...extra],
  { cwd: ROOT, encoding: 'utf8', maxBuffer: 1 << 26 });

const out = diff('with');
assert.match(out, new RegExp(`^port: ${polls} polls`, 'm'), out);
assert.match(out, /^port lag VBlanks: 204 extra frames, \d+ waits, ahead 0, stalled 0$/m, out);
assert.match(out, new RegExp(`^rom: complete, ${polls} polls`, 'm'), `the ROM agrees through the close\n${out}`);
const log = parseLog(fs.readFileSync(path.join(OUT, 'with/rom/vblanks.tsv'), 'utf8'));
assert.equal(compareSchedule(recipe.vblanks.waits, log), null, 'the committed schedule is the ROM\'s');
const counts = pollCounts(log);
console.log(`ROM VBlank handler entries: ${counts[0]} before poll 0, ${counts[polls - 1]} before poll ${polls - 1} ` +
  `(${counts[polls - 1] - counts[0] - (polls - 1)} lag VBlanks after poll 0)`);
const first = (bytes) => ticks[bytes.findIndex((b) => b === 6)];
const rom = fs.readFileSync(path.join(OUT, 'with/rom/rom.bin'));
const port = fs.readFileSync(path.join(OUT, 'with/port.bin'));
assert.equal(first(rom), 3605, 'ROM minute 6 at poll 3605');
assert.equal(first(port), 3605, 'port minute 6 at poll 3605');
const state = recipe.outcome.samples.find((s) => s.tick === 3605);
assert.equal(state.headState, 13, 'the second route character enters state 13 at the minute change');
console.log(`with the recorded VBlanks: agree through poll ${polls - 1}, minute 6 at poll 3605 on both`);

const without = diff('without', '--no-vblanks');
assert.match(without, /^rom: different, 3609 polls/m, `without the schedule the ROM differs at poll 3608\n${without}`);
console.log('without them: the ROM differs at poll 3608');
