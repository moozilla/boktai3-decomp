#!/usr/bin/env node
// Turn a movie recipe into the run directory that tools/autopilot/tickdiff.mjs reads
// (movie.json with per-frame keys and the poll frames, plus harness.txt for the ROM),
// so a port-versus-ROM difference can be bisected to the first RAM word by poll.
//
//   node tools/portcov/diagnostics/recipe_rundir.mjs RECIPE.json SAVE OUTDIR
//   node tools/autopilot/tickdiff.mjs OUTDIR FROM TO [--wasm build/port/game/game.wasm]
//
// SAVE is the battery the ledger generates for the recipe (build/portcov/batteries/<sha>.sav,
// or "-" for none). The script holds the recorded poll inputs and solar changes like the ledger's
// ROM script; it does not stage commands, so use it only for recipes without `commands`.
import fs from 'node:fs';
import path from 'node:path';
import { holdTicks } from '../../autopilot/lib/rom.mjs';

const [recipeArg, saveArg, outArg] = process.argv.slice(2);
if (!outArg) throw new Error('Usage: recipe_rundir.mjs RECIPE.json SAVE OUTDIR');
const source = JSON.parse(fs.readFileSync(recipeArg, 'utf8'));
if (source.commands?.length) throw new Error('Staged commands are not supported here');
if (!source.skipPollFrames) throw new Error('The recipe needs skipPollFrames');
const movie = source.keyRuns.flatMap(([key, count]) => Array(count).fill(key));
const skip = new Set(source.skipPollFrames);
const readFrames = movie.map((_, frame) => frame).filter((frame) => !skip.has(frame));
const keys = readFrames.map((frame) => movie[frame]);
const time = source.time ?? '2025-11-13T12:00:00Z';
const solar = source.initialSolar ?? 232;
const solarLog = source.solar ?? [];
const lines = ['trace off', `rtc ${Math.floor(Date.parse(time) / 1000)}`, `lux ${solar}`, 'tick 8219B24'];
// Input_UpdatePadStates counts the polls, as in the autopilot's scripts; tickdiff dumps there.
let start = 0;
for (const [frame, value] of solarLog) {
  let stop = start;
  while (stop < keys.length && readFrames[stop] < frame) stop++;
  if (stop === keys.length) break;
  lines.push(...holdTicks(keys.slice(start, stop)), `lux ${value}`);
  start = stop;
}
lines.push(...holdTicks(keys.slice(start)));
fs.mkdirSync(outArg, { recursive: true });
const save = saveArg === '-' ? null : path.resolve(saveArg);
fs.writeFileSync(path.join(outArg, 'harness.txt'), lines.join('\n') + '\n');
fs.writeFileSync(path.join(outArg, 'movie.json'),
  JSON.stringify({ movie, readFrames, save, solar: solarLog, initialSolar: solar, time }) + '\n');
console.log(`${readFrames.length} polls, ${movie.length} frames -> ${outArg}`);
