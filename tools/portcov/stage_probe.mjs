// Port-only probe for writing staged-on-both recipes (tools/portcov/stage_recipe.py).
// Reads a recipe job on stdin ({save, movie, portcov}), replays it with the ledger's
// own monitor (the same runblock/callproc staging), and prints one JSON line:
// the poll count, per-poll [frame, scene, story, presence], the staged proofs, any
// fault, and the fields of the named scene observer at every poll.
// Nothing here is evidence: the ledger replays the written recipe on both engines.
import fs from 'node:fs';
import { setFlagsFromString } from 'node:v8';
import { openSession } from '../../port/agent/session.mjs';
import { clock, lux } from '../autopilot/lib/rom.mjs';
import { monitor } from './measure.mjs';
import { describeSample, sampleSize } from './projection.mjs';
import { GAME_STATE, isCustomField, readCustomField, sceneObservers } from './scene_observers.mjs';

setFlagsFromString('--wasm-enforce-bounds-checks');

const job = JSON.parse(fs.readFileSync(0, 'utf8'));
const source = job.movie;
const movie = source.keyRuns.flatMap(([key, count]) => Array(count).fill(key));
const layout = job.observer ? sceneObservers[job.observer] : [];
const ram = (memory, address, bytes) => address >= 0x02000000 && address + bytes <= 0x02040000;
function read(memory, field) {
  const { base = GAME_STATE, offset, bytes, read: kind, pointer } = field;
  if (isCustomField(field)) {
    const raw = readCustomField(memory, field);
    return /Int/.test(kind) && !/UInt/.test(kind) ? (raw << (32 - 8 * bytes)) >> (32 - 8 * bytes) : raw;
  }
  if (pointer) return memory.getUint32(pointer, true) ? 1 : 0;
  const owner = memory.getUint32(base, true);
  if (!ram(memory, owner + offset, bytes)) return null;
  const method = { readUInt8: 'getUint8', readInt8: 'getInt8', readUInt16LE: 'getUint16', readInt16LE: 'getInt16',
    readUInt32LE: 'getUint32', readInt32LE: 'getInt32' }[kind];
  return memory[method](owner + offset, true);
}
const values = [];
const capture = { capture(memory, tick) { values[tick] = layout.map(field => read(memory, field)); } };
const functions = JSON.parse(fs.readFileSync(job.portcov.functions));
let observer, fault, fatal;
const session = await openSession({
  wasm: job.portcov.wasm, save: job.save, time: source.time ?? clock, runClock: source.clock === 'running', vblanks: source.vblanks?.waits, solar: source.initialSolar ?? lux,
  solarLog: source.solar ?? [], movie,
  print: line => { if (line.startsWith('[fatal]')) fatal ??= line; },
  onBoot: () => { observer = monitor(session, functions, movie.length, null, source.commands ?? [], capture); },
});
try { session.run(function* () {}); } catch (error) { fault = String(error.stack || error); }
const obs = observer.observations();
const coverage = observer.coverage();
const timeline = [], described = [];
for (let tick = 0, start = 0; tick < obs.frames.length; tick++) {
  const size = sampleSize(obs.samples, start);
  const sample = describeSample(obs.samples.subarray(start, start + size));
  timeline.push([obs.frames[tick], sample.scene, sample.story, sample.presence, sample.playerLife, sample.position,
    sample.actors.map(a => `${a.family}:${a.type.toString(16)}:${a.id}`).join(' ')]);
  described.push(sample);
  start += size;
}
console.log(JSON.stringify({ polls: obs.frames.length, frames: session.frame, fault: fatal && fault ? `${fatal}\n${fault}` : fault ?? fatal, error: obs.error ?? null,
  staged: obs.staged ?? null, applied: obs.applied, timeline, fields: layout.map(f => f.name), values,
  samples: (job.describe ?? []).map(t => described[t < 0 ? described.length + t : t]),
  entered: coverage.firstTicks.map(([address, tick]) => [address.toString(16), tick]) }));
