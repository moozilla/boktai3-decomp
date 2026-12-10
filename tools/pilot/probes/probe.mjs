// Probe: play a segment-shaped module on the port only and print what it logs.
// node tools/pilot/probes/probe.mjs MODULE.mjs (PILOT_LOG=1 for segment logs, KEEP=1 to save the movie)
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { openPilot } from '../pilot.mjs';

const [, , target] = process.argv;
const { default: recipe } = await import(pathToFileURL(path.resolve(target)));
const out = fs.mkdtempSync(process.env.PROBE_OUT ?? 'build/probe-');
const pilot = await openPilot({ save: recipe.save, out, wasm: process.env.PROBE_WASM, rawBattery: recipe.rawBattery === true,
  calibrateSensor: recipe.calibrateSensor === true, ...(recipe.time && { time: recipe.time }), onBoot: recipe.onBoot });
const t0 = Date.now();
const result = pilot.run(recipe.play);
console.log('RESULT', result, ((Date.now() - t0) / 1000).toFixed(0) + 's');
if (process.env.KEEP) {
  const run = pilot.recording({ ...recipe, result });
  fs.writeFileSync(path.join(out, 'movie.json'), JSON.stringify(run));
  console.log('movie', path.join(out, 'movie.json'), JSON.stringify(run.quality));
}
