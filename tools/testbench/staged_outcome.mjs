// Reviewed outcomes of the staged-on-both actor scenarios (`staged/KEY`).
//
// The block a scenario stages creates a task. Both engines observe that task
// by ID at every poll from the poll before the block to the last poll
// (harness `covtask`, measure.mjs `watchTask`), and the projections must agree
// byte for byte. The reviewed outcome, `staged_outcomes.json`, written by
// staged_outcomes.py and committed, names what the task does:
//
//   existence  absent at the poll before the block, present after it with its
//              update and destroy callbacks (its type); closes one poll later.
//   acts       as existence, then closes on the last poll at which the task's
//              state changed: its update callback, kill flag, position or health
//              (`changed` lists which); `destroyed` when it is gone by then.
//
// The ledger credits only functions first entered by the closing poll, and the
// outcome must not hold in the stage-omitted control.
//
// Registry actors (RoomActors, no task) are observed through the portcov-v3
// projection's room-actor rows (category, ID, position, health), which the
// strict comparison already requires to agree byte for byte on both engines at
// every poll (`staged-room-v1`): the rows new one poll after the block, then the
// same existence / acts / destroyed rule.
import fs from 'node:fs';
import { ACTOR_BYTES, ACTOR_HP_OFFSET, HEADER_BYTES, sampleSize } from '../portcov/projection.mjs';

const TASK_BYTES = 32;
const table = JSON.parse(fs.readFileSync(new URL('staged_outcomes.json', import.meta.url))).outcomes;

function row(task, tick) {
  const offset = (tick - task.first) * TASK_BYTES;
  if (offset < 0 || offset + TASK_BYTES > task.samples.length) return null;
  const bytes = task.samples.subarray(offset, offset + TASK_BYTES);
  if (!bytes[0]) return { present: 0 };
  return { present: 1, update: bytes.readUInt32LE(4), destroy: bytes.readUInt32LE(8),
    dead: bytes.readUInt16LE(2) & 1, position: [16, 20, 24].map(n => bytes.readInt32LE(n)),
    hp: bytes.readInt16LE(28) };
}

function mismatch(task, sample) {
  const seen = row(task, sample.tick);
  if (!seen) return ['present', sample.present, null];
  for (const field of ['present', 'update', 'destroy', 'dead', 'position', 'hp']) {
    if (sample[field] === undefined) continue;
    const expected = typeof sample[field] === 'string' ? parseInt(sample[field], 16) : sample[field];
    if (JSON.stringify(seen[field]) !== JSON.stringify(expected)) return [field, sample[field], seen[field] ?? null];
  }
  return null;
}

// Actor rows of one family in each poll's portcov-v3 sample: Map 'category,id' -> {position, hp}.
// Family 0: room actors (registry); 1: scene actors (slot actors the scene actor manager lists).
function roomPolls(samples, family = 0) {
  const polls = [];
  for (let offset = 0; offset < samples.length;) {
    const size = sampleSize(samples, offset);
    if (!size) break;
    const rows = new Map();
    const count = samples[offset + 19] + samples[offset + 20] + samples[offset + 21];
    for (let n = 0; n < count; n++) {
      const row = offset + HEADER_BYTES + n * ACTOR_BYTES;
      if (samples[row + 20] !== family) continue;
      rows.set(`${samples.readUInt32LE(row)},${samples.readUInt32LE(row + 4)}`, {
        position: [8, 12, 16].map(m => samples.readInt32LE(row + m)),
        hp: samples[row + 21] ? samples.readInt16LE(row + ACTOR_HP_OFFSET) : null });
    }
    polls.push(rows);
    offset += size;
  }
  return polls;
}

function roomMismatch(polls, spec, sample) {
  const rows = polls[sample.tick];
  if (!rows) return ['poll', sample.tick, null];
  const expected = sample.actors.map(a => `${a.type},${a.id}`);
  const present = spec.room.actors.map(([type, id]) => `${type},${id}`).filter(k => rows.has(k));
  if (JSON.stringify(present) !== JSON.stringify(expected)) return ['actors', expected, present];
  for (const a of sample.actors) {
    const seen = rows.get(`${a.type},${a.id}`);
    if (JSON.stringify(seen) !== JSON.stringify({ position: a.position, hp: a.hp }))
      return [`actor ${a.type},${a.id}`, { position: a.position, hp: a.hp }, seen];
  }
  return null;
}

function stagedRoomOutcome(spec) {
  const close = spec.samples.at(-1).tick;
  const holds = samples => {
    const polls = roomPolls(samples, spec.room.family ?? 0);
    return spec.samples.every(sample => !roomMismatch(polls, spec, sample));
  };
  return {
    name: 'staged-room-v1', close, effect: spec.effect,
    // The projection samples of one engine (the strict comparison makes the two equal).
    check(task, polls, engine, samples) {
      const fail = (field, expected, observed, tick = null) => ({ outcome: 'staged-room-v1', engine, tick, field,
        expected, observed });
      if (!samples) return fail('samples', 'portcov-v3 samples', null);
      if (close >= polls) return fail('close', close, polls - 1);
      const rows = roomPolls(samples, spec.room.family ?? 0);
      for (const sample of spec.samples) {
        const failed = roomMismatch(rows, spec, sample);
        if (failed) return fail(...failed, sample.tick);
      }
      return null;
    },
    holdsAtClose(task, samples) { return Boolean(samples) && holds(samples); },
  };
}

// The scene (projection header word 0) of each poll's portcov-v3 sample.
function scenePolls(samples) {
  const scenes = [];
  for (let offset = 0; offset < samples.length;) {
    const size = sampleSize(samples, offset);
    if (!size) break;
    scenes.push(samples.readUInt32LE(offset));
    offset += size;
  }
  return scenes;
}

// `staged-scene-v1`: the block moves the game to another scene. The scene one poll after
// the block, then the new scene at the closing poll (the first poll that differs).
function stagedSceneOutcome(spec) {
  const close = spec.samples.at(-1).tick;
  const mismatchAt = scenes => spec.samples.find(s => scenes[s.tick] !== s.scene);
  return {
    name: 'staged-scene-v1', close, effect: spec.effect,
    check(task, polls, engine, samples) {
      const fail = (field, expected, observed, tick = null) => ({ outcome: 'staged-scene-v1', engine, tick, field,
        expected, observed });
      if (!samples) return fail('samples', 'portcov-v3 samples', null);
      if (close >= polls) return fail('close', close, polls - 1);
      const scenes = scenePolls(samples);
      const bad = mismatchAt(scenes);
      return bad ? fail('scene', bad.scene, scenes[bad.tick] ?? null, bad.tick) : null;
    },
    holdsAtClose(task, samples) { return Boolean(samples) && !mismatchAt(scenePolls(samples)); },
  };
}

export function stagedOutcome(key) {
  const spec = table[key];
  if (!spec) return null;
  if (spec.room) return stagedRoomOutcome(spec);
  if (spec.scene) return stagedSceneOutcome(spec);
  const close = spec.samples.at(-1).tick;
  return {
    name: 'staged-task-v1', close, effect: spec.effect,
    // A failure in the scenario's own run, on one engine.
    check(task, polls, engine) {
      const fail = (field, expected, observed, tick = null) => ({ outcome: 'staged-task-v1', engine, tick, field,
        expected, observed });
      if (!task) return fail('task', spec.task, null);
      if (task.id !== spec.task.id || task.first !== spec.task.first)
        return fail('task', spec.task, { id: task.id, first: task.first });
      if (close >= polls) return fail('close', close, polls - 1);
      for (const sample of spec.samples) {
        const failed = mismatch(task, sample);
        if (failed) return fail(...failed, sample.tick);
      }
      return null;
    },
    // The whole predicate, every sample, in the stage-omitted control.
    holdsAtClose(task) {
      return Boolean(task) && task.id === spec.task.id && task.first === spec.task.first &&
        spec.samples.every(sample => !mismatch(task, sample));
    },
  };
}
