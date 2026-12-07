#!/usr/bin/env node
// Game RAM at a recipe's closing poll on both engines: what differs beyond the projection and the
// reviewed outcome (notes/port-differences-8_2026-12-07.md section 4).
//
//   node tools/portcov/ram_close.mjs RECIPE.json [--wasm W] [--json OUT] [--show SYMBOL]
//
// Replays the movie (with its recorded lag VBlanks and solar schedule) on the port, and on the ROM
// through the ledger's script, and dumps EWRAM and IWRAM at the entry to the closing input poll on
// both. Prints the differing bytes grouped by the symbol (build/boktai3.elf) that holds them. The
// port keeps its C stack in wasm memory, so the ROM's IWRAM stack (03007000 up) is left out.
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';

const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname), '../..');
export const REGIONS = [[0x02000000, 0x40000], [0x03000000, 0x7000]];

let symbolTable;
export function symbols() {
  if (symbolTable) return symbolTable;
  const out = execFileSync('arm-none-eabi-nm', ['-S', '-n', path.join(ROOT, 'build/boktai3.elf')], { encoding: 'utf8', maxBuffer: 1 << 26 });
  symbolTable = [];
  for (const line of out.split('\n')) {
    const m = /^([0-9a-f]{8}) (?:([0-9a-f]{8}) )?[aAbBdDsS] (\S+)$/.exec(line);
    if (!m) continue;
    const at = parseInt(m[1], 16);
    if (at >= 0x02000000 && at < 0x03008000) symbolTable.push([at, m[2] ? parseInt(m[2], 16) : 0, m[3]]);
  }
  return symbolTable;
}

export function symbolFor(address) {
  const table = symbols();
  let lo = 0, hi = table.length - 1, best = -1;
  while (lo <= hi) {
    const mid = (lo + hi) >> 1;
    if (table[mid][0] <= address) { best = mid; lo = mid + 1; } else hi = mid - 1;
  }
  if (best < 0) return null;
  const [at, size, name] = table[best];
  return size && address >= at + size ? `(after ${name})` : name;
}

export async function ramClose(recipePath, { wasm } = {}) {
  const { openSession } = await import('../../port/agent/session.mjs');
  const { clock, lux, runRom } = await import('../autopilot/lib/rom.mjs');
  const { monitor, scriptFor } = await import('./measure.mjs');
  const { sampleSize } = await import('./projection.mjs');
  const recipe = JSON.parse(fs.readFileSync(recipePath, 'utf8'));
  const battery = (spec) => {
    for (const file of [`build/portcov/batteries/${spec.sha256}.sav`, `build/portcov/bank/${spec.checkpoint}.sav`])
      if (fs.existsSync(path.join(ROOT, file))) return path.join(ROOT, file);
    throw new Error(`no battery for ${JSON.stringify(spec)}`);
  };
  const save = recipe.save ? battery(recipe.save) : null;
  const movie = recipe.keyRuns.flatMap(([key, count]) => Array(count).fill(key));
  const out = path.join(ROOT, 'build/portcov/ram-close', path.basename(recipePath, '.json'));
  fs.mkdirSync(out, { recursive: true });
  const commands = (recipe.commands ?? []).map((c) => ({ ...c }));
  const time = recipe.time ?? clock;
  const polls = recipe.skipPollFrames ? movie.length - recipe.skipPollFrames.length : null;
  let obs, session, port = null, seen = 0;
  session = await openSession({
    wasm, save, time, runClock: recipe.clock === 'running', vblanks: recipe.vblanks?.waits, solarIrqs: recipe.solarIrqs,
    rtcFault: recipe.rtcFault, solar: recipe.initialSolar ?? lux, solarLog: recipe.solar ?? [], movie, print: () => {},
    onBoot: (g, s) => {
      obs = monitor(session, [], movie.length, null, commands);
      g.on(g.addr('Input_UpdatePadStates') & ~1, () => {
        if (s.frame >= movie.length) return;
        // The last poll the movie reaches: keep overwriting until the run ends.
        if (polls === null || seen === polls - 1)
          port = REGIONS.map(([at, size]) => Buffer.from(new Uint8Array(s.memory.buffer, at, size)));
        seen++;
      });
    },
  });
  try { session.run(function* () {}); } catch { /* the port's polls end here */ }
  const o = obs.observations();
  const N = o.frames.length;
  let used = 0;
  for (let t = 0; t < N; t++) used += sampleSize(o.samples, used);
  fs.writeFileSync(path.join(out, 'portcov-expected.bin'), o.samples.subarray(0, used));
  const keys = o.frames.map((f) => movie[f]);
  const lines = scriptFor({ ticks: o.frames, time, clock: recipe.clock, rtcFault: recipe.rtcFault, vblanks: recipe.vblanks,
    solarIrqs: recipe.solarIrqs, solar: recipe.initialSolar ?? lux, solarLog: recipe.solar ?? [] },
  commands.filter((c) => c.afterTick < N - 1), o.input, keys, 'check').split('\n');
  lines.splice(lines.findIndex((l) => l.startsWith('portcov-v3 ')) + 1, 0,
    `tickdump ram ${N - 1}:${N} ${REGIONS.map(([at, size]) => `${at.toString(16)}:${size.toString(16)}`).join(',')}`);
  fs.writeFileSync(path.join(out, 'harness.txt'), lines.join('\n'));
  fs.rmSync(path.join(out, 'ram.bin'), { force: true });
  try { runRom(path.join(out, 'harness.txt'), out, { save, render: false, timeout: 3_600_000 }); } catch { /* status below */ }
  const status = /^portcov-v3 (\w+) (\d+)/m.exec(fs.readFileSync(path.join(out, 'harness.log'), 'utf8'));
  const rom = fs.existsSync(path.join(out, 'ram.bin')) ? fs.readFileSync(path.join(out, 'ram.bin')) : null;
  const result = { recipe: path.basename(recipePath, '.json'), polls: N, rom: status ? [status[1], Number(status[2])] : null, groups: [] };
  if (!rom || !port || rom.length !== REGIONS.reduce((n, [, s]) => n + s, 0)) return { ...result, error: 'no RAM sample' };
  const groups = new Map();
  let offset = 0;
  REGIONS.forEach(([at, size], i) => {
    const a = port[i], b = rom.subarray(offset, offset + size);
    for (let j = 0; j < size; j++) {
      if (a[j] === b[j]) continue;
      const name = symbolFor(at + j) ?? `(before ${at.toString(16)})`;
      const g = groups.get(name) ?? { symbol: name, bytes: 0, first: at + j, diffs: [] };
      g.bytes++;
      if (g.diffs.length < 256) g.diffs.push([(at + j).toString(16), a[j], b[j]]);
      groups.set(name, g);
    }
    offset += size;
  });
  result.groups = [...groups.values()].sort((x, y) => y.bytes - x.bytes).map((g) => ({ ...g, first: g.first.toString(16) }));
  for (const f of ['portcov-expected.bin', 'portcov-v3.bin', 'ram.bin']) fs.rmSync(path.join(out, f), { force: true });
  return result;
}

if (process.argv[1] && path.resolve(process.argv[1]) === path.resolve(new URL(import.meta.url).pathname)) {
  const argv = process.argv.slice(2);
  const opt = (k) => { const i = argv.indexOf(k); return i < 0 ? undefined : argv[i + 1]; };
  const { setFlagsFromString } = await import('node:v8');
  setFlagsFromString('--wasm-enforce-bounds-checks');
  const result = await ramClose(argv[0], { wasm: opt('--wasm') });
  if (opt('--json')) fs.writeFileSync(opt('--json'), JSON.stringify(result) + '\n');
  console.log(`${result.recipe}: ${result.polls} polls, ROM ${JSON.stringify(result.rom)}; ${result.groups.length} symbols differ${result.error ? ` (${result.error})` : ''}`);
  for (const g of result.groups.slice(0, 40)) console.log(`  ${g.symbol}: ${g.bytes} bytes from ${g.first}`);
  // --show SYMBOL: its differing bytes (address, port, ROM).
  const show = result.groups.find((g) => g.symbol === opt('--show'));
  if (show) for (const [at, p, r] of show.diffs) console.log(`    ${at} port ${p.toString(16).padStart(2, '0')} ROM ${r.toString(16).padStart(2, '0')}`);
}
