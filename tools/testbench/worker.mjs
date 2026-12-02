import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { execute } from './scenario.mjs';
import { verifyRom } from './replay.mjs';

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
  let measure, observe;
  if (portcov) {
    measure = await import('../portcov/measure.mjs');
    const functions = JSON.parse(fs.readFileSync(portcov.functions));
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
  else if (result.mutations.length) summary.rom = { status: 'unreproducible', through: -1, reasons: result.mutations };
  else if (observer) summary.rom = measure.verifyPolls(observer.observations(), replay, out, romTimeout);
  write('result.json', summary);
} catch (error) {
  write('result.json', { status: 'error', failure: { kind: 'error', message: error.message, stack: error.stack }, coverage: [] });
  process.exitCode = 1;
}
