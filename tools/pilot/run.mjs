#!/usr/bin/env node
import fs from 'node:fs';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { pathToFileURL } from 'node:url';
import { openPilot } from './pilot.mjs';
import { replay } from './record.mjs';

const [, , command, target, ...options] = process.argv;
const [option, wasm] = options;
if (!target || !['play', 'replay'].includes(command) ||
    (options.length && (options.length !== 2 || option !== '--wasm' || !wasm)))
  throw new Error('Usage: node tools/pilot/run.mjs play RECIPE.mjs | replay MOVIE.json [--wasm GAME.wasm]');

const write = (file, data) => fs.writeFileSync(file, JSON.stringify(data, null, 2) + '\n');
if (command === 'replay') {
  const movie = JSON.parse(fs.readFileSync(target, 'utf8'));
  const result = await replay(movie, path.dirname(target), { wasm });
  console.log(JSON.stringify(result, (key, value) => key === 'readFrames' ? undefined : value));
  process.exitCode = result.match ? 0 : 1;
} else {
  const { default: recipe } = await import(pathToFileURL(path.resolve(target)));
  if (!/^[a-z0-9][a-z0-9-]*$/.test(recipe.id)) throw new Error('Invalid recipe ID');
  const out = path.join('build/pilot', recipe.id);
  const attempts = 'build/pilot/attempts';
  fs.mkdirSync(attempts, { recursive: true });
  const attempt = fs.mkdtempSync(path.join(attempts, recipe.id + '-'));
  // PILOT_SCHEDULE=RECIPE.json: take the segment again under the ROM's solar interrupt schedule and
  // lag VBlanks recorded for an earlier take (tools/pilot/recipe.mjs). A sensor change then reaches
  // the game at the poll it reaches it on the ROM, so marks and samples land where the replay
  // puts them and the take's replay gate compares like with like (ledger 16, DECISIONS row 20).
  const scheduled = process.env.PILOT_SCHEDULE ? JSON.parse(fs.readFileSync(process.env.PILOT_SCHEDULE, 'utf8')) : {};
  const schedule = { ...(scheduled.solarIrqs && { solarIrqs: scheduled.solarIrqs }),
    ...(scheduled.vblanks && { vblanks: scheduled.vblanks }) };
  const pilot = await openPilot({ save: recipe.save, out: attempt, wasm, rawBattery: recipe.rawBattery === true,
  calibrateSensor: recipe.calibrateSensor === true, ...(recipe.time && { time: recipe.time }), ...schedule });
  const result = pilot.run(recipe.play);
  const run = pilot.recording({ ...recipe, result });
  const movie = path.join(attempt, 'movie.json');
  write(movie, run);
  write(path.join(attempt, 'log.json'), run.captions.map(c => ({ ...c, skill: 'caption' })));
  let evidence = { match: null, skipped: 'play gate' };
  if (run.objective && run.quality?.pass === true) {
    try {
      evidence = await replay(run, attempt, { wasm });
    } catch (error) {
      evidence = { match: false, error: error.message };
    }
  }
  delete evidence.readFrames;
  const kept = evidence.match === true;
  const report = { kept, objective: run.objective, quality: run.quality, metrics: run.metrics, replay: evidence, end: run.end };
  if (kept) {
    const directory = 'build/pilot/video';
    fs.mkdirSync(directory, { recursive: true });
    const video = path.join(directory, recipe.id + '.mp4');
    const tmp = path.join(attempt, recipe.id + '.tmp.mp4');
    const start = run.captions.find(c => c.frame >= run.start)?.frame ?? run.start;
    const end = Math.min(run.frames, start + 3600);
    const ranges = (recipe.clipRanges ?? [[start, end]]).map(([a, b = run.frames]) => [a, b]);
    if (!ranges.length || ranges.some(([a, b], i) => !Number.isInteger(a) || !Number.isInteger(b) ||
        a < 0 || a >= b || b > run.frames || (i > 0 && a < ranges[i - 1][1])))
      throw new Error('Clip ranges must be ordered, non-overlapping frame intervals in the movie');
    const clip = spawnSync(process.execPath, ['tools/autopilot/video.mjs', movie, tmp,
      '--clips', ranges.map(([a, b]) => `${a}-${b}`).join(','), '--normal-speed',
      '--label', recipe.title, '--audio', '--caption-bar',
      ...options],
      { stdio: 'inherit' });
    if (clip.error || clip.status !== 0) {
      report.kept = false;
      report.videoError = clip.error?.message ?? `renderer exited ${clip.status}`;
    } else {
      fs.renameSync(tmp, video);
      report.video = video;
    }
  }
  write(path.join(attempt, 'report.json'), report);
  if (report.kept) {
    fs.cpSync(attempt, out, { recursive: true });
    if (run.save === path.join(attempt, 'battery.sav')) {
      const save = path.join(out, 'battery.sav');
      write(path.join(out, 'movie.json'), { ...run, save });
      const coverageFile = path.join(out, 'coverage.json');
      const coverage = JSON.parse(fs.readFileSync(coverageFile, 'utf8'));
      write(coverageFile, { ...coverage, save });
    }
  } else {
    process.stderr.write(`Rejected take saved to ${attempt}\n`);
  }
  console.log(JSON.stringify(report, null, 2));
  process.exitCode = report.kept ? 0 : 1;
}
