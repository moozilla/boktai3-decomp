import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { setFlagsFromString } from 'node:v8';
import { execute } from './scenario.mjs';
import { verifyRom } from './replay.mjs';

// As in tools/portcov/run.mjs: an out-of-range wasm access traps with a stack
// instead of killing the process with SIGBUS.
setFlagsFromString('--wasm-enforce-bounds-checks');

const [modulePath, out, opts] = process.argv.slice(2);
const { parameters, frameLimit, rom, romTimeout, portcov } = JSON.parse(opts);
const write = (name, object) => {
  const file = path.join(out, name);
  fs.writeFileSync(file + '.new', JSON.stringify(object, null, 2) + '\n');
  fs.renameSync(file + '.new', file);
};

try {
  const mod = await import(pathToFileURL(modulePath));
  const definition = typeof mod.default === 'function' ? mod.default(parameters) : mod.default;
  let measure, observe, entries;
  if (portcov) {
    measure = await import('../portcov/measure.mjs');
    const functions = JSON.parse(fs.readFileSync(portcov.functions));
    entries = JSON.parse(fs.readFileSync(portcov.trace)).entries;
    const blocks = portcov.blocks && JSON.parse(fs.readFileSync(portcov.blocks));
    observe = (session, limit) => measure.monitor(session, functions, limit, blocks);
  }
  const result = await execute(definition, { out, frameLimit, observe, wasm: portcov?.wasm,
    onProgress: info => write('progress.json', info) });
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
      summary.rom = measure.verifyStrict(observations, replay, entries, summary, result.status === 'pass', out, romTimeout);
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
      }
    }
  }
  write('result.json', summary);
} catch (error) {
  write('result.json', { status: 'error', failure: { kind: 'error', message: error.message, stack: error.stack }, coverage: [] });
  process.exitCode = 1;
}
