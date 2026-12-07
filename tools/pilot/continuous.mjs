#!/usr/bin/env node
// One continuous playthrough from New Game, kept one segment at a time.
//
//   node tools/pilot/continuous.mjs status
//   node tools/pilot/continuous.mjs play tools/pilot/continuous/NN-name.mjs [--video] [--dry]
//     (VERIFY=power-on: check the new segment by a replay from power-on, not from the checkpoint)
//   node tools/pilot/continuous.mjs verify [--full]
//   node tools/pilot/continuous.mjs gains     (life gains and item uses of every kept segment -> chain.json)
//
// The chain head is the committed recipe tools/portcov/recipes/pilot-continuous.json:
// one growing movie from power-on on an erased cartridge (8 KiB of FF, the
// ledger's `{"erased":true}` battery). Nothing else carries state: a segment
// starts where the previous one ended because the port replays the head
// movie exactly (openPilot `from`), then the segment's generator plays on.
// A segment is kept only when
//   * its objective returns true,
//   * its play score passes tools/pilot/standards.mjs (a segment without a
//     field player, such as the title and intro, declares `unscored: true`),
//   * the ROM replay matches the port at every input poll of the new segment
//     (earlier polls were checked when their segment was kept).
// Incremental verification (tools/pilot/checkpoint.mjs): the replay of a new
// segment starts both engines from the checkpoint the previous verification
// wrote at the head (an mGBA savefull state and a port snapshot at the same
// poll), so its cost is the segment's length, not the movie's. The checkpoint
// is used only when its hashes agree with the head movie; without one the
// replay starts at power-on. An honest replay of the whole movie from power-on
// on both engines (`verify --full`) runs before a segment is played whenever
// FULL_EVERY segments have been kept since the last one, and at every hand-off;
// it compares every poll of the movie and rewrites the head checkpoint, whose
// ROM game state must come out identical to the chained one. chain.json lists
// these full checks, so the ledger's credit never rests on a chain of states
// that no replay from power-on has confirmed for long.
// The driver then appends an `expectedOutcome` review at the closing poll
// (scene, story, player life), rewrites the recipe, and records the segment in
// tools/pilot/continuous/chain.json with its frames, polls, score and the
// wall-clock seconds spent playing (search included) and verifying.
//
// One growing recipe rather than one recipe per segment: a segment cannot
// start from anything but power-on (no bank save is ever loaded), so a
// per-segment recipe would repeat every earlier segment's input anyway; the
// ledger credits one ordinary replay from New Game with a reviewed outcome at
// every segment boundary.
//
// A segment module exports { id, title, unscored?, witnesses?, *play(p) }.
// `p` is the pilot (tools/pilot/pilot.mjs); story helpers are in
// tools/pilot/story.mjs. Bank saves are only a map (tools/portcov/bank.json:
// scene, story, entrance per checkpoint), never a start state.
import fs from 'node:fs';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { pathToFileURL } from 'node:url';
import { openPilot } from './pilot.mjs';
import { replay } from './record.mjs';
import { assess, limits } from './standards.mjs';
import { storedRuleData } from './reassess.mjs';
import { makeRecipe, readRecipe, writeRecipe } from './recipe.mjs';
import { checkpointDir, findCheckpoint, sameGameState, writeCheckpoint } from './checkpoint.mjs';
import { root } from '../autopilot/lib/rom.mjs';

const ID = 'continuous';
const RECIPE = path.join(root, 'tools/portcov/recipes', `pilot-${ID}.json`);
const CHAIN = path.join(root, 'tools/pilot/continuous/chain.json');
const WORK = path.join(root, 'build/pilot/continuous');
// A full replay from power-on at least once per this many kept segments.
export const FULL_EVERY = 5;
const write = (file, data) => fs.writeFileSync(file, JSON.stringify(data, null, 2) + '\n');

export function erasedBattery() {
  fs.mkdirSync(WORK, { recursive: true });
  const file = path.join(WORK, 'erased.sav');
  if (!fs.existsSync(file)) fs.writeFileSync(file, Buffer.alloc(8192, 0xff));
  return path.relative(root, file);
}

export function loadHead() {
  const chain = fs.existsSync(CHAIN) ? JSON.parse(fs.readFileSync(CHAIN, 'utf8')) : { segments: [] };
  if (!fs.existsSync(RECIPE)) return { chain, movie: [], readFrames: [], solar: [], reviews: [] };
  const { recipe, movie, readFrames, solar } = readRecipe(RECIPE);
  const reviews = (recipe.expectedOutcome ?? []).map(r => ({ kind: 'expected', ...r }));
  if (recipe.outcome) throw new Error('The continuous recipe keeps expectedOutcome reviews only');
  const last = chain.segments.at(-1);
  if (last && last.endFrame !== movie.length) throw new Error('chain.json and the recipe disagree on the head frame');
  return { chain, movie, readFrames, solar, reviews };
}

// Kept segments whose polls no full replay from power-on has compared yet.
export function sinceFull(chain) {
  // A superseded check covered a timeline that was later replaced.
  const last = (chain.fullChecks ?? []).filter(c => c.match && !c.superseded).at(-1);
  return chain.segments.filter(s => !last || s.endPoll > last.poll).length;
}

function status() {
  const { chain, movie, readFrames, solar } = loadHead();
  const total = chain.segments.reduce((t, s) => ({ play: t.play + s.playSeconds, verify: t.verify + s.verifySeconds }),
    { play: 0, verify: 0 });
  const rejected = [];
  const checkpoint = findCheckpoint({ movie, solar, readFrames, poll: readFrames.length, rejected });
  console.log(JSON.stringify({ frames: movie.length, polls: readFrames.length, segments: chain.segments.length,
    head: chain.segments.at(-1) ?? null, seconds: total, lastFullCheck: chain.fullChecks?.at(-1) ?? null,
    segmentsSinceFullCheck: sinceFull(chain),
    checkpoint: checkpoint && { poll: checkpoint.poll, frame: checkpoint.frame, verified: checkpoint.verified, port: Boolean(checkpoint.portSnapshot) },
    rejected }, null, 2));
}

// Replay the head movie on both engines. full: from power-on, every poll compared;
// otherwise from the head's checkpoint (nothing to compare: only rebuilds a port half).
// Either way the head checkpoint is (re)written from this replay.
export async function verifyHead({ full = true } = {}) {
  const head = loadHead();
  if (!head.movie.length) throw new Error('No head movie');
  const out = fs.mkdtempSync(path.join(WORK, 'attempts', 'verify-'));
  const poll = head.readFrames.length;
  const run = { save: erasedBattery(), movie: head.movie, readFrames: head.readFrames, solar: head.solar, start: 0 };
  const t0 = performance.now();
  const evidence = await replay(run, out, { saveEnd: true });
  const seconds = Math.round((performance.now() - t0) / 1000);
  delete evidence.readFrames;
  const check = { poll, frame: head.movie.length, match: evidence.match === true, seconds, at: new Date().toISOString(),
    ...(evidence.difference && { difference: evidence.difference }) };
  if (check.match) {
    // The chained checkpoint at the head (if any) must hold the same ROM state.
    const stateFile = path.join(checkpointDir(poll), 'rom.ss');
    const chained = fs.existsSync(stateFile) ? fs.readFileSync(stateFile) : null;
    writeCheckpoint({ movie: head.movie, solar: head.solar, readFrames: head.readFrames, frame: head.movie.length,
      poll, romState: evidence.endState.rom, port: evidence.endState.port, verified: 'full', segment: head.chain.segments.at(-1)?.id });
    const same = chained && sameGameState(chained, fs.readFileSync(evidence.endState.rom));
    check.chainedRomState = chained ? (same ? 'same' : 'different') : 'none';
    if (chained && !same) check.match = false;
  }
  if (full) {
    head.chain.fullChecks = [...(head.chain.fullChecks ?? []), check];
    write(CHAIN, head.chain);
  }
  console.log(JSON.stringify(check, null, 2));
  return check;
}

async function play(target, flags) {
  const { default: segment } = await import(pathToFileURL(path.resolve(target)));
  if (!/^[a-z0-9][a-z0-9-]*$/.test(segment.id)) throw new Error('Invalid segment ID');
  fs.mkdirSync(path.join(WORK, 'attempts'), { recursive: true });
  if (!flags.includes('--dry') && sinceFull(loadHead().chain) >= FULL_EVERY) {
    process.stderr.write(`${FULL_EVERY} segments since the last full replay: replaying from power-on first\n`);
    if (!(await verifyHead({ full: true })).match) throw new Error('The full replay from power-on failed; nothing is played');
  }
  const head = loadHead();
  if (head.chain.segments.some(s => s.id === segment.id)) throw new Error(`Segment ${segment.id} is already kept`);
  const save = erasedBattery();
  const rejected = [];
  const checkpoint = head.movie.length ? findCheckpoint({ movie: head.movie, solar: head.solar, readFrames: head.readFrames,
    poll: head.readFrames.length, rejected }) : null;
  const verifyCheckpoint = process.env.VERIFY === 'power-on' ? null : checkpoint;
  const attempt = fs.mkdtempSync(path.join(WORK, 'attempts', segment.id + '-'));
  const t0 = performance.now();
  // The port jumps to the head checkpoint instead of replaying the movie (NOJUMP=1: replay).
  const jump = checkpoint?.portSnapshot && checkpoint.frame === head.movie.length && process.env.NOJUMP !== '1' ? checkpoint.portSnapshot : null;
  const from = head.movie.length ? { movie: head.movie, solar: head.solar, readFrames: head.readFrames, checkpoint: jump } : null;
  const pilot = await openPilot({ save, out: attempt, rawBattery: true, from });
  const startFrame = head.movie.length;
  let begin = null;
  if (flags.includes('--dry')) {
    // Exploration: run the generator, print what it returns, keep nothing.
    // The score is printed as the keep gate would assess it (no ROM replay).
    const out = pilot.run(function* (p) { return yield* segment.play(p); });
    const run = pilot.recording({ ...segment, result: out });
    const score = run.metrics ? assess(run.metrics, { ...limits, ...segment.policy }) : null;
    console.log(JSON.stringify({ result: out, frames: run.frames, end: run.end, quality: score,
      damage: run.metrics?.rooms?.filter(r => r[1]).map(([scene, d]) => ({ scene, d })) }, null, 1));
    return;
  }
  const result = pilot.run(function* (p) {
    if (p.frame !== startFrame) throw new Error(`Resumed at frame ${p.frame}, expected ${startFrame}`);
    begin = p.status();
    const done = yield* segment.play(p);
    // The closing review: where the segment ended, on both engines.
    if (done === true) {
      const life = p.life;
      p.review('expected', { scene: p.scene, story: p.story, ...(life !== undefined && { playerLife: life }) });
    }
    return done;
  });
  const replayFrames = performance.now();
  const run = pilot.recording({ ...segment, result });
  run.goal = ID;
  run.start = startFrame;
  run.reviews = [...head.reviews.map(r => ({ frame: -1, ...r })), ...run.reviews];
  write(path.join(attempt, 'movie.json'), run);
  write(path.join(attempt, 'log.json'), run.captions.map(c => ({ ...c, skill: 'caption' })));
  const playSeconds = (replayFrames - t0) / 1000;
  // A segment may declare a looser policy (healing items between rooms);
  // it is recorded with the segment in chain.json.
  if (run.metrics && segment.policy) run.quality = assess(run.metrics, { ...limits, ...segment.policy });
  const scored = Boolean(run.metrics);
  let gate = run.objective === true;
  if (scored) gate &&= run.quality?.pass === true;
  else gate &&= segment.unscored === true;
  let evidence = { match: null, skipped: 'play gate' };
  const t1 = performance.now();
  if (gate) {
    // VERIFY=power-on: replay the whole movie on both engines instead of
    // resuming at the head checkpoint. A sensor change inside the segment can
    // differ after a resume (the two engines' saved solar measurement phases
    // do not agree; purify-count's first sun change: a poll apart after the
    // resume, identical from power-on).
    try { evidence = await replay(run, attempt, { checkpoint: verifyCheckpoint, saveEnd: true }); } catch (error) { process.stderr.write(String(error.stack) + "\n"); evidence = { match: false, error: error.message }; }
  }
  const verifySeconds = (performance.now() - t1) / 1000;
  delete evidence.readFrames;
  const kept = evidence.match === true;
  const end = run.end;
  const entry = {
    id: segment.id, title: segment.title, ...(segment.params && { params: segment.params }), ...(segment.policy && { policy: segment.policy }), startFrame, endFrame: run.frames,
    startPoll: head.readFrames.length, endPoll: run.readFrames.length,
    from: { scene: begin?.scene, story: begin?.story, life: begin?.player?.life },
    to: { scene: end.scene, story: end.story, life: end.player?.life, maxLife: end.player?.maxLife },
    ...(scored ? { score: { frames: run.metrics.frames, strikes: run.metrics.strikes, connected: run.metrics.connected,
      damage: run.metrics.rooms.reduce((t, r) => t + r.damage, 0), attackAreaFrames: run.metrics.rooms.reduce((t, r) => t + r.attackAreaFrames, 0),
      healingItems: run.metrics.healingItems, scriptedDamage: run.metrics.scriptedDamage, rooms: run.metrics.rooms.map(r => [r.scene, r.damage, r.frames]),
      lifeGains: run.metrics.lifeGains ?? [], lifeGainsByClass: run.metrics.lifeGainsByClass ?? {}, itemUses: run.metrics.itemUses ?? [],
      // What every keep rule reads, so tools/pilot/reassess.mjs can re-check it from the record (audit 5):
      // the fights (damage, maxLife, attack-area frames, completed), each room visit in full, flagged-walk damage.
      ...storedRuleData(run.metrics) } } : { unscored: true }),
    playSeconds: Math.round(playSeconds), verifySeconds: Math.round(verifySeconds),
    verifiedFrom: verifyCheckpoint ? { poll: verifyCheckpoint.poll, port: Boolean(verifyCheckpoint.portSnapshot) } : 'power-on',
    coverage: evidence.coverage ?? null,
    at: new Date().toISOString(),
  };
  const endState = evidence.endState;
  delete evidence.endState;
  const report = { kept, objective: run.objective, quality: run.quality ?? null, replay: evidence, entry,
    ...(rejected.length && { checkpointsRejected: rejected }) };
  write(path.join(attempt, 'report.json'), report);
  if (kept) {
    writeRecipe(makeRecipe(run), ID);
    head.chain.segments.push(entry);
    fs.mkdirSync(path.dirname(CHAIN), { recursive: true });
    write(CHAIN, head.chain);
    writeCheckpoint({ movie: run.movie, solar: run.solar, readFrames: run.readFrames, frame: run.frames, poll: run.readFrames.length,
      romState: endState.rom, port: endState.port, verified: 'segment', segment: segment.id });
    fs.cpSync(attempt, path.join(WORK, 'head'), { recursive: true });
    if (flags.includes('--video')) {
      const clip = spawnSync(process.execPath, ['tools/autopilot/video.mjs', path.join(attempt, 'movie.json'),
        path.join(root, 'build/pilot/video', `continuous-${segment.id}.mp4`), '--clips', `${startFrame}-${run.frames}`,
        '--normal-speed', '--label', segment.title, '--audio', '--caption-bar'], { stdio: 'inherit' });
      if (clip.status !== 0) process.stderr.write('Video failed (the segment is kept)\n');
    }
  } else process.stderr.write(`Rejected segment saved to ${path.relative(root, attempt)}\n`);
  console.log(JSON.stringify(report, null, 2));
  process.exitCode = kept ? 0 : 1;
}

// Measure the life gains and item uses of every kept scored segment by
// replaying the head movie on the port with the pilot's accounting
// (standards.mjs lifeGainCauses), and store them in chain.json's scores.
// Each segment's measurement starts at its first frame with a field player.
async function gains() {
  const head = loadHead();
  const out = fs.mkdtempSync(path.join(WORK, 'attempts', 'gains-'));
  const pilot = await openPilot({ save: erasedBattery(), out, rawBattery: true,
    from: { movie: [], readFrames: [], solar: head.solar } });
  const found = new Map();
  pilot.run(function* (p) {
    for (const s of head.chain.segments) {
      let begun = false;
      for (let f = s.startFrame; f < s.endFrame; f++) {
        if (!begun && s.score && p.observe().player?.maxLife) { p.beginSegment(); begun = true; }
        yield* p.hold(head.movie[f], 1);
      }
      if (begun) {
        const m = p.summary();
        found.set(s.id, { lifeGains: m.lifeGains, lifeGainsByClass: m.lifeGainsByClass, itemUses: m.itemUses });
      }
      p.metrics = null;
      process.stderr.write(JSON.stringify({ segment: s.id, frame: p.frame, ...(found.get(s.id)?.lifeGainsByClass && { gains: found.get(s.id).lifeGainsByClass }) }) + '\n');
    }
  });
  for (const s of head.chain.segments) if (s.score && found.has(s.id)) Object.assign(s.score, found.get(s.id));
  write(CHAIN, head.chain);
  fs.rmSync(out, { recursive: true, force: true });
}

if (import.meta.url === pathToFileURL(process.argv[1]).href) {
  const [, , command, target, ...flags] = process.argv;
  if (command === 'status') status();
  else if (command === 'verify') {
    fs.mkdirSync(path.join(WORK, 'attempts'), { recursive: true });
    process.exitCode = (await verifyHead({ full: true })).match ? 0 : 1;
  }
  else if (command === 'play' && target) await play(target, flags);
  else if (command === 'gains') await gains();
  else throw new Error('Usage: node tools/pilot/continuous.mjs status | verify | play SEGMENT.mjs [--video] [--dry]');
}
