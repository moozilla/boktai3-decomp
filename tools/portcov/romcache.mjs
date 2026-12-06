// Content-addressed cache of ROM harness runs.
//
// A ROM verification run is a pure function of the ROM, the harness and the
// mGBA library (PORTCOV_ROM_FINGERPRINT), the harness script, the expected
// port observations it compares online, the battery and the coverage mode.
// The port binary enters only through those expected observations. When a
// port rebuild leaves a recipe's observations byte-identical, the earlier ROM
// run is reused and only the port side replays.
//
// PORTCOV_ROM_CACHE names the cache folder. PORTCOV_ROM_CACHE_READ=0 records
// runs without reusing any (the ledger's --fresh).
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import zlib from 'node:zlib';
import { runRom } from '../autopilot/lib/rom.mjs';

// Files the caller writes into the output folder before the run.
const INPUTS = new Set(['harness.txt', 'portcov-expected.bin']);

function key(script, out, options) {
  const digest = createHash('sha256');
  const field = value => digest.update(`${value.length}:`).update(value);
  field(process.env.PORTCOV_ROM_FINGERPRINT);
  const { save, coverage = false, render = true, keyTickPc } = options;
  field(JSON.stringify({ coverage, render, keyTickPc: keyTickPc ?? null }));
  // The harness records branch targets instead of every instruction with this set.
  if (process.env.BOKTAI3_EXEC_BRANCHES) field('exec-branches');
  field(fs.readFileSync(script));
  const expected = path.join(out, 'portcov-expected.bin');
  field(fs.existsSync(expected) ? fs.readFileSync(expected) : Buffer.alloc(0));
  field(save ? fs.readFileSync(save) : Buffer.from('no battery'));
  return digest.digest('hex');
}

// PORTCOV_ROM_TIMES names a log that gets one JSON line per ROM run: the
// output folder, cache hit or miss and wall milliseconds (the ledger's profile).
function logTime(out, hit, start) {
  const file = process.env.PORTCOV_ROM_TIMES;
  if (file) fs.appendFileSync(file, JSON.stringify({ out, hit, ms: Math.round(performance.now() - start) }) + '\n');
}

export function runRomCached(script, out, options = {}) {
  const start = performance.now();
  try {
    const [hit, lines] = runRomRecord(script, out, options);
    logTime(out, hit, start);
    return lines;
  } catch (error) {
    logTime(out, false, start);
    throw error;
  }
}

function runRomRecord(script, out, options) {
  const folder = process.env.PORTCOV_ROM_CACHE;
  if (!folder || !process.env.PORTCOV_ROM_FINGERPRINT) return [false, runRom(script, out, options)];
  const record = path.join(folder, `${key(script, out, options)}.json.gz`);
  if (process.env.PORTCOV_ROM_CACHE_READ !== '0' && fs.existsSync(record)) {
    try {
      const { files, lines } = JSON.parse(zlib.gunzipSync(fs.readFileSync(record)));
      for (const [name, data] of Object.entries(files))
        fs.writeFileSync(path.join(out, name), zlib.gunzipSync(Buffer.from(data, 'base64')));
      return [true, lines];
    } catch {
      // An unreadable record is replaced by a fresh run.
    }
  }
  // Record only what this run wrote, not leftovers of an earlier one.
  const stamp = name => { const s = fs.statSync(path.join(out, name)); return `${s.mtimeMs}:${s.size}:${s.ino}`; };
  const before = new Map(fs.readdirSync(out).map(name => [name, stamp(name)]));
  const lines = runRom(script, out, options);
  const files = {};
  for (const entry of fs.readdirSync(out, { withFileTypes: true })) {
    if (!entry.isFile() || INPUTS.has(entry.name) || before.get(entry.name) === stamp(entry.name)) continue;
    files[entry.name] = zlib.gzipSync(fs.readFileSync(path.join(out, entry.name))).toString('base64');
  }
  fs.mkdirSync(folder, { recursive: true });
  const temp = `${record}.${process.pid}.tmp`;
  fs.writeFileSync(temp, zlib.gzipSync(JSON.stringify({ files, lines })));
  fs.renameSync(temp, record);
  return [false, lines];
}
