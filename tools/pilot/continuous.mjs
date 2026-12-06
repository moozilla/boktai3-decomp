#!/usr/bin/env node
// One continuous playthrough from New Game, kept one segment at a time.
//
//   node tools/pilot/continuous.mjs status
//   node tools/pilot/continuous.mjs play tools/pilot/continuous/NN-name.mjs [--video] [--keep-failed]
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
//   * the ROM replay of the whole movie matches the port at every input poll
//     of the new segment (earlier polls were checked when their segment was kept).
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
import { makeRecipe, readRecipe, writeRecipe } from './recipe.mjs';
import { root } from '../autopilot/lib/rom.mjs';

const ID = 'continuous';
const RECIPE = path.join(root, 'tools/portcov/recipes', `pilot-${ID}.json`);
const CHAIN = path.join(root, 'tools/pilot/continuous/chain.json');
const WORK = path.join(root, 'build/pilot/continuous');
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

function status() {
  const { chain, movie, readFrames } = loadHead();
  const total = chain.segments.reduce((t, s) => ({ play: t.play + s.playSeconds, verify: t.verify + s.verifySeconds }),
    { play: 0, verify: 0 });
  console.log(JSON.stringify({ frames: movie.length, polls: readFrames.length, segments: chain.segments.length,
    head: chain.segments.at(-1) ?? null, seconds: total }, null, 2));
}

async function play(target, flags) {
  const { default: segment } = await import(pathToFileURL(path.resolve(target)));
  if (!/^[a-z0-9][a-z0-9-]*$/.test(segment.id)) throw new Error('Invalid segment ID');
  const head = loadHead();
  if (head.chain.segments.some(s => s.id === segment.id)) throw new Error(`Segment ${segment.id} is already kept`);
  const save = erasedBattery();
  fs.mkdirSync(path.join(WORK, 'attempts'), { recursive: true });
  const attempt = fs.mkdtempSync(path.join(WORK, 'attempts', segment.id + '-'));
  const t0 = performance.now();
  const from = head.movie.length ? { movie: head.movie, solar: head.solar } : null;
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
    try { evidence = await replay(run, attempt); } catch (error) { evidence = { match: false, error: error.message }; }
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
      healingItems: run.metrics.healingItems, scriptedDamage: run.metrics.scriptedDamage, rooms: run.metrics.rooms.map(r => [r.scene, r.damage, r.frames]) } } : { unscored: true }),
    playSeconds: Math.round(playSeconds), verifySeconds: Math.round(verifySeconds), coverage: evidence.coverage ?? null,
    at: new Date().toISOString(),
  };
  const report = { kept, objective: run.objective, quality: run.quality ?? null, replay: evidence, entry };
  write(path.join(attempt, 'report.json'), report);
  if (kept) {
    writeRecipe(makeRecipe(run), ID);
    head.chain.segments.push(entry);
    fs.mkdirSync(path.dirname(CHAIN), { recursive: true });
    write(CHAIN, head.chain);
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

if (import.meta.url === pathToFileURL(process.argv[1]).href) {
  const [, , command, target, ...flags] = process.argv;
  if (command === 'status') status();
  else if (command === 'play' && target) await play(target, flags);
  else throw new Error('Usage: node tools/pilot/continuous.mjs status | play SEGMENT.mjs [--video] [--dry]');
}
