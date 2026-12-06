import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { setFlagsFromString } from 'node:v8';
import { execute } from './scenario.mjs';
import { verifyRom } from './replay.mjs';

// As in tools/portcov/run.mjs: an out-of-range wasm access traps with a stack
// instead of killing the process with SIGBUS.
setFlagsFromString('--wasm-enforce-bounds-checks');

// The runner's IPC channel carries heartbeats only; it must not keep the worker alive.
process.channel?.unref();

const [modulePath, out, opts] = process.argv.slice(2);
const { parameters, frameLimit, rom, romTimeout, portcov } = JSON.parse(opts);
const write = (name, object) => {
  const file = path.join(out, name);
  fs.writeFileSync(file + '.new', JSON.stringify(object, null, 2) + '\n');
  fs.renameSync(file + '.new', file);
};

// The ROM's task observations, in the port's layout (tools/emu/harness.c cov_task).
function readTask(file, port) {
  return port && fs.existsSync(file) ? { ...port, samples: fs.readFileSync(file) } : null;
}

try {
  const mod = await import(pathToFileURL(modulePath));
  const definition = typeof mod.default === 'function' ? mod.default(parameters) : mod.default;
  let measure, observe, entries;
  if (portcov) {
    measure = await import('../portcov/measure.mjs');
    const functions = JSON.parse(fs.readFileSync(portcov.functions));
    entries = JSON.parse(fs.readFileSync(portcov.trace)).entries;
    const blocks = portcov.blocks && JSON.parse(fs.readFileSync(portcov.blocks));
    observe = (session, limit) => measure.monitor(session, functions, limit, blocks, [], undefined, undefined,
      { tasks: Boolean(parameters?.staged) });
  }
  // Heartbeat for the runner's stall verdict: every 60th frame while the port runs.
  const result = await execute(definition, { out, frameLimit, observe, wasm: portcov?.wasm,
    onProgress: info => write('progress.json', info),
    onFrame: frame => { if (frame % 60 === 0) process.send?.({ frame }); } });
  process.send?.({ done: true });
  write('movie.json', result.replay);
  const { replay, observer, ...summary } = result;
  if (observer) Object.assign(summary, observer.coverage());
  write('result.json', summary);
  if (!portcov) summary.rom = rom ? verifyRom(result, out, { timeout: romTimeout }) : { status: 'disabled' };
  else {
    const commands = replay.commands ?? [];
    summary.kind = result.mutations.length ? 'port-only' : commands.length ? 'staged-on-both' : 'play';
    if (result.mutations.length) summary.rom = { status: 'port-only', through: -1, reasons: result.mutations };
    else if (observer) {
      const observations = observer.observations();
      summary.polls = observations.frames.length;
      if (observations.task) {
        // The staged task's life on the port, poll by poll, for tools/testbench/staged_outcomes.py.
        replay.taskWatch = { id: observations.task.id, first: observations.task.first, fields: observations.task.fields };
        summary.task = { ...replay.taskWatch, last: summary.polls - 1 };
        fs.writeFileSync(path.join(out, 'staged-task-port.bin'), observations.task.samples);
      }
      summary.rom = measure.verifyStrict(observations, replay, entries, summary, result.status === 'pass', out, romTimeout);
      const { stagedOutcome } = await import('./staged_outcome.mjs');
      const expected = parameters?.staged ? stagedOutcome(parameters.actor) : null;
      if (expected && summary.rom.status === 'match') {
        // A room outcome reads the portcov-v3 samples, which the ROM matched byte for byte
        // at every poll (summary.rom.status 'match'): one check covers both engines.
        const failed = expected.check(observations.task, summary.polls, 'port', observations.samples) ??
          (['staged-room-v1', 'staged-scene-v1'].includes(expected.name) ? null
            : expected.check(readTask(path.join(out, 'rom', 'staged-task.bin'), observations.task), summary.polls, 'ROM'));
        if (failed) summary.rom = { projection: summary.rom.projection, status: 'outcome-failed', through: -1, ...failed };
      }
      if (commands.length && summary.rom.status === 'match') {
        // The command-omitted control: same movie and battery, no blocks, on both engines.
        const { commandOmittedControl } = await import('./control.mjs');
        const functions = JSON.parse(fs.readFileSync(portcov.functions));
        const control = await commandOmittedControl(replay, portcov, functions, entries, out, romTimeout);
        const without = new Set(control.firstTicks?.map(([trace]) => trace));
        const byTrace = new Map(entries.map(e => [e.trace, e.rom]));
        const agreed = new Set(summary.rom.entries);
        summary.rom.control = { status: control.status, through: control.through, reason: control.reason,
          functions: without.size,
          stageCaused: summary.firstTicks.filter(([trace]) => !without.has(trace) && agreed.has(byTrace.get(trace)))
            .map(([trace]) => byTrace.get(trace)) };
        if (control.status !== 'match')
          summary.rom = { projection: summary.rom.projection, status: 'incomplete', through: -1,
            reason: 'The command-omitted control failed', control: summary.rom.control };
        else if (expected) {
          // The reviewed outcome must not hold without the stage (B2). Both
          // engines agreed on the control's task observations poll by poll.
          const holds = expected.holdsAtClose(control.task, control.samples);
          summary.rom.control.outcome = holds ? 'holds' : 'fails';
          if (holds) summary.rom.outcomeRejected = 'outcome also holds in the stage-omitted control';
          else {
            summary.rom.reviewed.push(`outcome:${expected.name}`);
            summary.rom.close = expected.close;
            summary.rom.effect = expected.effect;
          }
        }
      }
    }
  }
  write('result.json', summary);
} catch (error) {
  write('result.json', { status: 'error', failure: { kind: 'error', message: error.message, stack: error.stack }, coverage: [] });
  process.exitCode = 1;
}
