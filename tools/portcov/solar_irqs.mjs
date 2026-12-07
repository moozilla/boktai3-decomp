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
// optional "nested": [[N, K, A], ...] says handler call N came after K data accesses of the call
// it interrupted, the K-th at address A, and the port delivers it there (port/game/game.c,
// notes/port-differences-7_2026-12-06.md). Every ledger run records the
// schedule again on the ROM and rejects the recipe when it differs from the committed one.
//
//   node tools/portcov/solar_irqs.mjs record RECIPE.json [--write] [--wasm W]
//     replays the recipe on both engines until the ROM completes it or the schedule stops changing.
//   node tools/portcov/solar_irqs.mjs diff RECIPE.json [--no-schedule] [--wasm W] [--from POLL]
//     the sensor state at every poll on both engines (no comparison of anything else): the first
//     poll where the reading or the handler's state differs.
import fs from 'node:fs';
import path from 'node:path';

import { HARNESS_LINE, parseLog, scheduleFrom } from './solar_log.mjs';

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

async function record(recipePath, { write, wasm }) {
  const { openSession } = await import('../../port/agent/session.mjs');
  const { clock, lux, runRom } = await import('../autopilot/lib/rom.mjs');
  const { monitor, scriptFor } = await import('./measure.mjs');
  const { sampleSize } = await import('./projection.mjs');
  const { recipe, save, movie } = load(recipePath);
  const out = path.join(ROOT, 'build/portcov/solar-irqs', path.basename(recipePath, '.json'));
  fs.mkdirSync(out, { recursive: true });
  const commands = (recipe.commands ?? []).map((c) => ({ ...c }));
  const time = recipe.time ?? clock;
  // Start from the committed schedule: when it is still the ROM's, one round confirms it.
  const { recorded: _, ...committed } = recipe.solarIrqs ?? {};
  let schedule = recipe.solarIrqs ? committed : { syncs: [], lux: [] };
  for (let round = 1; round <= 8; round++) {
    let obs, session;
    session = await openSession({
      wasm, save, time, runClock: recipe.clock === 'running', vblanks: recipe.vblanks?.waits, solarIrqs: schedule,
      rtcFault: recipe.rtcFault,
      solar: recipe.initialSolar ?? lux, solarLog: recipe.solar ?? [], movie, print: () => {},
      onBoot: () => { obs = monitor(session, [], movie.length, null, commands); },
    });
    try { session.run(function* () {}); } catch { /* a fault ends the port's polls */ }
    const o = obs.observations();
    const N = o.frames.length;
    let used = 0;
    for (let t = 0; t < N; t++) used += sampleSize(o.samples, used);
    fs.writeFileSync(path.join(out, 'portcov-expected.bin'), o.samples.subarray(0, used));
    const keys = o.frames.map((f) => movie[f]);
    const script = scriptFor({ ticks: o.frames, time, clock: recipe.clock, rtcFault: recipe.rtcFault, vblanks: recipe.vblanks, solarIrqs: true,
      solar: recipe.initialSolar ?? lux, solarLog: recipe.solar ?? [] },
    commands.filter((c) => c.afterTick < N - 1), o.input, keys, 'check');
    fs.writeFileSync(path.join(out, 'harness.txt'), script);
    try { runRom(path.join(out, 'harness.txt'), out, { save, render: false, timeout: 3_600_000 }); } catch { /* status below */ }
    const status = /^portcov-v3 (\w+) (\d+)/m.exec(fs.readFileSync(path.join(out, 'harness.log'), 'utf8'));
    const log = parseLog(fs.readFileSync(path.join(out, 'solarirqs.tsv'), 'utf8'));
    const stats = session.solarStats();
    console.log(`round ${round}: port ${N} polls (${JSON.stringify(stats)}); ROM ${status ? `${status[1]} at ${status[2]} polls` : 'no status'}, ` +
      `${log.end.syncs} syncs, ${log.end.handlers} handler calls, ${log.lux.length} sensor changes`);
    const next = scheduleFrom(log);
    const same = JSON.stringify(next.syncs) === JSON.stringify(schedule.syncs.slice(0, next.syncs.length)) &&
      JSON.stringify(next.lux) === JSON.stringify(schedule.lux.slice(0, next.lux.length)) &&
      JSON.stringify(next.nested ?? []) === JSON.stringify((schedule.nested ?? []).slice(0, (next.nested ?? []).length));
    const done = status?.[1] === 'complete';
    // The ROM's script follows the port's poll frames, which can depend on the schedule the port
    // ran with: a schedule is final only when the ROM records it again under itself.
    if (!same || done) schedule = next;
    if (same) {
      if (!done) console.log(`the ROM differs at poll ${Number(status?.[2]) - 1} with the schedule unchanged`);
      break;
    }
    if (round === 8) console.log('the schedule did not settle in 8 rounds');
  }
  const field = { recorded: 'tools/portcov/solar_irqs.mjs', ...schedule };
  if (write) {
    const data = JSON.parse(fs.readFileSync(recipePath, 'utf8'));
    data.solarIrqs = field;
    // One line per top-level field: the schedule is long.
    fs.writeFileSync(recipePath, '{\n' + Object.entries(data).map(([k, v]) => ` ${JSON.stringify(k)}: ${JSON.stringify(v)}`).join(',\n') + '\n}\n');
    console.log(`wrote ${schedule.syncs.length} syncs and ${schedule.lux.length} sensor changes to ${recipePath}`);
  } else console.log(JSON.stringify({ syncs: field.syncs.length, lux: field.lux }));
}

// gGameState->unk874 (intensity) and unk876 (level), the handler's phase, counter, saved pin and
// GPIO shadow, the measuring flag and the measurement.
const REGIONS = [['2000710+874', 4], ['30035b0', 16], ['3006a38', 4], ['3006a48', 4]];
const SAMPLE = REGIONS.reduce((n, [, size]) => n + size, 0);

function describe(b, o) {
  return `intensity ${b.readUInt16LE(o)} level ${b.readUInt16LE(o + 2)} phase ${b.readUInt32LE(o + 4)} ` +
    `counter ${b.readUInt32LE(o + 8)} pin ${b.readUInt32LE(o + 12)} shadow ${b.readUInt32LE(o + 16)} ` +
    `measuring ${b.readUInt32LE(o + 20)} result ${b.readInt32LE(o + 24)}`;
}

export async function diff(recipePath, { wasm, noSchedule = false, from = 0, out } = {}) {
  const { openSession } = await import('../../port/agent/session.mjs');
  const { clock, holdTicks, lux, runRom } = await import('../autopilot/lib/rom.mjs');
  const { recipe, save, movie } = load(recipePath);
  out ??= path.join(ROOT, 'build/portcov/solar-irqs', path.basename(recipePath, '.json') + '-diff');
  fs.mkdirSync(out, { recursive: true });
  const time = recipe.time ?? clock;
  const frames = [], port = [];
  const session = await openSession({
    wasm, save, time, runClock: recipe.clock === 'running', vblanks: recipe.vblanks?.waits, rtcFault: recipe.rtcFault,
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
  const lines = ['trace off', `${recipe.clock === 'running' ? 'rtcrun' : 'rtc'} ${Math.floor(Date.parse(time) / 1000)}`,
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
  if (argv[0] === 'record' && argv[1]) await record(argv[1], { write: argv.includes('--write'), wasm: opt('--wasm') });
  else if (argv[0] === 'diff' && argv[1])
    await diff(argv[1], { wasm: opt('--wasm'), noSchedule: argv.includes('--no-schedule'), from: Number(opt('--from') ?? 0) });
  else throw new Error('Usage: solar_irqs.mjs record|diff RECIPE.json [--write] [--no-schedule] [--wasm W] [--from POLL]');
}
