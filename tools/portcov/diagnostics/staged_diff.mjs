#!/usr/bin/env node
// Port versus ROM for a recipe with staged commands (runblock/callproc), poll by poll:
// replays the recipe on the port with the ledger's monitor (the same staging), runs the
// ROM harness in portcov-v3 check mode with the same covblock/covcall lines and the
// port's projection as the expected samples, and dumps RAM regions at chosen polls on
// both engines. Reports the harness status (the first poll whose projection differs
// stops it) and the first differing bytes of the dumps. A port fault is reported too;
// the ROM then runs through the port's last poll, so probes show what the ROM does next.
//
//   node tools/portcov/diagnostics/staged_diff.mjs RECIPE.json OUTDIR [--ticks A,B,...]
//     [--regions ADDR:LEN,...] [--through POLL] [--probe NAME:ADDR ...] [--save POLL]
//     [--wasm W] [--null-fill WORD] [--rom-at POLL:COMMAND ...] [--no-vblanks]
//
// A recipe's recorded lag VBlanks ("vblanks", tools/portcov/vblanks.mjs) are replayed on the port
// unless --no-vblanks; the ROM always records its own to OUTDIR/rom/vblanks.tsv.
//
// --probe logs the ROM's registers each time ADDR executes (OUTDIR/rom/probes.tsv).
// --save POLL writes OUTDIR/rom/at.ss at the entry of that poll, for a free ROM run
// afterwards (tools/emu/harness with loadstate). Diagnostic only: not evidence.
import fs from 'node:fs';
import path from 'node:path';
import { setFlagsFromString } from 'node:v8';
import { openSession } from '../../../port/agent/session.mjs';
import { clock, holdTicks, lux, runRom } from '../../autopilot/lib/rom.mjs';
import { monitor } from '../measure.mjs';
import { sampleSize } from '../projection.mjs';
import { HARNESS_LINE as VBLANKS_LINE } from '../vblank_log.mjs';

setFlagsFromString('--wasm-enforce-bounds-checks');
const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname), '../../..');
const argv = process.argv.slice(2);
const opt = (k, d) => { const i = argv.indexOf(k); return i < 0 ? d : argv[i + 1]; };
const all = (k) => argv.flatMap((a, i) => (a === k ? [argv[i + 1]] : []));
const [recipeArg, outArg] = argv.filter((a, i) => !a.startsWith('--') && !argv[i - 1]?.startsWith('--'));
if (!outArg) throw new Error('Usage: staged_diff.mjs RECIPE.json OUTDIR [options]');
const recipe = JSON.parse(fs.readFileSync(recipeArg, 'utf8'));
const out = path.resolve(outArg);
fs.mkdirSync(path.join(out, 'rom'), { recursive: true });

function battery(spec) {
  for (const file of [`build/portcov/batteries/${spec.sha256}.sav`, `build/portcov/bank/${spec.checkpoint}.sav`])
    if (fs.existsSync(path.join(ROOT, file))) return path.join(ROOT, file);
  throw new Error(`no battery for ${JSON.stringify(spec)}`);
}
const save = recipe.save ? battery(recipe.save) : null;
const movie = recipe.keyRuns.flatMap(([key, count]) => Array(count).fill(key));
const skip = new Set(recipe.skipPollFrames ?? []);
const readFrames = movie.map((_, f) => f).filter((f) => !skip.has(f));
const commands = (recipe.commands ?? []).map((c) => ({ ...c }));
const REG = opt('--regions', '2000000:40000,3000000:8000').split(',').map((x) => x.split(':').map((v) => parseInt(v, 16)));
const REC = REG.reduce((a, [, n]) => a + n, 0);
const TICKS = opt('--ticks') ? opt('--ticks').split(',').map(Number) : [];
const nullFill = opt('--null-fill') ? Number.parseInt(opt('--null-fill'), 16) >>> 0 : null;

// Port
let s, obs, fault = null, fatal = null, polls = 0;
const portDump = [];
s = await openSession({
  wasm: opt('--wasm'), save, time: recipe.time ?? clock, runClock: recipe.clock === 'running',
  vblanks: argv.includes('--no-vblanks') ? undefined : recipe.vblanks?.waits, solar: recipe.initialSolar ?? lux,
  solarLog: recipe.solar ?? [], movie,
  print: (line) => { if (line.startsWith('[fatal]')) fatal ??= line; },
  onBoot: (g) => {
    obs = monitor(s, [], movie.length, null, commands);
    const fill = () => {
      if (nullFill === null) return;
      const view = new DataView(s.memory.buffer);
      for (let a = 0; a < 0x4000; a += 4) view.setUint32(a, nullFill, true);
    };
    fill();
    g.on('TaskSystem_RunFrame', fill);
    // --watch FUNC: the port's arguments at each entry from poll --watch-from on.
    for (const name of all('--watch')) g.on(name, (args) => {
      if (polls >= Number(opt('--watch-from', 0)))
        console.log(`port poll ${polls} ${name}(${[...args].slice(0, 4).map((a) => (a >>> 0).toString(16)).join(', ')})` +
          ` latch ${(s.exports.port_bios_latch?.() >>> 0).toString(16)}`);
    });
    g.on('Input_UpdatePadStates', () => {
      if (TICKS.includes(polls)) portDump.push(Buffer.concat(REG.map(([a, n]) => Buffer.from(new Uint8Array(s.memory.buffer, a, n)))));
      polls++;
    });
  },
});
try { s.run(function* () {}); } catch (error) { fault = String(error.stack || error).split('\n').slice(0, 8).join('\n'); }
const o = obs.observations();
const portPolls = o.frames.length;
console.log(`port: ${portPolls} polls, ${o.applied}/${commands.length} commands${fault ? `, fault: ${fatal ?? ''}\n${fault}` : ''}`);
const lag = s.lagStats();
if (lag) console.log(`port lag VBlanks: ${lag.extra} extra frames, ${lag.waits} waits, ahead ${lag.ahead}, stalled ${lag.stalled}`);

// ROM: check mode through the port's last complete poll (or --through)
const through = Math.min(Number(opt('--through', portPolls - 1)), portPolls - 1, readFrames.length - 1);
const N = through + 1;
let used = 0;
for (let t = 0; t < N; t++) used += sampleSize(o.samples, used);
fs.writeFileSync(path.join(out, 'rom/portcov-expected.bin'), o.samples.subarray(0, used));
const keys = readFrames.slice(0, N).map((f) => movie[f]);
const savePoll = opt('--save') === undefined ? null : Number(opt('--save'));
const lines = ['trace off', `${recipe.clock === 'running' ? 'rtcrun' : 'rtc'} ${Math.floor(Date.parse(recipe.time ?? clock) / 1000)}`, `lux ${recipe.initialSolar ?? lux}`,
  `fasttick ${o.input.toString(16)}`, VBLANKS_LINE, `portcov-v3 ${N} check`,
  ...all('--probe').map((p) => `probe ${p.replace(':', ' ')}`),
  ...commands.filter((c) => c.afterTick < N - 1).map(({ afterTick, op, procedure, args = [], address, bytes }) => (op === 'runblock'
    ? ['covblock', afterTick, address.toString(16), bytes] : ['covcall', afterTick, procedure, ...args]).join(' '))];
const spec = REG.map(([a, n]) => `${a.toString(16)}:${n.toString(16)}`).join(',');
if (TICKS.length) lines.push(`tickdump rom ${TICKS.join(',')} ${spec}`);
let start = 0;
for (const [frame, value] of recipe.solar ?? []) {
  let stop = start;
  while (stop < keys.length && readFrames[stop] < frame) stop++;
  if (stop === keys.length) break;
  lines.push(...holdTicks(keys.slice(start, stop)), `lux ${value}`);
  start = stop;
}
if (savePoll !== null && savePoll > start && savePoll < keys.length) {
  lines.push(...holdTicks(keys.slice(start, savePoll)), 'save at');
  start = savePoll;
}
// --rom-at POLL:COMMAND inserts a harness command before that poll (e.g. watch 3007d00:10).
for (const [poll, command] of all('--rom-at').map((a) => [Number(a.slice(0, a.indexOf(':'))), a.slice(a.indexOf(':') + 1)])
  .sort((a, b) => a[0] - b[0])) {
  if (poll < start || poll >= keys.length) continue;
  lines.push(...holdTicks(keys.slice(start, poll)), command);
  start = poll;
}
lines.push(...holdTicks(keys.slice(start)));
fs.writeFileSync(path.join(out, 'rom/harness.txt'), lines.join('\n') + '\n');
try { runRom(path.join(out, 'rom/harness.txt'), path.join(out, 'rom'), { save, render: false, timeout: 3_600_000 }); }
catch (error) { console.log(`rom: harness error ${error.message.split('\n')[0]}`); }
const log = fs.readFileSync(path.join(out, 'rom/harness.log'), 'utf8');
const status = /^portcov-v3 (\w+) (\d+) (\d+)$/m.exec(log);
console.log(`rom: ${status ? `${status[1]}, ${status[2]} polls, ${status[3]} commands` : 'no status'} (checked through poll ${through})`);
for (const line of log.split('\n').filter((l) => /^(cov\w*-return|covblock:|covcall:)/.test(l)).slice(-3)) console.log(`  ${line}`);

// Dumps (the port's beside the ROM's rom/rom.bin, same layout: one record per poll)
if (portDump.length) fs.writeFileSync(path.join(out, 'port.bin'), Buffer.concat(portDump));
if (TICKS.length && fs.existsSync(path.join(out, 'rom/rom.bin'))) {
  const R = fs.readFileSync(path.join(out, 'rom/rom.bin'));
  const addrOf = (off) => { for (const [a, n] of REG) { if (off < n) return a + off; off -= n; } return -1; };
  // Bytes that already differ at the first sampled poll (stack pointers, the port's own
  // scratch) are the noise floor for the later ones.
  const noise = new Set();
  if (portDump[0] && R.length >= REC) for (let k = 0; k < REC; k++) if (portDump[0][k] !== R[k]) noise.add(k);
  for (let i = 0; i < TICKS.length; i++) {
    const P = portDump[i], r = R.subarray(i * REC, (i + 1) * REC);
    if (!P || r.length < REC) { console.log(`poll ${TICKS[i]}: missing (${P ? 'rom' : 'port'})`); continue; }
    const runs = [];
    for (let k = 0; k < REC; k++) {
      if (P[k] === r[k] || (i && noise.has(k))) continue;
      const last = runs[runs.length - 1];
      if (last && k - last[1] <= 4) last[1] = k; else runs.push([k, k]);
    }
    console.log(`poll ${TICKS[i]}: ${runs.length} differing runs${i ? ' beyond the first poll\'s' : ''}`);
    for (const [lo, hi] of runs.slice(0, Number(opt('--show', 30))))
      console.log(`  ${addrOf(lo).toString(16)} +${hi - lo + 1} port ${P.subarray(lo, hi + 1).toString('hex')} rom ${r.subarray(lo, hi + 1).toString('hex')}`);
  }
}
