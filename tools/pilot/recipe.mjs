#!/usr/bin/env node
// Convert a kept pilot movie into a port coverage recipe:
//   node tools/pilot/recipe.mjs build/pilot/ID/movie.json [--name "reviewed outcome"] [--unscored] [--no-timing]
// It then records the ROM's solar timer interrupt schedule into the recipe
// (tools/portcov/solar_irqs.mjs record --write; --no-timing skips it).
// `--unscored` accepts a take that met its objective but has no play score
// (a minigame with no field player, such as the coffin bike chase); the
// ledger's strict replay still decides agreement.
// writes tools/portcov/recipes/pilot-ID.json. The segment marks its reviewed
// polls with p.review('expected', {...}) (projection fields for
// `expectedOutcome`) and p.review('actor', {...}) (a boss or room actor for
// the `portcov-v3` outcome). Each list must end at the closing input poll.
// A movie that starts from an erased cartridge (8 KiB of FF: New Game, see
// tools/pilot/continuous.mjs) gets the ledger's `{"erased":true}` battery.
// p.review('observer', { observer: NAME, ...fields }) marks samples of a scene
// observer in tools/portcov/scene_observers.mjs (every field of its layout, the
// first at the segment's start, the last at the closing poll); they become an
// `outcome` with that observer when the segment marks no actor review.
import crypto from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { clock, lux, root } from '../autopilot/lib/rom.mjs';

export const isErased = bytes => bytes.length === 8192 && bytes.every(b => b === 0xff);

export function batterySpec(file) {
  const battery = fs.readFileSync(path.resolve(root, file));
  const sha256 = crypto.createHash('sha256').update(battery).digest('hex');
  if (isErased(battery)) return { erased: true, sha256 };
  const bank = path.join(root, 'build/saves');
  for (const name of fs.readdirSync(bank).filter(f => f.endsWith('.sav')).sort()) {
    const raw = fs.readFileSync(path.join(bank, name));
    if (raw.equals(battery)) return { checkpoint: path.basename(name, '.sav'), sha256 };
    if (raw.length === battery.length && raw.subarray(4).equals(battery.subarray(4)) && battery.readInt32BE(0) === 230)
      return { checkpoint: path.basename(name, '.sav'), solarBaseline: 230, sha256 };
  }
  throw new Error('Battery is not reproducible from the save bank');
}

// The recipe object for a movie ({ save, movie, readFrames, solar, reviews }).
export function makeRecipe(movie, { name = null } = {}) {
  const save = batterySpec(movie.save);
  const keys = movie.movie, polls = movie.readFrames;
  const keyRuns = [];
  for (const key of keys) {
    const last = keyRuns.at(-1);
    if (last && last[0] === key) last[1]++;
    else keyRuns.push([key, 1]);
  }
  const pollSet = new Set(polls);
  const skipPollFrames = keys.map((_, f) => f).filter(f => !pollSet.has(f));
  const closing = polls.length - 1;

  const reviews = movie.reviews ?? [];
  const strip = ({ kind, frame, ...fields }) => fields;
  const expected = reviews.filter(r => r.kind === 'expected').map(strip);
  const actor = reviews.filter(r => r.kind === 'actor').map(strip);
  const observed = reviews.filter(r => r.kind === 'observer').map(strip);
  const observers = new Set(observed.map(r => r.observer));
  if (observers.size > 1) throw new Error('A segment may mark one scene observer');
  const samples = observed.map(({ observer, ...fields }) => fields);
  if (observed.length && actor.length) throw new Error('An observer review and an actor review both need the outcome field');
  if (observed.length === 1) throw new Error('An observer outcome needs an initial and a closing sample');
  for (const list of [expected, actor, samples])
    if (list.length && list.at(-1).tick !== closing)
      throw new Error(`A reviewed list ends at poll ${list.at(-1).tick}, not the closing poll ${closing}`);
  if (!expected.length && !actor.length && !samples.length) throw new Error('The segment marked no reviewed outcome');

  const recipe = { save, keyRuns, skipPollFrames, time: movie.time ?? clock, initialSolar: lux, solar: movie.solar };
  if (actor.length) recipe.outcome = { observer: 'portcov-v3', ...(name && { name }), samples: actor };
  if (samples.length) recipe.outcome = { observer: [...observers][0], ...(name && { name }), samples };
  if (expected.length) recipe.expectedOutcome = expected;
  return recipe;
}

export function writeRecipe(recipe, id) {
  const out = path.join(root, 'tools/portcov/recipes', `pilot-${id}.json`);
  const lines = ['{', ...Object.entries(recipe).map(([k, v]) => `  ${JSON.stringify(k)}: ${JSON.stringify(v)},`)];
  lines[lines.length - 1] = lines.at(-1).slice(0, -1);
  fs.writeFileSync(out, [...lines, '}', ''].join('\n'));
  return out;
}

// The movie a recipe encodes (keys per frame and the polled frames).
export function readRecipe(file) {
  const recipe = JSON.parse(fs.readFileSync(file, 'utf8'));
  const movie = recipe.keyRuns.flatMap(([key, n]) => Array(n).fill(key));
  const skip = new Set(recipe.skipPollFrames);
  const readFrames = movie.map((_, f) => f).filter(f => !skip.has(f));
  return { recipe, movie, readFrames, solar: recipe.solar ?? [] };
}

if (import.meta.url === pathToFileURL(process.argv[1]).href) {
  const [, , target, ...options] = process.argv;
  if (!target) throw new Error('Usage: node tools/pilot/recipe.mjs build/pilot/ID/movie.json [--name TEXT]');
  const at = options.indexOf('--name');
  const name = at >= 0 ? options[at + 1] : null;
  const unscored = options.includes('--unscored');
  const movie = JSON.parse(fs.readFileSync(target, 'utf8'));
  if (!movie.objective || (movie.quality?.pass !== true && !(unscored && !movie.metrics)))
    throw new Error('Only a kept take becomes a recipe');
  const out = writeRecipe(makeRecipe(movie, { name }), movie.goal);
  console.log(path.relative(root, out), `${movie.readFrames.length} polls, ${movie.movie.length} frames`);
  // The ROM's solar timer interrupts (and lag VBlanks where the sensor needs them) are part of
  // every recipe: the ledger replays them on the port (tools/portcov/solar_irqs.mjs).
  if (!options.includes('--no-timing')) {
    const { record } = await import('../portcov/solar_irqs.mjs');
    const { settled } = await record(out, { write: true, log: line => console.log(`  ${line}`) });
    if (!settled) console.log('  no solar schedule written: the ROM did not reproduce the take (see the lines above)');
  }
}
