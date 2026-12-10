#!/usr/bin/env node
// Recorded lag VBlanks: the ROM's hardware timing, replayed on the port.
//
// On the GBA the game's frame (TaskSystem_RunFrame) starts with a wait for VBlank
// (InterruptsAndVideo_WaitForVBlank, 08213F80). When a frame's work takes longer than
// one display frame, the VBlank interrupt fires while the game is still working: the
// handler (InterruptsAndVideo_OnVBlank, 08213FD8) runs sound, the sun clock
// (SunClock_TickFrame) and gVBlankFrameCounter once more, and the next wait waits for the
// following VBlank. The port runs game code in no time and has no such "lag" VBlanks, so
// everything counted per VBlank drifts (notes/port-differences-5_2026-12-06.md).
//
// A recipe's movie can carry the ROM's schedule, recorded by the harness like the pad:
//   "vblanks": {"recorded": "tools/portcov/vblanks.mjs", "waits": [[K, N], ...]}
// (K, N): at the K-th entry to the frame wait the VBlank handler had run N times; between
// listed pairs each wait adds one. The port (port/game/game.c port_lag_enter) runs whole
// extra frames at a wait until its own handler count reaches the ROM's. Every ledger run
// records the schedule again on the ROM (harness "vblanks") and rejects the recipe when it
// differs from the committed one, so the input stays a measurement of the ROM.
//
//   node tools/portcov/vblanks.mjs record RECIPE.json [--write] [--wasm W]
//     replays the recipe on both engines (port with the schedule so far, ROM recording it),
//     until the ROM completes the movie or stops changing; --write stores the schedule;
//     --confirm runs a second round with the schedule when the first completed without it.
import fs from 'node:fs';
import path from 'node:path';

import { HARNESS_LINE, parseLog, pollCounts } from './vblank_log.mjs';

async function record(recipePath, opts) {
  const waits = await recordVBlanks(recipePath, opts);
  const { write } = opts;
  const field = { recorded: 'tools/portcov/vblanks.mjs', waits };
  if (write) {
    const text = fs.readFileSync(recipePath, 'utf8');
    const data = JSON.parse(text);
    data.vblanks = field;
    fs.writeFileSync(recipePath, JSON.stringify(data, null, 1) + '\n');
    console.log(`wrote ${waits.length} pairs to ${recipePath}`);
  } else console.log(JSON.stringify(field));
}

// The lag VBlank pairs the ROM records for a recipe; solarIrqs overrides the recipe's solar
// schedule (solar_irqs.mjs records the two together).
export async function recordVBlanks(recipePath, { wasm, confirm, solarIrqs, print = console.log }) {
  const { openSession, cablePeerLine, rtcFaultLine } = await import('../../port/agent/session.mjs');
  const { HARNESS_LINE: SOLAR_LINE } = await import('./solar_log.mjs');
  const { clock, holdTicks, lux, runRom } = await import('../autopilot/lib/rom.mjs');
  const { monitor } = await import('./measure.mjs');
  const { sampleSize } = await import('./projection.mjs');
  const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname), '../..');
  const recipe = JSON.parse(fs.readFileSync(recipePath, 'utf8'));
  if (solarIrqs) recipe.solarIrqs = solarIrqs;
  const out = path.join(ROOT, 'build/portcov/vblanks', path.basename(recipePath, '.json'));
  fs.mkdirSync(out, { recursive: true });
  const battery = (spec) => {
    for (const file of [`build/portcov/batteries/${spec.sha256}.sav`, `build/portcov/bank/${spec.checkpoint}.sav`])
      if (fs.existsSync(path.join(ROOT, file))) return path.join(ROOT, file);
    throw new Error(`no battery for ${JSON.stringify(spec)} (run tools/portcov/rebuild.py once)`);
  };
  const save = recipe.save ? battery(recipe.save) : null;
  const movie = recipe.keyRuns.flatMap(([key, count]) => Array(count).fill(key));
  const commands = (recipe.commands ?? []).map((c) => ({ ...c }));
  const time = recipe.time ?? clock;
  let waits = [];
  for (let round = 1; round <= 8; round++) {
    let obs, session;
    session = await openSession({
      wasm, save, time, runClock: recipe.clock === 'running', vblanks: waits, rtcFault: recipe.rtcFault, cablePeer: recipe.cablePeer,
      solarIrqs: recipe.solarIrqs, solar: recipe.initialSolar ?? lux,
      solarLog: recipe.solar ?? [], movie, print: () => {},
      onBoot: () => { obs = monitor(session, [], movie.length, null, commands); },
    });
    try { session.run(function* () {}); } catch { /* a fault ends the port's polls */ }
    const o = obs.observations();
    // The port's polling frames give each poll its keys (as the ledger does without skipPollFrames).
    const readFrames = o.frames;
    const N = o.frames.length;
    let used = 0;
    for (let t = 0; t < N; t++) used += sampleSize(o.samples, used);
    fs.writeFileSync(path.join(out, 'portcov-expected.bin'), o.samples.subarray(0, used));
    const keys = readFrames.slice(0, N).map((f) => movie[f]);
    const lines = ['trace off', ...(recipe.cablePeer === undefined ? [] : [cablePeerLine(recipe.cablePeer)]),
    `${recipe.clock === 'running' ? 'rtcrun' : 'rtc'} ${Math.floor(Date.parse(time) / 1000)}`,
      ...(recipe.rtcFault ? [rtcFaultLine(recipe.rtcFault)] : []),
      `lux ${recipe.initialSolar ?? lux}`, `fasttick ${o.input.toString(16)}`, HARNESS_LINE,
      ...(recipe.solarIrqs ? [SOLAR_LINE] : []), `portcov-v3 ${N} check`,
      ...commands.filter((c) => c.afterTick < N - 1).map(({ afterTick, op, procedure, args = [], address, bytes }) =>
        (op === 'runblock' ? ['covblock', afterTick, address.toString(16), bytes] : ['covcall', afterTick, procedure, ...args]).join(' '))];
    let start = 0;
    for (const [frame, value] of recipe.solar ?? []) {
      let stop = start;
      while (stop < keys.length && readFrames[stop] < frame) stop++;
      if (stop === keys.length) break;
      lines.push(...holdTicks(keys.slice(start, stop)), `lux ${value}`);
      start = stop;
    }
    lines.push(...holdTicks(keys.slice(start)));
    fs.writeFileSync(path.join(out, 'harness.txt'), lines.join('\n') + '\n');
    try { runRom(path.join(out, 'harness.txt'), out, { save, render: false, timeout: 3_600_000 }); } catch { /* status below */ }
    const status = /^portcov-v3 (\w+) (\d+)/m.exec(fs.readFileSync(path.join(out, 'harness.log'), 'utf8'));
    const log = parseLog(fs.readFileSync(path.join(out, 'vblanks.tsv'), 'utf8'));
    const lag = session.lagStats();
    const counts = pollCounts(log);
    print(`vblanks round ${round}: port ${N} polls (extra frames ${lag.extra}, ahead ${lag.ahead}, stalled ${lag.stalled}); ` +
      `ROM ${status ? `${status[1]} at ${status[2]} polls` : 'no status'}, ${log.end.waits} waits, ` +
      `${log.waits.length} lag pairs, handler ${counts[0]} at poll 0, ${counts[counts.length - 1]} at poll ${counts.length - 1}`);
    const known = waits.filter(([k]) => k < log.end.waits);
    const same = JSON.stringify(known) === JSON.stringify(log.waits);
    waits = [...log.waits, ...waits.filter(([k]) => k >= log.end.waits)];
    // --confirm: a movie that completes without the schedule the ROM just recorded runs once
    // more with it, so the two conditions can be compared (tools/portcov/vblank_scan.mjs).
    if (confirm && status?.[1] === 'complete' && !same && round === 1) continue;
    if (status?.[1] === 'complete' || same) {
      if (status?.[1] !== 'complete') print(`the ROM differs at poll ${Number(status?.[2]) - 1} with the schedule unchanged`);
      break;
    }
  }
  return waits;
}

if (process.argv[1] && path.resolve(process.argv[1]) === path.resolve(new URL(import.meta.url).pathname)) {
  const argv = process.argv.slice(2);
  const opt = (k) => { const i = argv.indexOf(k); return i < 0 ? undefined : argv[i + 1]; };
  if (argv[0] !== 'record' || !argv[1]) throw new Error('Usage: vblanks.mjs record RECIPE.json [--write] [--wasm W]');
  const { setFlagsFromString } = await import('node:v8');
  setFlagsFromString('--wasm-enforce-bounds-checks');
  await record(argv[1], { write: argv.includes('--write'), confirm: argv.includes('--confirm'), wasm: opt('--wasm') });
}
