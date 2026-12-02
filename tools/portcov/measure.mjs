// One strict interval runs from boot through the final observed input poll.
import fs from 'node:fs';
import path from 'node:path';
import { holdTicks, runRom } from '../autopilot/lib/rom.mjs';
import { describeSample, HEADER_BYTES, KEYS_OFFSET, MAX_SAMPLE_BYTES, project, PROJECTION, sampleSize } from './projection.mjs';

const ROM = 0x08000000;

export function monitor(session, functions, maxPolls, blocks, commands = [], outcome) {
  session.setCoverage(true, { firstTicks: true });
  let samples = Buffer.alloc(Math.min(maxPolls, 2048) * HEADER_BYTES), used = 0;
  const frames = [], scenes = new Map();
  const memory = new DataView(session.memory.buffer);
  const input = session.g.addr('Input_UpdatePadStates') & ~1;
  let applied = 0, executing = false, error;
  if (commands.length) session.g.on('TaskSystem_RunFrame', () => {
    while (!error && applied < commands.length && commands[applied].afterTick < frames.length) {
      const { afterTick, procedure } = commands[applied];
      if (afterTick + 1 !== frames.length) {
        error = `Missed scheduler boundary after poll ${afterTick}`;
        break;
      }
      executing = true;
      try {
        session.g.fn.Script_Call(procedure, 0);
        applied++;
      } catch (failure) {
        error = failure.message;
      } finally {
        executing = false;
      }
    }
  });
  session.g.on(input, () => {
    outcome?.capture(memory, frames.length);
    if (executing) error = 'A staged procedure crossed an input boundary';
    if (used + MAX_SAMPLE_BYTES > samples.length) {
      const larger = Buffer.alloc(Math.max(used + MAX_SAMPLE_BYTES, samples.length * 2));
      samples.copy(larger, 0, 0, used);
      samples = larger;
    }
    const sample = samples.subarray(used, used + MAX_SAMPLE_BYTES);
    const size = project(memory, sample);
    if (size) {
      used += size;
      const scene = sample.readUInt32LE();
      if (scene && !scenes.has(scene)) scenes.set(scene, frames.length);
    } else {
      error ??= `Invalid live projection at input poll ${frames.length}`;
    }
    frames.push(session.frame);
    session.setCoverageTick(frames.length);
  });
  return {
    observations() {
      return { input, frames, samples: samples.subarray(0, used), applied, error };
    },
    coverage() {
      const hits = session.coverageTicks();
      const firstTicks = functions.flatMap(a => hits[(a - ROM) >>> 1] ? [[a, hits[(a - ROM) >>> 1] - 1]] : []);
      let blockHits;
      if (blocks) {
        const map = new Uint8Array(session.memory.buffer, blocks.base, blocks.count);
        const packed = Buffer.alloc(Math.ceil(map.length / 8));
        for (let i = 0; i < map.length; i++) if (map[i]) packed[i >> 3] |= 1 << (i & 7);
        blockHits = packed.toString('base64');
      }
      return { firstTicks, blockHits, scenes: [...scenes] };
    },
  };
}

function reject(status, reason, details = {}) {
  return { projection: PROJECTION, status, through: -1, reason, ...details };
}

export function validatePort(observations, keys, commands, completed) {
  const { samples, frames, error, applied } = observations;
  if (!completed || error) return reject('incomplete', error ?? 'Port playback did not complete');
  if (keys.length < 2 || frames.length !== keys.length)
    return reject('incomplete', `Expected ${keys.length} complete polls, observed ${frames.length}`);
  if (applied !== commands.length) return reject('incomplete', 'A staged command did not run');
  let offset = 0;
  for (let tick = 0; tick < keys.length; tick++) {
    const size = sampleSize(samples, offset);
    if (!size) return reject('incomplete', `Missing port observation at input poll ${tick}`);
    const actual = samples.readUInt16LE(offset + KEYS_OFFSET);
    if (actual !== keys[tick])
      return reject('different', 'Port input disagreed with the recipe',
        { tick, frame: frames[tick], changes: { keys: { port: actual, expected: keys[tick] } } });
    offset += size;
  }
  if (offset !== samples.length) return reject('incomplete', 'Extra bytes after the final port observation');
  return null;
}

export function validateRom(observations, romSamples, footer, polls, stageCount) {
  const { frames, samples } = observations;
  if (!footer || footer.polls > polls)
    return reject('incomplete', 'Missing ROM observations or staged commands');
  if (footer.status === 'different' && footer.polls > 0) {
    const tick = footer.polls - 1;
    let start = 0;
    for (let earlier = 0; earlier < tick; earlier++) {
      const size = sampleSize(samples, start);
      if (!size) return reject('incomplete', 'Missing observations before the divergent poll');
      start += size;
    }
    const portSize = sampleSize(samples, start), romSize = sampleSize(romSamples, start);
    if (!portSize || !romSize || start + romSize !== romSamples.length ||
        !samples.subarray(0, start).equals(romSamples.subarray(0, start)))
      return reject('incomplete', 'Missing or inconsistent ROM observations');
    const port = describeSample(samples.subarray(start, start + portSize));
    const rom = describeSample(romSamples.subarray(start, start + romSize));
    const changes = Object.fromEntries(Object.keys(port).filter(key => JSON.stringify(port[key]) !== JSON.stringify(rom[key]))
      .map(key => [key, { port: port[key], rom: rom[key] }]));
    return reject('different', 'Projection differs', { tick, frame: frames[tick], changes });
  }
  if (footer.status !== 'complete' || footer.polls !== polls || footer.commands !== stageCount ||
      samples.length !== romSamples.length || !samples.equals(romSamples))
    return reject('incomplete', 'ROM interval did not complete with every observation equal');
  return { projection: PROJECTION, status: 'match', through: polls - 1 };
}

function scriptFor({ ticks, time, solar, solarLog, outcome }, commands, input, keys, mode) {
  const lines = ['trace off', `rtc ${Math.floor(Date.parse(time) / 1000)}`, `lux ${solar}`,
    `fasttick ${input.toString(16)}`, `${PROJECTION} ${keys.length} ${mode}`,
    ...commands.map(({ afterTick, procedure }) => `covcall ${afterTick} ${procedure}`)];
  if (outcome && mode === 'trace') lines.push(outcome.command);
  let start = 0;
  for (const [frame, value] of solarLog) {
    let stop = start;
    while (stop < keys.length && ticks[stop] < frame) stop++;
    if (stop === keys.length) break;
    lines.push(...holdTicks(keys.slice(start, stop)), `lux ${value}`);
    start = stop;
  }
  return [...lines, ...holdTicks(keys.slice(start)), ''].join('\n');
}

function romProjection(observations, replay, commands, keys, out, timeout, mode) {
  fs.mkdirSync(out, { recursive: true });
  const script = path.join(out, 'harness.txt');
  const dump = path.join(out, `${PROJECTION}.bin`);
  fs.rmSync(dump, { force: true });
  if (mode === 'trace') replay.outcome?.clearRom(out);
  fs.writeFileSync(path.join(out, 'portcov-expected.bin'), observations.samples);
  fs.writeFileSync(script, scriptFor(replay, commands, observations.input, keys, mode));
  try {
    runRom(script, out, { save: replay.save, render: false, timeout, coverage: mode === 'trace' ? 'exec' : false });
    const log = fs.readFileSync(path.join(out, 'harness.log'), 'utf8');
    const match = new RegExp(`^${PROJECTION} (\\w+) (\\d+) (\\d+)$`, 'm').exec(log);
    const footer = match && { status: match[1], polls: Number(match[2]), commands: Number(match[3]) };
    const samples = fs.readFileSync(dump);
    return validateRom(observations, samples, footer, keys.length, commands.length);
  } catch (failure) {
    return reject('error', failure.message);
  }
}

export function verifyStrict(observations, replay, entries, coverage, completed, out, timeout) {
  const commands = replay.commands ?? [];
  const expected = replay.expected ?? replay.ticks.map(f => replay.movie[f] ?? 0);
  const invalid = validatePort(observations, expected, commands, completed);
  if (invalid) return invalid;
  // The trace checks the projection online, so a divergent movie stops at
  // its first bad poll and a passing movie needs only one ROM run.
  const romOut = path.join(out, 'rom');
  const result = romProjection(observations, replay, commands, expected, romOut, timeout, 'trace');
  if (result.status !== 'match') return result;
  try {
    const outcome = replay.outcome?.verify(romOut);
    if (outcome?.status) return { projection: PROJECTION, ...outcome };
    const rom = fs.readFileSync(path.join(romOut, 'total.exec'));
    const iwram = fs.readFileSync(path.join(romOut, 'total.iwram_exec'));
    if (rom.length !== 0x800000 || iwram.length !== 0x4000) throw new Error('Incomplete ROM execution map');
    const byTrace = new Map(entries.filter(e => e.original).map(e => [e.trace, e]));
    const strict = [];
    for (const [trace, first] of coverage.firstTicks) {
      const entry = byTrace.get(trace);
      if (!entry || first > result.through) continue;
      const mode = entry.thumb ? 1 : 2;
      const relocated = entry.rom >= 0x08000350 && entry.rom < 0x0800145c;
      if (rom[(entry.rom - ROM) >>> 1] & mode ||
          relocated && iwram[(entry.rom - 0x08000350) >>> 1] & mode)
        strict.push(entry.rom);
    }
    return { ...result, ...outcome, entries: strict };
  } catch (failure) {
    return reject('error', failure.message);
  }
}
