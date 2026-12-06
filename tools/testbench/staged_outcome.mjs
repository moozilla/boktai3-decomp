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
import fs from 'node:fs';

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

export function stagedOutcome(key) {
  const spec = table[key];
  if (!spec) return null;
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
