#!/usr/bin/env node
// Turn a staged-on-both scenario run (tools/portcov/run.mjs or the ledger's
// build/portcov/runs/staged/KEY) into the directory tools/autopilot/tickdiff.mjs reads:
// movie.json with the per-frame keys, poll frames and staged commands, and the ROM's
// harness.txt with its covblock lines, in check mode, plus the port's expected samples.
//
//   node tools/testbench/stage_rundir.mjs build/stage/runs/1E93 build/stage/diff/1E93
//   node tools/autopilot/tickdiff.mjs build/stage/diff/1E93 --ticks 1690,1750,1802 --wasm build/port/game/game.wasm
//
// The harness stops at the first poll whose projection differs, so sample ticks up to it.
import fs from 'node:fs';
import path from 'node:path';

const [runArg, outArg] = process.argv.slice(2);
if (!outArg) throw new Error('Usage: stage_rundir.mjs RUN_DIR OUTDIR');
const replay = JSON.parse(fs.readFileSync(path.join(runArg, 'movie.json'), 'utf8'));
const harness = fs.readFileSync(path.join(runArg, 'rom/harness.txt'), 'utf8')
  .replace(/^(portcov-v3 \d+) trace$/m, '$1 check');
fs.mkdirSync(outArg, { recursive: true });
fs.writeFileSync(path.join(outArg, 'harness.txt'), harness);
fs.copyFileSync(path.join(runArg, 'rom/portcov-expected.bin'), path.join(outArg, 'portcov-expected.bin'));
fs.writeFileSync(path.join(outArg, 'movie.json'), JSON.stringify({
  movie: replay.movie, readFrames: replay.ticks, save: path.resolve(replay.save), solar: replay.solarLog,
  initialSolar: replay.solar, time: replay.time, commands: replay.commands ?? [],
}) + '\n');
console.log(`${replay.ticks.length} polls, ${replay.movie.length} frames, ${replay.commands?.length ?? 0} staged commands -> ${outArg}`);
