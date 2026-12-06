#!/usr/bin/env node
// Play a recipe run directory's movie (recipe_rundir.mjs) on the port, then keep running
// and report what the port does after the movie: PNG shots at chosen frames after the end,
// the wasm call stack at chosen frames (to find a loop that still lets frames pass),
// entries of chosen functions, and the input polls after the movie. With --keys the
// movie is extended (frames relative to its end: FRAME:MASK+LEN,...), and --write-movie
// saves the extended movie with its poll frames ({movie, readFrames}) for a recipe.
//
//   node tools/portcov/diagnostics/port_after_movie.mjs RUNDIR [--after 900] [--shots 100,300,900]
//        [--stacks 300,600] [--hooks A,B] [--keys 1000:8+6,1150:1+6] [--write-movie FILE]
//        [--wasm build/port/game/game.wasm] [--out RUNDIR/port]
import fs from 'node:fs';
import path from 'node:path';
import { openSession, png } from '../../../port/agent/session.mjs';

const argv = process.argv.slice(2);
const opt = (name, fallback) => {
  const i = argv.indexOf(`--${name}`);
  return i >= 0 ? argv[i + 1] : fallback;
};
const dir = argv[0];
if (!dir) throw new Error('Usage: port_after_movie.mjs RUNDIR [--after N] [--shots a,b] [--stacks a,b]');
const run = JSON.parse(fs.readFileSync(path.join(dir, 'movie.json'), 'utf8'));
const after = Number(opt('after', 900));
const shots = new Set(opt('shots', '100,300,900').split(',').filter(Boolean).map(Number));
const stacks = new Set(opt('stacks', '').split(',').filter(Boolean).map(Number));
const out = opt('out', path.join(dir, 'port'));
fs.mkdirSync(out, { recursive: true });
const end = run.movie.length;
const movie = run.movie.concat(Array(after).fill(0));
for (const spec of opt('keys', '').split(',').filter(Boolean)) {
  const [at, rest] = spec.split(':');
  const [mask, len] = rest.split('+').map(Number);
  for (let f = 0; f < (len || 6); f++) movie[end + Number(at) + f] = mask;
}
const hookNames = opt('hooks', 'System_ShutdownAndSoftReset,AgbRFU_SoftReset,AgbRFU_checkID,STWI_poll_CommandEnd,AgbMain')
  .split(',').filter(Boolean);
const entered = {};
const readFrames = [];
// --null-fill WORD: fill the port's page 0 (addresses 0..0x3FF) with a repeated little-endian
// word at boot and before every frame, as a BIOS open-bus model would read there (mGBA
// latches E55EC002 after an IRQ return, E3A02004 after an SWI). Diagnostic only.
const nullFill = opt('null-fill') ? Number.parseInt(opt('null-fill'), 16) >>> 0 : null;
const fillNull = (memory) => {
  if (nullFill === null) return;
  const view = new DataView(memory.buffer);
  for (let a = 0; a < 0x400; a += 4) view.setUint32(a, nullFill, true);
};
let session = null;

session = await openSession({
  wasm: opt('wasm', undefined),
  save: run.save,
  time: run.time,
  solar: run.initialSolar,
  solarLog: run.solar,
  movie,
  render: true,
  onBoot(g, s) {
    fillNull(s.memory);
    g.on('Input_UpdatePadStates', () => { readFrames.push(session ? session.frame : 0); });
    for (const name of hookNames) g.on(name, () => {
      const e = entered[name] ??= { count: 0, firstFrame: session?.frame, firstPoll: readFrames.length };
      e.count++;
    });
  },
  onFrame(n) {
    if (session) fillNull(session.memory);
    const rel = n - end;
    if (rel < 0) return;
    if (shots.has(rel)) fs.writeFileSync(path.join(out, `after_${String(rel).padStart(4, '0')}.png`), png(session.pixels()));
    if (stacks.has(rel)) {
      const lines = new Error().stack.split('\n').filter((l) => l.includes('wasm'));
      fs.writeFileSync(path.join(out, `stack_${rel}.txt`), lines.join('\n') + '\n');
    }
  },
});
session.run(function* () { yield 1; });
const played = movie.length;
const reads = readFrames.filter((f) => f < played);
if (opt('write-movie')) fs.writeFileSync(opt('write-movie'), JSON.stringify({ ...run, movie, readFrames: reads }) + '\n');
// Scene and story as tools/portcov/scene_observers.mjs reads them (gGameState, gGameVariables).
const ram = new DataView(session.memory.buffer);
const state = ram.getUint32(0x02000710, true), vars = ram.getUint32(0x02000708, true);
console.log(JSON.stringify({ movieFrames: end, frames: session.frame, polls: reads.length,
  pollsAfter: reads.filter((f) => f >= end).length, entered,
  scene: state ? ram.getUint32(state + 0x5a4, true) : null, story: vars ? ram.getUint16(vars + 0x3c, true) : null }));
