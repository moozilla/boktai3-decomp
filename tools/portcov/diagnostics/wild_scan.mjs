#!/usr/bin/env node
// Wild-access scan: replay recipes (ordinary or staged) on the scan build of the port
// (python3 port/build_game.py --wild-scan -> build/port/game-wild/) and list every game load
// or store through the BIOS region, an unmapped address or a misaligned pointer, by access
// site (unit, function, ordinal, kind, type), with the first poll and the addresses seen.
// Calls into the BIOS region or to unknown code show as the run's fatal line.
//
//   node tools/portcov/diagnostics/wild_scan.mjs RECIPE.json... [--out FILE.json]
//
// Classes (port/game/wild.c): bios, low (00004000-01FFFFFF outside the live wasm stack and
// data), ewram-mirror, iwram-mirror, io (04000400+), video-mirror, rom-open-bus, rom-mirror,
// sram, high (10000000+), misaligned. Diagnostic only.
import fs from 'node:fs';
import path from 'node:path';
import { setFlagsFromString } from 'node:v8';
import { openSession } from '../../../port/agent/session.mjs';
import { clock, lux } from '../../autopilot/lib/rom.mjs';
import { monitor } from '../measure.mjs';

setFlagsFromString('--wasm-enforce-bounds-checks');
const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname), '../../..');
const argv = process.argv.slice(2);
const outAt = argv.indexOf('--out');
const outFile = outAt >= 0 ? argv.splice(outAt, 2)[1] : null;
const WASM = path.join(ROOT, 'build/port/game-wild/game.wasm');
const SITES = JSON.parse(fs.readFileSync(path.join(ROOT, 'build/port/game-wild/wild_sites.json'), 'utf8'));
const CLASSES = ['bios', 'low', 'ewram-mirror', 'iwram-mirror', 'io', 'video-mirror', 'rom-open-bus',
  'rom-mirror', 'sram', 'high', 'misaligned'];

function battery(spec) {
  if (!spec) return null;
  if (spec.erased) {
    const file = path.join(ROOT, 'build/portcov/erased-8k.sav');
    if (!fs.existsSync(file)) fs.writeFileSync(file, Buffer.alloc(8192, 0xff));
    return file;
  }
  for (const file of [`build/portcov/batteries/${spec.sha256}.sav`, `build/portcov/bank/${spec.checkpoint}.sav`])
    if (fs.existsSync(path.join(ROOT, file))) return path.join(ROOT, file);
  throw new Error(`no battery for ${JSON.stringify(spec)}`);
}

const report = [];
for (const file of argv) {
  const recipe = JSON.parse(fs.readFileSync(file, 'utf8'));
  const movie = recipe.keyRuns.flatMap(([key, count]) => Array(count).fill(key));
  const commands = (recipe.commands ?? []).map((c) => ({ ...c }));
  const pollAtFrame = [];
  let s, polls = 0, fatal = null, fault = null;
  const started = Date.now();
  s = await openSession({
    wasm: WASM, save: battery(recipe.save), time: recipe.time ?? clock, solar: recipe.initialSolar ?? lux,
    solarLog: recipe.solar ?? [], movie,
    print: (line) => { if (line.startsWith('[fatal]')) fatal ??= line; },
    onBoot: (g) => {
      if (commands.length) monitor(s, [], movie.length, null, commands);
      g.on('Input_UpdatePadStates', () => { pollAtFrame[s.frame] = polls++; });
    },
  });
  try { s.run(function* () {}); } catch (error) { fault = String(error.message || error); }
  const view = new DataView(s.memory.buffer);
  const base = s.exports.port_wild_sites();
  const pollOf = (frame) => { for (let f = frame; f >= 0; f--) if (pollAtFrame[f] !== undefined) return pollAtFrame[f]; return -1; };
  const found = [];
  for (let i = 0; i < SITES.length; i++) {
    const at = base + i * 20, count = view.getUint32(at, true);
    if (!count) continue;
    const [unit, fn, ordinal, kind, type] = SITES[i];
    const classes = view.getUint32(at + 16, true);
    found.push({ site: i, unit, function: fn, ordinal, kind, type, count,
      firstPoll: pollOf(view.getUint32(at + 4, true)),
      first: view.getUint32(at + 8, true).toString(16).padStart(8, '0'),
      last: view.getUint32(at + 12, true).toString(16).padStart(8, '0'),
      classes: CLASSES.filter((_, b) => classes & (1 << b)) });
  }
  const entry = { recipe: path.basename(file), polls, frames: s.frame, fatal, fault: fault && fault.slice(0, 200),
    seconds: Math.round((Date.now() - started) / 1000), sites: found };
  report.push(entry);
  console.log(JSON.stringify({ ...entry, sites: found.length }));
  for (const x of found)
    console.log(`  ${x.function} #${x.ordinal} ${x.kind} ${x.type} x${x.count} poll ${x.firstPoll} ${x.first}..${x.last} ${x.classes.join(',')}`);
}
if (outFile) fs.writeFileSync(outFile, JSON.stringify(report, null, 1) + '\n');
