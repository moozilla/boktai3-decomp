// Print each engine's projection at chosen input polls of a ledger replay,
// to write a reviewed `expectedOutcome` or `portcov-v3` outcome:
//   node tools/portcov/describe-polls.mjs build/portcov/runs/auto/ID [POLL...] [--boss]
// Without polls it prints the first and the closing poll. A negative poll
// counts back from the closing poll. --boss lists only boss actors.
import fs from 'node:fs';
import path from 'node:path';
import * as projection from './projection.mjs';

const args = process.argv.slice(2);
const run = args.find(a => !a.startsWith('-') || /^-\d+$/.test(a));
if (!run) throw new Error('Usage: node tools/portcov/describe-polls.mjs RUN_DIR [POLL...] [--boss]');
const bossOnly = args.includes('--boss');
const measurement = JSON.parse(fs.readFileSync(path.join(run, 'measurement.json'), 'utf8'));
const closing = measurement.polls - 1;
const asked = args.filter(a => a !== run && /^-?\d+$/.test(a)).map(Number).map(n => (n < 0 ? closing + 1 + n : n));
const polls = asked.length ? asked : [0, closing];

function samplesAt(file) {
  const bytes = fs.readFileSync(file), found = new Map();
  for (let offset = 0, tick = 0; offset < bytes.length; tick++) {
    const size = projection.sampleSize(bytes, offset);
    if (!size) break;
    if (polls.includes(tick)) found.set(tick, projection.describeSample(bytes.subarray(offset, offset + size)));
    offset += size;
  }
  return found;
}

const dir = path.join(run, 'rom');
const engines = { port: samplesAt(path.join(dir, 'portcov-expected.bin')),
  rom: samplesAt(path.join(dir, `${projection.PROJECTION}.bin`)) };
console.log(JSON.stringify({ status: measurement.status, rom: measurement.rom?.status, through: measurement.rom?.through, closing }));
for (const tick of polls) {
  for (const [engine, found] of Object.entries(engines)) {
    const seen = found.get(tick);
    if (seen && bossOnly) seen.actors = seen.actors.filter(a => a.family === 'boss');
    console.log(engine, tick, JSON.stringify(seen ?? null));
  }
}
