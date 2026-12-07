#!/usr/bin/env node
// Lag VBlank scan: does any committed recipe's agreement change when the port replays the ROM's
// recorded lag VBlanks? For each movie recipe, `vblanks.mjs record` (without --write) runs the
// port without a schedule against the ROM (round 1: the ledger's condition), then with the
// schedule the ROM recorded (--confirm). One TSV line per recipe:
//   recipe, polls, lag pairs, extra frames, status without the schedule, status with it.
//
//   node tools/portcov/vblank_scan.mjs OUT.tsv [-j N] [--only REGEX]
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';

const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname), '../..');
const argv = process.argv.slice(2);
const opt = (k, d) => { const i = argv.indexOf(k); return i < 0 ? d : argv[i + 1]; };
const out = argv.find((a, i) => !a.startsWith('-') && !argv[i - 1]?.startsWith('-'));
if (!out) throw new Error('Usage: vblank_scan.mjs OUT.tsv [-j N] [--only REGEX]');
const jobs = Number(opt('-j', 2));
const only = opt('--only') && new RegExp(opt('--only'));
const dir = path.join(ROOT, 'tools/portcov/recipes');
const recipes = fs.readdirSync(dir).filter((f) => f.endsWith('.json') && (!only || only.test(f))).sort();
const done = new Set(fs.existsSync(out) ? fs.readFileSync(out, 'utf8').split('\n').map((l) => l.split('\t')[0]) : []);
const todo = recipes.filter((f) => !done.has(f));

function scan(file) {
  return new Promise((resolve) => {
    const child = spawn('nice', ['-n', '10', 'node', 'tools/portcov/vblanks.mjs', 'record', path.join(dir, file), '--confirm'],
      { cwd: ROOT, stdio: ['ignore', 'pipe', 'pipe'] });
    let text = '';
    child.stdout.on('data', (d) => { text += d; });
    child.stderr.on('data', (d) => { text += d; });
    child.on('close', () => {
      // vblanks.mjs keeps its last round under build/portcov/vblanks; the scan needs only the summary.
      fs.rmSync(path.join(ROOT, 'build/portcov/vblanks', path.basename(file, '.json')), { recursive: true, force: true });
      const rounds = [...text.matchAll(/^round (\d+): port (\d+) polls \(extra frames (\d+), ahead (\d+), stalled (\d+)\); ROM (.*?), (\d+) waits, (\d+) lag pairs/gm)];
      if (!rounds.length) return resolve([file, '', '', '', 'error', text.trim().split('\n').slice(-1)[0] ?? '']);
      const first = rounds[0], last = rounds[rounds.length - 1];
      resolve([file, first[2], last[8], last[3], first[6], `${last[6]}${Number(last[4]) || Number(last[5]) ? ` (ahead ${last[4]}, stalled ${last[5]})` : ''}`]);
    });
  });
}

let next = 0;
async function worker() {
  while (next < todo.length) {
    const file = todo[next++];
    const row = await scan(file);
    fs.appendFileSync(out, row.join('\t') + '\n');
    console.log(row.join('\t'));
  }
}
await Promise.all(Array.from({ length: jobs }, worker));
