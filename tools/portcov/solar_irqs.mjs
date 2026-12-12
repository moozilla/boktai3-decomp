#!/usr/bin/env node
// Recorded solar timer interrupts: the ROM's hardware timing, replayed on the port.
//
// The light sensor converts over many timer 3 interrupts (Solar_OnTimerInterrupt, docs/SOLAR_SENSOR.md):
// each interrupt clocks the sensor once, a conversion latches the light level at its reset pulse
// and runs about 530 interrupts. On the GBA the timer overflows about 22 times a frame, but an
// overflow that comes while the previous one is still pending and interrupts are masked
// (SoundMainRAM in the VCount handler, mostly) is lost, so the ROM's handler runs about 20 times a
// frame. The port runs game code in no time and loses none. A sensor change therefore reaches the
// game at a different poll on the two engines (notes/port-differences-6_2026-12-06.md).
//
// A recipe's movie can carry the ROM's schedule, recorded by the harness like the pad:
//   "solarIrqs": {"recorded": "tools/portcov/solar_irqs.mjs", "syncs": [d, ...], "lux": [[N, V], ...]}
// syncs: at each entry to a solar function (solar_log.mjs SYNCS), the handler count went up by d
// since the previous one; lux: the sensor was set to V after the N-th handler call. The port
// (port/game/game.c) takes no timer interrupt of its own for the handler: at each solar function
// entry it runs the game's handler until its count is the ROM's. About one call in a thousand
// runs nested inside the previous one (IntrMain lets timer 3 interrupt its own handler); the
// optional "nested": [[N, K, A, D], ...] says handler call N came after K data accesses of the call (at depth D)
// it interrupted, the K-th at address A, and the port delivers it there (port/game/game.c,
// notes/port-differences-7_2026-12-06.md). Every ledger run records the
// schedule again on the ROM and rejects the recipe when it differs from the committed one.
//
//   node tools/portcov/solar_irqs.mjs record RECIPE.json [--write] [--wasm W]
//     replays the recipe on both engines until the ROM completes it or the schedule stops changing.
//   node tools/portcov/solar_irqs.mjs report [DIR]
//     what the record runs found (their build/portcov/solar-irqs/*/summary.json).
//   node tools/portcov/solar_irqs.mjs order RECIPE.json [--wasm W]
//     every handler call's data accesses (count and address hash) on both engines, call by call.
//   node tools/portcov/solar_irqs.mjs diff RECIPE.json [--no-schedule] [--wasm W] [--from POLL]
//     the sensor state at every poll on both engines (no comparison of anything else): the first
//     poll where the reading or the handler's state differs.
import fs from 'node:fs';
import path from 'node:path';
import { isDeepStrictEqual } from 'node:util';

import { HARNESS_LINE, parseLog, scheduleFrom, SYNCS } from './solar_log.mjs';

const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname), '../..');

function load(recipePath) {
  const recipe = JSON.parse(fs.readFileSync(recipePath, 'utf8'));
  const battery = (spec) => {
    for (const file of [`build/portcov/batteries/${spec.sha256}.sav`, `build/portcov/bank/${spec.checkpoint}.sav`])
      if (fs.existsSync(path.join(ROOT, file))) return path.join(ROOT, file);
    throw new Error(`no battery for ${JSON.stringify(spec)} (run tools/portcov/rebuild.py once)`);
  };
  const save = recipe.save ? battery(recipe.save) : null;
  const movie = recipe.keyRuns.flatMap(([key, count]) => Array(count).fill(key));
  return { recipe, save, movie };
}

// Each round replays the recipe on the port (with the schedule so far) and on the ROM, which
// records the schedule; both sample the sensor state (REGIONS) at every poll. The schedule is
// final when the ROM records again the one the port ran with, the port followed it (no stall,
// no sync ahead, every nested call delivered) and the sensor state agrees at every poll. When
// the port cannot follow a schedule the ROM reproduces, the ROM's lag VBlanks are recorded
// (vblanks.mjs; the RTC sync restarts the measurement on them) and the rounds go on.
// Returns { schedule, vblanks, settled, rounds: [{ differing, readings, first, stats, status, ... }] }.
export async function record(recipePath, { write, wasm, log: print = console.log, maxRounds = 8, keep = false } = {}) {
  const { openSession, decodeSolarSchedule, encodeSolarSchedule } = await import('../../port/agent/session.mjs');
  const { clock, lux, runRom } = await import('../autopilot/lib/rom.mjs');
  const { monitor, scriptFor } = await import('./measure.mjs');
  const { sampleSize } = await import('./projection.mjs');
  const { recordVBlanks } = await import('./vblanks.mjs');
  const { recipe, save, movie } = load(recipePath);
  const out = path.join(ROOT, 'build/portcov/solar-irqs', path.basename(recipePath, '.json'));
  fs.mkdirSync(out, { recursive: true });
  const commands = (recipe.commands ?? []).map((c) => ({ ...c }));
  const time = recipe.time ?? clock;
  // Start from the committed schedule: when it is still the ROM's, one round confirms it.
  const { recorded: _, ...committed } = decodeSolarSchedule(recipe.solarIrqs) ?? {};
  let schedule = recipe.solarIrqs ? committed : null;
  let vblanks = recipe.vblanks;
  const rounds = [];
  let settled = false;
  for (let round = 1; round <= maxRounds; round++) {
    let obs, session;
    const port = [], functions = [];
    session = await openSession({
      wasm, save, time, runClock: recipe.clock === 'running', vblanks: vblanks?.waits, solarIrqs: schedule ?? undefined,
      rtcFault: recipe.rtcFault, cablePeer: recipe.cablePeer,
      solar: recipe.initialSolar ?? lux, solarLog: recipe.solar ?? [], movie, print: () => {},
      onBoot: (g, s) => {
        obs = monitor(session, [], movie.length, null, commands);
        g.on(g.addr('Input_UpdatePadStates') & ~1, () => { if (s.frame < movie.length) port.push(sensorSample(s)); });
        // Which solar function each sync was, to name where the port's sequence leaves the ROM's.
        SYNCS.forEach((address, i) => g.on(address, () => functions.push(i)));
      },
    });
    try { session.run(function* () {}); } catch { /* a fault ends the port's polls */ }
    const o = obs.observations();
    const N = o.frames.length;
    let used = 0;
    for (let t = 0; t < N; t++) used += sampleSize(o.samples, used);
    fs.writeFileSync(path.join(out, 'portcov-expected.bin'), o.samples.subarray(0, used));
    const keys = o.frames.map((f) => movie[f]);
    const script = scriptFor({ ticks: o.frames, time, clock: recipe.clock, rtcFault: recipe.rtcFault, cablePeer: recipe.cablePeer, vblanks, solarIrqs: true,
      solar: recipe.initialSolar ?? lux, solarLog: recipe.solar ?? [] },
    commands.filter((c) => c.afterTick < N - 1), o.input, keys, 'check');
    // The sensor state at every poll, beside the projection check.
    const lines = script.split('\n');
    lines.splice(lines.findIndex((l) => l.startsWith('portcov-v3 ')) + 1, 0, sensorDump(N));
    fs.writeFileSync(path.join(out, 'harness.txt'), lines.join('\n'));
    fs.rmSync(path.join(out, 'solar.bin'), { force: true });
    try { runRom(path.join(out, 'harness.txt'), out, { save, render: false, timeout: 3_600_000 }); } catch { /* status below */ }
    const status = /^portcov-v3 (\w+) (\d+)/m.exec(fs.readFileSync(path.join(out, 'harness.log'), 'utf8'));
    const log = parseLog(fs.readFileSync(path.join(out, 'solarirqs.tsv'), 'utf8'));
    const rom = fs.existsSync(path.join(out, 'solar.bin')) ? fs.readFileSync(path.join(out, 'solar.bin')) : Buffer.alloc(0);
    const sensor = compareSensor(port, rom, o.frames);
    const stats = session.solarStats();
    // Followed to the end, as the ledger checks it (measure.mjs): a port that stops short of the
    // schedule's last syncs took another path after the final poll (reachability-carmilla-paradise-
    // scene: the ROM's RTC sync pauses the measurement there, on a lag VBlank the port lacks).
    const followed = !!stats && !stats.ahead && !stats.stalled && !stats.overrun && !stats.nestMissed &&
      stats.syncs === schedule.syncs.length;
    const done = status?.[1] === 'complete';
    const { levelPolls: _l, ...summary } = sensor;
    summary.syncDiffers = firstSyncDifference(functions, log.functions);
    rounds.push({ round, polls: N, status: status ? [status[1], Number(status[2])] : null, schedule: !!schedule,
      vblanks: vblanks?.waits.length ?? 0, stats, ...summary, handlers: log.end?.handlers, syncs: log.end?.syncs, nested: log.end?.nested });
    print(`round ${round}: port ${N} polls (${schedule ? JSON.stringify(stats) : 'no schedule'}); ` +
      `ROM ${status ? `${status[1]} at ${status[2]} polls` : 'no status'}, ` +
      `${log.end?.syncs} syncs, ${log.end?.handlers} handler calls, ${log.lux.length} sensor changes; ` +
      `sensor state differs at ${sensor.differing} of ${sensor.polls} polls (reading at ${sensor.readings}, first ${sensor.first})` +
      (summary.syncDiffers ? `; the port's syncs leave the ROM's at ${JSON.stringify(summary.syncDiffers)}` : ''));
    const next = scheduleFrom(log);
    const same = !!schedule && JSON.stringify(next.syncs) === JSON.stringify(schedule.syncs.slice(0, next.syncs.length)) &&
      JSON.stringify(next.lux) === JSON.stringify(schedule.lux.slice(0, next.lux.length)) &&
      JSON.stringify(next.nested ?? []) === JSON.stringify((schedule.nested ?? []).slice(0, (next.nested ?? []).length));
    // The ROM's script follows the port's poll frames, which can depend on the schedule the port
    // ran with: a schedule is final only when the ROM records it again under itself.
    if (!same || done) schedule = next;
    if (same && followed && sensor.differing === 0) {
      if (!done) print(`the ROM differs at poll ${Number(status?.[2]) - 1} with the schedule unchanged`);
      settled = done;
      break;
    }
    if (same && !vblanks) {
      // The ROM reproduces the schedule but the port cannot follow it: the measurement restarts
      // on the ROM's lag VBlanks (RTC sync), which the port does not have without them.
      print('the port does not follow the schedule; recording the lag VBlanks');
      vblanks = { recorded: 'tools/portcov/vblanks.mjs', waits: await recordVBlanks(recipePath, { wasm, solarIrqs: schedule, print }) };
      continue;
    }
    if (same) { print('the schedule is the ROM\'s, but the port does not follow it'); break; }
    if (round === maxRounds) print(`the schedule did not settle in ${maxRounds} rounds`);
  }
  schedule ??= { syncs: [], lux: [] };
  // The scratch of the last round is large (the projection samples, the sensor samples, the log).
  if (!keep) for (const f of ['portcov-expected.bin', 'solar.bin', 'solarirqs.tsv', 'portcov-v3.bin']) fs.rmSync(path.join(out, f), { force: true });
  const field = { recorded: 'tools/portcov/solar_irqs.mjs', ...schedule };
  fs.writeFileSync(path.join(out, 'summary.json'), JSON.stringify({ recipe: path.basename(recipePath), settled,
    vblanks: vblanks?.waits.length ?? 0, newVblanks: !!vblanks && !recipe.vblanks, syncs: schedule.syncs.length,
    nested: schedule.nested?.length ?? 0, rounds }) + '\n');
  if (write && settled) {
    updateRecipe(recipePath, { solarIrqs: encodeSolarSchedule(field), ...(vblanks ? { vblanks } : {}) });
    print(`wrote ${schedule.syncs.length} syncs, ${schedule.lux.length} sensor changes and ${schedule.nested?.length ?? 0} ` +
      `nested calls${vblanks && !recipe.vblanks ? ` and ${vblanks.waits.length} lag VBlank pairs` : ''} to ${recipePath}`);
  } else if (write) print('not written: the schedule did not settle');
  else print(JSON.stringify({ syncs: field.syncs.length, lux: field.lux, nested: field.nested?.length ?? 0 }));
  return { schedule: field, vblanks, rounds, settled };
}

// Set top-level fields of a recipe, keeping the rest of its text as written: the fields go at the
// end, one line each. When the layout cannot be kept (a replaced field spans lines), one line per
// top-level field.
function updateRecipe(recipePath, fields) {
  const text = fs.readFileSync(recipePath, 'utf8');
  const data = { ...JSON.parse(text), ...fields };
  const lines = text.trimEnd().split('\n').filter((l) => !Object.keys(fields).some((k) => l.startsWith(`  ${JSON.stringify(k)}:`)));
  let kept = null;
  if (lines.at(-1) === '}') {
    const body = lines.slice(0, -1);
    body[body.length - 1] = body.at(-1).replace(/,$/, '');
    for (const [k, v] of Object.entries(fields)) { body[body.length - 1] += ','; body.push(`  ${JSON.stringify(k)}: ${JSON.stringify(v)}`); }
    kept = body.join('\n') + '\n}\n';
    try { if (!isDeepStrictEqual(JSON.parse(kept), data)) kept = null; } catch { kept = null; }
  }
  fs.writeFileSync(recipePath, kept ?? '{\n' + Object.entries(data).map(([k, v]) => `  ${JSON.stringify(k)}: ${JSON.stringify(v)}`).join(',\n') + '\n}\n');
}

// The handler's data accesses, call by call, on both engines (notes/port-differences-8_2026-12-07.md
// section 3). A nest point is counted in data accesses, so the port's compiled handler must make
// the ROM's accesses in the ROM's order on every path, not only where a nest happened. The port
// (port_solar_trace) and the harness ("solartrace") log each call's access count and the FNV-1a
// hash of the access addresses when it returns, inner calls first; the recipe must carry a solar
// schedule, so that the two engines run the same calls. Returns the paths seen (count, hash,
// calls) and the first call that differs.
export async function order(recipePath, { wasm, out, frames } = {}) {
  const { openSession } = await import('../../port/agent/session.mjs');
  const { clock, lux, runRom } = await import('../autopilot/lib/rom.mjs');
  const { monitor, scriptFor } = await import('./measure.mjs');
  const { recipe, save, movie: whole } = load(recipePath);
  // --frames N: the first N frames of the movie only (to look at one difference again).
  const movie = frames ? whole.slice(0, frames) : whole;
  if (!recipe.solarIrqs) throw new Error(`${recipePath} has no solar schedule`);
  out ??= path.join(ROOT, 'build/portcov/solar-irqs', path.basename(recipePath, '.json') + '-order');
  fs.mkdirSync(out, { recursive: true });
  const commands = (recipe.commands ?? []).map((c) => ({ ...c }));
  const time = recipe.time ?? clock;
  const port = [];
  let pending = null, obs, session;
  session = await openSession({
    wasm, save, time, runClock: recipe.clock === 'running', vblanks: recipe.vblanks?.waits,
    solarIrqs: recipe.solarIrqs, rtcFault: recipe.rtcFault, cablePeer: recipe.cablePeer,
    solar: recipe.initialSolar ?? lux, solarLog: recipe.solar ?? [], movie,
    print: (line) => {
      const m = /^\[game\] solar call (accesses|hash) 0x([0-9a-f]+)$/.exec(line);
      if (!m) return;
      if (m[1] === 'accesses') pending = parseInt(m[2], 16);
      else { port.push([pending, parseInt(m[2], 16), session.exports.port_solar_stats ? new Uint32Array(session.memory.buffer, session.exports.port_solar_stats(), 10)[1] : 0]); pending = null; }
    },
    onBoot: (g, s) => {
      obs = monitor(session, [], movie.length, null, commands);
      s.exports.port_solar_trace(1);
    },
  });
  try { session.run(function* () {}); } catch { /* a fault ends the port's polls */ }
  const o = obs.observations();
  const N = o.frames.length;
  const keys = o.frames.map((f) => movie[f]);
  const script = scriptFor({ ticks: o.frames, time, clock: recipe.clock, rtcFault: recipe.rtcFault, cablePeer: recipe.cablePeer, vblanks: recipe.vblanks,
    solarIrqs: true, solar: recipe.initialSolar ?? lux, solarLog: recipe.solar ?? [] },
  commands.filter((c) => c.afterTick < N - 1), o.input, keys, 'check').split('\n');
  script.splice(script.findIndex((l) => l.startsWith('solarirqs ')) + 1, 0, 'solartrace');
  fs.writeFileSync(path.join(out, 'harness.txt'), script.join('\n'));
  // The projection check needs the port's samples; the accesses are what this compares.
  const { sampleSize } = await import('./projection.mjs');
  let used = 0;
  for (let t = 0; t < N; t++) used += sampleSize(o.samples, used);
  fs.writeFileSync(path.join(out, 'portcov-expected.bin'), o.samples.subarray(0, used));
  try { runRom(path.join(out, 'harness.txt'), out, { save, render: false, timeout: 3_600_000 }); } catch { /* compared below */ }
  const rom = [], romLine = [];
  const tsv = fs.readFileSync(path.join(out, 'solarirqs.tsv'), 'utf8').split('\n');
  tsv.forEach((line, i) => {
    const m = /^c (\d+) ([0-9A-F]{8})$/.exec(line);
    if (m) { rom.push([Number(m[1]), parseInt(m[2], 16)]); romLine.push(i); }
  });
  const calls = Math.min(port.length, rom.length);
  let first = -1, differing = 0;
  const paths = new Map();
  for (let i = 0; i < calls; i++) {
    const [k, h] = rom[i];
    const key = `${k} ${h.toString(16).padStart(8, '0')}`;
    const entry = paths.get(key) ?? { accesses: k, hash: key.slice(-8), calls: 0, portDiffers: 0 };
    entry.calls++;
    if (port[i][0] !== k || port[i][1] !== h) {
      entry.portDiffers++;
      differing++;
      if (first < 0) first = i;
    }
    paths.set(key, entry);
  }
  const stats = session.solarStats();
  const result = { recipe: path.basename(recipePath), polls: N, portCalls: port.length, romCalls: rom.length, calls, differing, first,
    nested: stats?.nested ?? 0, paths: [...paths.values()].sort((a, b) => a.accesses - b.accesses || b.calls - a.calls) };
  console.log(`${result.recipe}: ${calls} handler calls compared (port ${port.length}, ROM ${rom.length}), ` +
    `${paths.size} distinct access sequences, ${differing} calls differ${first >= 0 ? ` (first: call ${first}, port ${JSON.stringify(port[first])}, ROM ${JSON.stringify(rom[first])})` : ''}`);
  // Each differing call with the port's handler entry count when it returned and the ROM's log around it.
  let shown = 0;
  for (let i = 0; i < calls && shown < 8; i++) {
    if (port[i][0] === rom[i][0] && port[i][1] === rom[i][1]) continue;
    shown++;
    console.log(`call ${i}: port ${port[i][0]} accesses (entries ${port[i][2]}), ROM ${rom[i][0]}; ROM log:`);
    for (const line of tsv.slice(Math.max(0, romLine[i] - 6), romLine[i] + 3)) console.log(`    ${line}`);
  }
  for (const p of result.paths) console.log(`  ${p.accesses} accesses, hash ${p.hash}: ${p.calls} calls${p.portDiffers ? `, port differs in ${p.portDiffers}` : ''}`);
  return result;
}

// The summaries `record` left (build/portcov/solar-irqs/*/summary.json): for how many recipes the
// port's sensor state differed from the ROM's without a schedule, and whether each schedule settled.
export function report(dir = path.join(ROOT, 'build/portcov/solar-irqs')) {
  const rows = [];
  for (const name of fs.readdirSync(dir).sort()) {
    const file = path.join(dir, name, 'summary.json');
    if (fs.existsSync(file)) rows.push(JSON.parse(fs.readFileSync(file, 'utf8')));
  }
  const first = (r) => r.rounds[0] ?? {};
  const last = (r) => r.rounds.at(-1) ?? {};
  const bare = rows.filter((r) => !first(r).schedule);
  const count = (list, f) => list.filter(f).length;
  const out = {
    recipes: rows.length,
    withoutSchedule: {
      measured: bare.length,
      sensorStateDiffers: count(bare, (r) => first(r).differing > 0),
      readingDiffers: count(bare, (r) => first(r).readings > 0),
      levelDiffers: count(bare, (r) => first(r).levels > 0),
      romIncomplete: count(bare, (r) => first(r).status?.[0] !== 'complete'),
      sensorIdle: count(bare, (r) => !first(r).handlers),
    },
    settled: count(rows, (r) => r.settled),
    newVblanks: rows.filter((r) => r.newVblanks).map((r) => r.recipe),
    unsettled: rows.filter((r) => !r.settled).map((r) => ({ recipe: r.recipe, rounds: r.rounds.length, status: last(r).status,
      differing: last(r).differing, stats: last(r).stats })),
    readingDiffers: bare.filter((r) => first(r).readings > 0).map((r) => ({ recipe: r.recipe, polls: first(r).polls,
      readings: first(r).readings, levels: first(r).levels, firstReading: first(r).firstReading })),
  };
  return out;
}

// gGameState->sunIntensity (intensity) and sunLevel (level), the handler's phase, counter, saved pin and
// GPIO shadow, the measuring flag and the measurement.
const REGIONS = [['2000710+874', 4], ['30035b0', 16], ['3006a38', 4], ['3006a48', 4]];
const SAMPLE = REGIONS.reduce((n, [, size]) => n + size, 0);

// The first sync at which the port entered another solar function than the ROM (SYNCS index; 10
// is the input poll), with the poll it came in and the ROM's and port's next few.
function firstSyncDifference(port, rom) {
  const n = Math.min(port.length, rom.length);
  let poll = 0;
  for (let i = 0; i < n; i++) {
    if (port[i] !== rom[i])
      return { sync: i, poll, port: port.slice(i, i + 6), rom: rom.slice(i, i + 6) };
    if (rom[i] === SYNCS.length - 1) poll++;
  }
  return port.length === rom.length ? null : { sync: n, poll, port: port.slice(n, n + 6), rom: rom.slice(n, n + 6) };
}

function sensorSample(s) {
  const ram = new DataView(s.memory.buffer);
  const b = Buffer.alloc(SAMPLE);
  let o = 0;
  for (const [spec, size] of REGIONS) {
    const [base, offset] = spec.split('+').map((x) => parseInt(x, 16));
    const at = offset === undefined ? base : ram.getUint32(base, true) + offset;
    if ((at >= 0x02000000 && at + size <= 0x02040000) || (at >= 0x03000000 && at + size <= 0x03008000))
      b.set(new Uint8Array(s.memory.buffer, at, size), o);
    o += size;
  }
  return b;
}

const sensorDump = (polls) => `tickdump solar 0:${polls} ${REGIONS.map(([spec, size]) => `${spec}:${size.toString(16)}`).join(',')}`;

// The port's samples against the ROM's solar.bin: the polls compared and where they differ.
function compareSensor(port, rom, frames, from = 0) {
  const polls = Math.min(port.length, rom.length / SAMPLE);
  let first = -1, firstReading = -1, differing = 0, readings = 0, levels = 0, firstSample = null;
  const levelPolls = [];
  for (let t = from; t < polls; t++) {
    const a = port[t], b = rom.subarray(t * SAMPLE, (t + 1) * SAMPLE);
    if (!a.equals(b)) {
      differing++;
      if (first < 0) { first = t; firstSample = { port: a.toString('hex'), rom: Buffer.from(b).toString('hex') }; }
    }
    if (!a.subarray(0, 4).equals(b.subarray(0, 4))) { readings++; if (firstReading < 0) firstReading = t; }
    if (a.readUInt16LE(2) !== b.readUInt16LE(2)) { levels++; levelPolls.push(t); }
  }
  return { polls, differing, readings, levels, levelPolls, first, firstReading, firstSample,
    firstFrame: first < 0 ? null : frames[first], incomplete: polls < port.length };
}

function describe(b, o) {
  return `intensity ${b.readUInt16LE(o)} level ${b.readUInt16LE(o + 2)} phase ${b.readUInt32LE(o + 4)} ` +
    `counter ${b.readUInt32LE(o + 8)} pin ${b.readUInt32LE(o + 12)} shadow ${b.readUInt32LE(o + 16)} ` +
    `measuring ${b.readUInt32LE(o + 20)} result ${b.readInt32LE(o + 24)}`;
}

export async function diff(recipePath, { wasm, noSchedule = false, from = 0, out } = {}) {
  const { openSession, cablePeerLine } = await import('../../port/agent/session.mjs');
  const { clock, holdTicks, lux, runRom } = await import('../autopilot/lib/rom.mjs');
  const { recipe, save, movie } = load(recipePath);
  out ??= path.join(ROOT, 'build/portcov/solar-irqs', path.basename(recipePath, '.json') + '-diff');
  fs.mkdirSync(out, { recursive: true });
  const time = recipe.time ?? clock;
  const frames = [], port = [];
  const session = await openSession({
    wasm, save, time, runClock: recipe.clock === 'running', vblanks: recipe.vblanks?.waits, rtcFault: recipe.rtcFault, cablePeer: recipe.cablePeer,
    solarIrqs: noSchedule ? undefined : recipe.solarIrqs, solar: recipe.initialSolar ?? lux,
    solarLog: recipe.solar ?? [], movie, print: () => {}, lib: [],
    onBoot(g, s) {
      g.on(g.addr('Input_UpdatePadStates') & ~1, () => {
        if (s.frame >= movie.length) return;
        const ram = new DataView(s.memory.buffer);
        frames.push(s.frame);
        const b = Buffer.alloc(SAMPLE);
        let o = 0;
        for (const [spec, size] of REGIONS) {
          const [base, offset] = spec.split('+').map((x) => parseInt(x, 16));
          const at = offset === undefined ? base : ram.getUint32(base, true) + offset;
          if ((at >= 0x02000000 && at + size <= 0x02040000) || (at >= 0x03000000 && at + size <= 0x03008000))
            b.set(new Uint8Array(s.memory.buffer, at, size), o);
          o += size;
        }
        port.push(b);
      });
    },
  });
  try { session.run(function* () {}); } catch { /* the port's polls end here */ }
  const keys = frames.map((f) => movie[f]);
  const lines = ['trace off', ...(recipe.cablePeer === undefined ? [] : [cablePeerLine(recipe.cablePeer)]),
    `${recipe.clock === 'running' ? 'rtcrun' : 'rtc'} ${Math.floor(Date.parse(time) / 1000)}`,
    `lux ${recipe.initialSolar ?? lux}`, `fasttick ${(session.g.addr('Input_UpdatePadStates') & ~1).toString(16)}`,
    ...(recipe.vblanks ? ['vblanks 8213f80 8213fd8'] : []), HARNESS_LINE,
    `tickdump solar 0:${keys.length} ${REGIONS.map(([spec, size]) => `${spec}:${size.toString(16)}`).join(',')}`];
  let start = 0;
  for (const [frame, value] of recipe.solar ?? []) {
    let stop = start;
    while (stop < keys.length && frames[stop] < frame) stop++;
    if (stop === keys.length) break;
    lines.push(...holdTicks(keys.slice(start, stop)), `lux ${value}`);
    start = stop;
  }
  lines.push(...holdTicks(keys.slice(start)));
  fs.writeFileSync(path.join(out, 'harness.txt'), lines.join('\n') + '\n');
  fs.rmSync(path.join(out, 'solar.bin'), { force: true });
  runRom(path.join(out, 'harness.txt'), out, { save, render: false, timeout: 3_600_000 });
  const rom = fs.readFileSync(path.join(out, 'solar.bin'));
  const polls = Math.min(port.length, rom.length / SAMPLE);
  let first = -1, firstReading = -1, differing = 0, readings = 0, levels = 0;
  const levelPolls = [];
  for (let t = from; t < polls; t++) {
    const a = port[t], b = rom.subarray(t * SAMPLE, (t + 1) * SAMPLE);
    if (!a.equals(b)) {
      differing++;
      if (first < 0) first = t;
    }
    if (!a.subarray(0, 4).equals(b.subarray(0, 4))) {
      readings++;
      if (firstReading < 0) firstReading = t;
    }
    if (a.readUInt16LE(2) !== b.readUInt16LE(2)) { levels++; levelPolls.push(t); }
  }
  const show = (t) => t < 0 ? 'none' : `poll ${t} (frame ${frames[t]})\n  port ${describe(port[t], 0)}\n  ROM  ${describe(rom, t * SAMPLE)}`;
  const log = parseLog(fs.readFileSync(path.join(out, 'solarirqs.tsv'), 'utf8'));
  console.log(`${path.basename(recipePath)}: ${polls} polls compared from ${from}, ${differing} differ ` +
    `(the reading at ${readings}, the level at ${levels})` +
    `${noSchedule || !recipe.solarIrqs ? ' (port without a solar schedule)' : ' (port with the recorded schedule)'}; ` +
    `port solar stats ${JSON.stringify(session.solarStats())}; ROM ${log.end?.handlers} handler calls in ${log.end?.syncs} syncs`);
  console.log(`first difference: ${show(first)}`);
  console.log(`first reading difference (intensity or level): ${show(firstReading)}`);
  return { polls, differing, readings, levels, levelPolls, first, firstReading, frames, stats: session.solarStats(), log };
}

if (process.argv[1] && path.resolve(process.argv[1]) === path.resolve(new URL(import.meta.url).pathname)) {
  const argv = process.argv.slice(2);
  const opt = (k) => { const i = argv.indexOf(k); return i < 0 ? undefined : argv[i + 1]; };
  const { setFlagsFromString } = await import('node:v8');
  setFlagsFromString('--wasm-enforce-bounds-checks');
  if (argv[0] === 'record' && argv[1]) await record(argv[1], { write: argv.includes('--write'), wasm: opt('--wasm'), keep: argv.includes('--keep') });
  else if (argv[0] === 'diff' && argv[1])
    await diff(argv[1], { wasm: opt('--wasm'), noSchedule: argv.includes('--no-schedule'), from: Number(opt('--from') ?? 0) });
  else if (argv[0] === 'report') console.log(JSON.stringify(report(argv[1]), null, 1));
  else if (argv[0] === 'order' && argv[1]) {
    const result = await order(argv[1], { wasm: opt('--wasm'), frames: opt('--frames') && Number(opt('--frames')) });
    if (result.differing || !result.calls) process.exitCode = 1;
  } else throw new Error('Usage: solar_irqs.mjs record|diff|order RECIPE.json [--write] [--no-schedule] [--wasm W] [--from POLL]');
}
