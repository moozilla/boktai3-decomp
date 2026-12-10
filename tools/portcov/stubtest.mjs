// Port side of tools/portcov/stubtest.py: replay one ledger recipe on the port only and
// print what the ledger compares with the ROM, in a form two runs can be compared by:
// a digest of every input poll's portcov-v3 sample, the reviewed outcome as the port
// sees it, the stage-witness series, the staged task's samples and whether the run
// completed. Run under PORT_STUB (stub_preload.mjs, imported first) for a stubbed run.
//   node tools/portcov/stubtest.mjs OUT < recipe.json   (rebuild.py's recipe + "portcov")
import './stub_preload.mjs';
import crypto from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { setFlagsFromString } from 'node:v8';
import { pathToFileURL } from 'node:url';
import { stubHits } from './stub_preload.mjs';
import { openSession } from '../../port/agent/session.mjs';
import { clock, lux } from '../autopilot/lib/rom.mjs';
import { monitor } from './measure.mjs';
import { movieOutcome } from './movie_outcome.mjs';
import { MAX_SAMPLE_BYTES, PROJECTION, project, sampleSize } from './projection.mjs';
import { root } from '../testbench/support.mjs';

setFlagsFromString('--wasm-enforce-bounds-checks');

const digest = data => crypto.createHash('sha256').update(data).digest('hex').slice(0, 16);

function expand(runs) {
  return runs.flatMap(([key, count]) => Array(count).fill(key));
}

// One digest per input poll, in poll order.
export function pollDigests(samples) {
  const out = [];
  for (let at = 0; at < samples.length;) {
    const size = sampleSize(samples, at);
    if (!size) { out.push('invalid'); break; }
    out.push(digest(samples.subarray(at, at + size)));
    at += size;
  }
  return out;
}

// Per-poll watch. Unstubbed: record each poll's sample digest, frame and scene. Stubbed with
// STUBTEST_BASELINE (the baseline's stubtest.json): note the first poll whose frame differs
// (the run's timing moved) and stop the run at the first poll whose sample differs.
class Diverged extends Error {}
const baseline = process.env.STUBTEST_BASELINE ? JSON.parse(fs.readFileSync(process.env.STUBTEST_BASELINE)) : null;

function watch(session) {
  const scratch = Buffer.alloc(MAX_SAMPLE_BYTES);
  const state = { polls: [], frames: [], scenes: [], frameShift: null, diverged: null };
  session.g.on(session.g.addr('Input_UpdatePadStates') & ~1, () => {
    const poll = state.polls.length;
    const size = project(new DataView(session.memory.buffer), scratch);
    const sample = digest(scratch.subarray(0, size));
    const scene = size ? scratch.readUInt32LE(0) : -1;
    state.polls.push(sample);
    if (!baseline) {
      state.frames.push(session.frame);
      state.scenes.push(scene);
      return;
    }
    if (state.frameShift === null && baseline.frameList?.[poll] !== undefined && baseline.frameList[poll] !== session.frame)
      state.frameShift = poll;
    if (state.diverged === null && baseline.projection[poll] !== undefined && baseline.projection[poll] !== sample) {
      const kind = state.frameShift !== null ? 'timing' : baseline.scenes?.[poll] !== scene ? 'scene' : 'state';
      state.diverged = { poll, kind, frameShift: state.frameShift };
    }
  });
  return state;
}

// Thrown from the frame callback once a stubbed run has diverged: the rest cannot unshow it.
function stopWhenDiverged(state) {
  return () => { if (state?.diverged) throw new Diverged(`diverged at poll ${state.diverged.poll}`); };
}

function reviewSeries(observations) {
  const series = {};
  for (const key of ['gauge', 'fade', 'bodies', 'icons', 'warp', 'resultMenu', 'head', 'pileSprite'])
    if (observations[key]) series[key] = digest(observations[key]);
  if (observations.task) series.task = digest(observations.task.samples);
  return series;
}

async function movie(recipe, out) {
  const source = recipe.movie;
  const keys = expand(source.keyRuns);
  const skip = source.skipPollFrames && new Set(source.skipPollFrames);
  const ticks = skip && Array.from(keys.keys()).filter(frame => !skip.has(frame));
  const expected = source.tickKeyRuns ? expand(source.tickKeyRuns) : ticks?.map(frame => keys[frame]);
  const actorOutcome = source.outcome?.observer === PROJECTION;
  const outcome = actorOutcome ? undefined : movieOutcome(source.outcome, expected?.length);
  const functions = JSON.parse(fs.readFileSync(recipe.portcov.functions));
  const commands = source.commands ?? [];
  const witness = source.stageWitness;
  const review = witness ? { beforeTick: commands[0].afterTick, closeTick: witness.closeTick,
    before: witness.before, after: witness.after } : undefined;
  let observer, fault, state;
  const session = await openSession({
    wasm: recipe.portcov.wasm, save: recipe.save, time: source.time ?? clock, runClock: source.clock === 'running',
    vblanks: source.vblanks?.waits, solarIrqs: source.solarIrqs, rtcFault: source.rtcFault, cablePeer: source.cablePeer,
    solar: source.initialSolar ?? lux, solarLog: source.solar ?? [], movie: keys,
    print: line => { if (line.startsWith('[fatal]')) fault ??= line; },
    onFrame: frame => stopWhenDiverged(state)(frame),
    onBoot: () => {
      observer = monitor(session, functions, keys.length, undefined, commands, outcome, review);
      state = watch(session);
    },
  });
  try {
    session.run(function* () {});
  } catch (error) {
    if (!(error instanceof Diverged)) fault = String(error.message || error).slice(0, 300);
  }
  if (!observer) return { complete: false, fault: fault ?? 'The game did not boot', frames: 0, polls: 0, projection: [] };
  const observations = observer.observations();
  let port = null;
  if (outcome) {
    // verify() checks the port first and only then reads the ROM's dump, absent here.
    try {
      port = outcome.verify(out);
    } catch {
      port = { outcome: outcome.name };
    }
  }
  return {
    ...detail(state),
    complete: !fault && !state?.diverged && session.frame === keys.length && !observations.error,
    fault: fault ?? observations.error ?? null,
    frames: session.frame, polls: observations.frames.length,
    projection: pollDigests(observations.samples),
    outcome: port?.status ? { status: port.status, tick: port.tick, field: port.field, observed: port.observed }
      : port ? { status: 'pass' } : null,
    outcomePolls: outcomePolls(source),
    review: reviewSeries(observations),
  };
}

function detail(state) {
  if (!state) return {};
  return baseline ? { diverged: state.diverged, frameShift: state.frameShift }
    : { frameList: state.frames, scenes: state.scenes };
}

// Polls the reviewed outcome reads from the projection (portcov-v3 and expectedOutcome).
function outcomePolls(source) {
  const polls = new Set();
  if (source.outcome?.observer === PROJECTION) for (const sample of source.outcome.samples ?? []) polls.add(sample.tick);
  for (const sample of source.expectedOutcome ?? []) polls.add(sample.tick);
  for (const check of source.outcome?.checks ?? []) polls.add(check.tick);
  for (const sample of source.outcome?.samples ?? []) polls.add(sample.tick);
  return [...polls].sort((a, b) => a - b);
}

async function scenario(recipe, out) {
  const { execute } = await import('../testbench/scenario.mjs');
  const mod = await import(pathToFileURL(path.join(root, recipe.module)));
  const definition = typeof mod.default === 'function' ? mod.default(recipe.parameters) : mod.default;
  const functions = JSON.parse(fs.readFileSync(recipe.portcov.functions));
  const staged = Boolean(recipe.parameters?.staged);
  let state;
  const result = await execute(definition, { out, frameLimit: 12000, wasm: recipe.portcov.wasm,
    onFrame: frame => stopWhenDiverged(state)(frame),
    observe: (session, limit) => {
      const observer = monitor(session, functions, limit, undefined, [], undefined, undefined, { tasks: staged });
      state = watch(session);
      return observer;
    } });
  const observations = result.observer?.observations();
  let outcome = null;
  if (staged && observations) {
    const { stagedOutcome } = await import('../testbench/staged_outcome.mjs');
    const expected = stagedOutcome(recipe.parameters.actor);
    const failed = expected?.check(observations.task, observations.frames.length, 'port', observations.samples);
    outcome = expected ? (failed ? { status: 'outcome-failed', ...failed } : { status: 'pass' }) : null;
  }
  return {
    ...detail(state),
    complete: result.status === 'pass' && !observations?.error && !state?.diverged,
    fault: result.failure?.message ?? observations?.error ?? null,
    frames: result.frames ?? null, polls: observations?.frames.length ?? 0,
    projection: observations ? pollDigests(observations.samples) : [],
    outcome, outcomePolls: [], review: observations ? reviewSeries(observations) : {},
    mutations: result.mutations?.length ?? 0,
  };
}

const [out] = process.argv.slice(2);
if (!out) throw new Error('Usage: node tools/portcov/stubtest.mjs OUT < recipe.json');
fs.mkdirSync(out, { recursive: true });
const recipe = JSON.parse(fs.readFileSync(0, 'utf8'));
const started = performance.now();
const result = recipe.kind === 'scenario' ? await scenario(recipe, out) : await movie(recipe, out);
result.hits = stubHits();
result.elapsed = Math.round(performance.now() - started) / 1000;
fs.writeFileSync(path.join(out, 'stubtest.json'), JSON.stringify(result) + '\n');
