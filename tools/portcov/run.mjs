// Process boundary for the ledger. A trap or timeout stays local to one recipe.
import fs from 'node:fs';
import path from 'node:path';
import { setFlagsFromString } from 'node:v8';
import { runIsolated } from '../testbench/runner.mjs';
import { menuFixtures } from '../testbench/menus.mjs';
import { catalog, root } from '../testbench/support.mjs';
import { openSession } from '../../port/agent/session.mjs';
import { clock, lux } from '../autopilot/lib/rom.mjs';
import { monitor, verifyStrict } from './measure.mjs';
import { movieOutcome } from './movie_outcome.mjs';
import { PROJECTION } from './projection.mjs';

setFlagsFromString('--wasm-enforce-bounds-checks');

const [method, out] = process.argv.slice(2);
if (method === 'list') {
  const suite = 'tools/testbench/smoke.mjs';
  const cases = [
    ...catalog.filter(entry => entry.role === 'spawn').map(entry => ({
      id: `actor/${entry.key}`, module: suite, parameters: { actor: entry.key }, label: entry.name,
    })),
    // The same creation staged on both engines (covblock), compared with the ROM.
    ...catalog.filter(entry => entry.role === 'spawn' && !entry.stageFixture && !entry.key.startsWith('native:'))
      .map(entry => ({ id: `staged/${entry.key}`, module: suite, parameters: { actor: entry.key, staged: true },
        label: entry.name })),
    ...menuFixtures.map(menu => ({ id: `menu/${menu}`, module: suite, parameters: { menu }, label: menu })),
  ];
  console.log(JSON.stringify(cases));
} else if (method === 'run') {
  const recipe = JSON.parse(fs.readFileSync(0, 'utf8'));
  fs.mkdirSync(out, { recursive: true });
  const result = recipe.kind === 'scenario'
    ? await runIsolated(path.join(root, recipe.module), out, {
      parameters: recipe.parameters, portcov: recipe.portcov, timeout: 65_000, romTimeout: 45_000,
    })
    : await runMovie(recipe);
  fs.writeFileSync(path.join(out, 'measurement.json'), JSON.stringify(result) + '\n');
} else throw new Error('Use list or run');

function expand(runs) {
  if (!Array.isArray(runs) || runs.some(([key, count]) =>
    !Number.isInteger(key) || key < 0 || key > 1023 || !Number.isSafeInteger(count) || count < 1))
    throw new Error('Invalid controller run');
  return runs.flatMap(([key, count]) => Array(count).fill(key));
}

async function runMovie(recipe, runOut = out, controlReview) {
  const source = recipe.movie;
  const movie = expand(source.keyRuns);
  const skip = source.skipPollFrames && new Set(source.skipPollFrames);
  const ticks = skip && Array.from(movie.keys()).filter(frame => !skip.has(frame));
  const expected = source.tickKeyRuns ? expand(source.tickKeyRuns) : ticks?.map(frame => movie[frame]);
  // A portcov-v3 outcome is read from the projection stream, not a tick dump.
  const actorOutcome = source.outcome?.observer === PROJECTION ? source.outcome.samples : undefined;
  const outcome = actorOutcome ? undefined : movieOutcome(source.outcome, expected?.length);
  const { save } = recipe;
  const time = source.time ?? clock;
  const solar = source.initialSolar ?? lux;
  const solarLog = source.solar ?? [];
  const functions = JSON.parse(fs.readFileSync(recipe.portcov.functions));
  const entries = JSON.parse(fs.readFileSync(recipe.portcov.trace)).entries;
  const blocks = recipe.portcov.blocks && JSON.parse(fs.readFileSync(recipe.portcov.blocks));
  const commands = source.commands ?? [];
  const witness = source.stageWitness;
  if (!witness && commands.some(command => command.args?.length))
    throw new Error('Scalar staging requires a stageWitness');
  const review = witness ? { beforeTick: commands[0].afterTick, closeTick: witness.closeTick,
    before: witness.before, after: witness.after } : controlReview;
  let observer, fault;
  const session = await openSession({
    wasm: recipe.portcov.wasm, save, time, runClock: source.clock === 'running', vblanks: source.vblanks?.waits, solarIrqs: source.solarIrqs, rtcFault: source.rtcFault, cablePeer: source.cablePeer, solar, solarLog, movie, print: line => {
      if (line.startsWith('[fatal]')) fault ??= line;
      console.error(line);
    },
    onBoot: () => { observer = monitor(session, functions, movie.length, blocks, commands, outcome, review); },
  });
  try {
    session.run(function* () {});
  } catch (error) {
    fault = String(error.stack || error);
  }
  if (!observer) throw new Error(fault ?? 'The game did not boot');
  const coverage = observer.coverage();
  const observations = observer.observations();
  const romTicks = ticks ?? observations.frames;
  const complete = !fault && session.frame === movie.length;
  let rom = verifyStrict(observations, {
    movie, ticks: romTicks, save, time, clock: source.clock, rtcFault: source.rtcFault, cablePeer: source.cablePeer, vblanks: source.vblanks, lag: session.lagStats(), solarIrqs: source.solarIrqs, solarPrefix: source.solarPrefix, solarStats: session.solarStats(), solar, solarLog, expected, commands, outcome, review,
    expectedOutcome: controlReview === undefined ? source.expectedOutcome : undefined,
    actorOutcome: controlReview === undefined ? actorOutcome : undefined,
    controlOnly: controlReview !== undefined,
  },
    entries, coverage, complete, runOut, Math.max(45_000, movie.length * 10));
  if (witness && rom.status === 'match') {
    // The control runs a different program on the ROM, so the recorded VBlanks do not apply.
    const controlMovie = { ...source, commands: [], stageWitness: undefined, outcome: undefined, vblanks: undefined, solarIrqs: undefined };
    const control = await runMovie({ ...recipe, movie: controlMovie }, path.join(runOut, 'without-command'),
      { ...review, after: witness.without });
    if (control.rom.status === 'match') rom.control = control.rom.witness;
    else rom = { projection: rom.projection, status: 'incomplete', through: -1,
      reason: 'The command-omitted control failed', control: control.rom };
  }
  return { status: complete ? 'pass' : 'fault', fault,
    kind: commands.length || recipe.batteryStaged || source.cablePeer ? 'staged-on-both' : 'play',
    ...coverage, rom, frames: session.frame, polls: observations.frames.length };
}
