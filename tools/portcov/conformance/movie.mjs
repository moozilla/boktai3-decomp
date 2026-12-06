// A controller movie with a pinned ordinary battery and read-only probes.
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { isDeepStrictEqual } from 'node:util';
import { openSession } from '../../../port/agent/session.mjs';
import { holdTicks } from '../../autopilot/lib/rom.mjs';
import { runRomCached as runRom } from '../romcache.mjs';

const INPUT = 0x08219b24;
const GAME_STATE = 0x02000710;
const readJSON = file => JSON.parse(fs.readFileSync(file));
const expand = runs => runs.flatMap(([mask, count]) => Array(count).fill(mask));

export function loadMovie(file) {
  const movie = readJSON(file);
  const { save } = movie;
  assert(save && /^\d{4}$/.test(save.checkpoint), 'A conformance movie needs a bank battery');
  assert(!('solarBaseline' in save) && !movie.commands?.length && !movie.solar?.length,
    'The observer expects an unedited battery, fixed sensor and controller-only play');
  assert(!Number.isNaN(Date.parse(movie.time)) && Number.isInteger(movie.initialSolar) &&
    movie.initialSolar >= 0 && movie.initialSolar <= 255, 'Declare the clock and sensor');
  // The ledger generates the pinned bank under build/portcov/bank.
  const battery = [path.join('build', 'portcov', 'bank', `${save.checkpoint}.sav`),
    path.join('build', 'saves', `${save.checkpoint}.sav`)].find(file => fs.existsSync(file));
  assert(battery, `Generate bank battery ${save.checkpoint} first`);
  const expected = readJSON('tools/portcov/bank.json').find(row => row.checkpoint === save.checkpoint);
  assert.equal(save.sha256, expected?.sha256, 'Recipe battery is absent from the pinned bank');
  assert.equal(createHash('sha256').update(fs.readFileSync(battery)).digest('hex'), save.sha256, 'Wrong battery');
  return { movie, battery, frames: expand(movie.keyRuns), keys: expand(movie.tickKeyRuns) };
}

export async function playPort({ battery, movie, frames }, wasm, fields, observe) {
  const samples = [];
  let fault = null;
  const session = await openSession({
    save: battery, wasm, movie: frames, time: movie.time, solar: movie.initialSolar,
    print: line => { if (/^\[(?:fatal|hook )/.test(line)) fault ??= line; },
    onBoot(g) {
      g.on(INPUT, () => {
        const state = g.u32(GAME_STATE);
        const sample = [~g.u16(0x04000130) & 1023, state ? g.u32(state + 0x5a4) : 0];
        for (const [offset, width, source = GAME_STATE] of fields) {
          const base = source === GAME_STATE ? state : g.u32(source);
          sample.push(base ? (width === 2 ? g.s16(base + offset) : g.u32(base + offset) | 0) : 0);
        }
        samples.push(sample);
      });
      observe(g, () => samples.length - 1);
    },
  });
  session.run(function* () {});
  assert.equal(fault, null, 'Port fault or observer hook failure');
  assert.equal(session.frame, frames.length, 'Port movie ended early');
  return samples;
}

export function playRom({ battery, movie, keys }, out, fields, probes) {
  const script = path.join(out, 'harness.txt');
  const poll = ['poll', INPUT];
  const mem = fields.map(([offset, width, source = GAME_STATE]) =>
    `,${source.toString(16)}+${offset.toString(16)}:${width}`).join('');
  fs.mkdirSync(out, { recursive: true });
  fs.writeFileSync(script, [
    'trace off', `rtc ${Math.floor(Date.parse(movie.time) / 1000)}`, `lux ${movie.initialSolar}`,
    `fasttick ${INPUT.toString(16)}`,
    `tickdump samples 0:${keys.length} keyinput,02000710+5a4:4${mem}`,
    ...[poll, ...probes].map(([name, address]) => `probe ${name} ${address.toString(16)}`),
    ...holdTicks(keys), '',
  ].join('\n'));
  runRom(script, out, { save: battery, render: false, timeout: 240_000 });

  let tick = -1;
  const dump = fs.readFileSync(path.join(out, 'probes.tsv'), 'utf8');
  const events = [];
  for (const line of dump.trimEnd().split('\n').slice(1)) {
    const [, , , name, , mode, ...registers] = line.split('\t');
    assert.equal(mode, 'thumb');
    if (name === 'poll') tick++;
    else events.push({ tick, name, args: registers.map(word => Number.parseInt(word, 16)) });
  }
  assert.equal(tick + 1, keys.length, 'ROM poll count differs from the recipe');
  const bytes = fs.readFileSync(path.join(out, 'samples.bin'));
  const stride = 6 + fields.reduce((sum, [, width]) => sum + width, 0);
  assert.equal(bytes.length, keys.length * stride, 'Incomplete ROM samples');
  const samples = keys.map((_, i) => {
    const start = i * stride;
    const sample = [~bytes.readUInt16LE(start) & 1023, bytes.readUInt32LE(start + 2)];
    let offset = start + 6;
    for (const [, width] of fields) {
      sample.push(width === 2 ? bytes.readInt16LE(offset) : bytes.readInt32LE(offset));
      offset += width;
    }
    return sample;
  });
  return { samples, events };
}

export function compare(actual, expected, label) {
  let index = actual.findIndex((value, i) => !isDeepStrictEqual(value, expected[i]));
  if (index < 0 && actual.length < expected.length) index = actual.length;
  assert(index < 0,
    `${label} at index ${index}: got ${JSON.stringify(actual[index])}, expected ${JSON.stringify(expected[index])}`);
}

export function verifySamples(port, rom, keys, finalScene) {
  compare(port.map(row => row[0]), keys, 'Port controller differs from the recipe at poll');
  compare(rom.map(row => row[0]), keys, 'ROM controller differs from the recipe at poll');
  compare(port, rom, 'Port and ROM observation differs at poll');
  assert.equal(port.at(-1)[1], finalScene, 'Wrong scene at the closing observation');
}
