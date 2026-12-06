#!/usr/bin/env node
// Convert a kept pilot movie into a port coverage recipe:
//   node tools/pilot/recipe.mjs build/pilot/ID/movie.json [--name "reviewed outcome"] [--unscored]
// `--unscored` accepts a take that met its objective but has no play score
// (a minigame with no field player, such as the coffin bike chase); the
// ledger's strict replay still decides agreement.
// writes tools/portcov/recipes/pilot-ID.json. The segment marks its reviewed
// polls with p.review('expected', {...}) (projection fields for
// `expectedOutcome`) and p.review('actor', {...}) (a boss or room actor for
// the `portcov-v3` outcome). Each list must end at the closing input poll.
import crypto from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { clock, lux, root } from '../autopilot/lib/rom.mjs';

const [, , target, ...options] = process.argv;
if (!target) throw new Error('Usage: node tools/pilot/recipe.mjs build/pilot/ID/movie.json [--name TEXT]');
const at = options.indexOf('--name');
const name = at >= 0 ? options[at + 1] : null;
const unscored = options.includes('--unscored');
const movie = JSON.parse(fs.readFileSync(target, 'utf8'));
if (!movie.objective || (movie.quality?.pass !== true && !(unscored && !movie.metrics)))
  throw new Error('Only a kept take becomes a recipe');

const battery = fs.readFileSync(path.resolve(root, movie.save));
const bank = path.join(root, 'build/saves');
let save = null;
for (const file of fs.readdirSync(bank).filter(f => f.endsWith('.sav')).sort()) {
  const raw = fs.readFileSync(path.join(bank, file));
  if (raw.equals(battery)) { save = { checkpoint: path.basename(file, '.sav') }; break; }
  if (raw.length === battery.length && raw.subarray(4).equals(battery.subarray(4)) && battery.readInt32BE(0) === 230) {
    save = { checkpoint: path.basename(file, '.sav'), solarBaseline: 230 };
    break;
  }
}
if (!save) throw new Error('Battery is not reproducible from the save bank');
save.sha256 = crypto.createHash('sha256').update(battery).digest('hex');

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
for (const list of [expected, actor])
  if (list.length && list.at(-1).tick !== closing)
    throw new Error(`A reviewed list ends at poll ${list.at(-1).tick}, not the closing poll ${closing}`);
if (!expected.length && !actor.length) throw new Error('The segment marked no reviewed outcome');

const recipe = { save, keyRuns, skipPollFrames, time: clock, initialSolar: lux, solar: movie.solar };
if (actor.length) recipe.outcome = { observer: 'portcov-v3', ...(name && { name }), samples: actor };
if (expected.length) recipe.expectedOutcome = expected;

const out = path.join(root, 'tools/portcov/recipes', `pilot-${movie.goal}.json`);
const lines = ['{', ...Object.entries(recipe).map(([k, v]) => `  ${JSON.stringify(k)}: ${JSON.stringify(v)},`)];
lines[lines.length - 1] = lines.at(-1).slice(0, -1);
fs.writeFileSync(out, [...lines, '}', ''].join('\n'));
console.log(path.relative(root, out), `${polls.length} polls, ${keys.length} frames`);
