// Probe helper (play25): replay a probe's movie (KEEP=1 writes it) on the port with coverage and
// list which functions of a targets.py TSV it entered (trial frames are not in the movie).
//   node tools/pilot/probes/cov-targets.mjs build/probe-XXXX/movie.json [targets.tsv] [GATE_SUBSTRING]
import fs from 'node:fs';
import path from 'node:path';
import { replay } from '../record.mjs';

const [, , moviePath, tsv = 'build/play25/targets.tsv', gate = ''] = process.argv;
const run = JSON.parse(fs.readFileSync(moviePath));
const out = path.join(path.dirname(moviePath), 'cov');
fs.mkdirSync(out, { recursive: true });
await replay(run, out, { verify: false });
const entered = new Set(JSON.parse(fs.readFileSync(path.join(out, 'coverage.json'))).functions.map(f => f.name));
const rows = fs.readFileSync(tsv, 'utf8').trim().split('\n').slice(1).map(l => l.split('\t'));
for (const [address, name, , kind, value] of rows)
  if (entered.has(name) && value.includes(gate)) console.log('entered', address, name, '|', kind, value.split(';')[0]);
