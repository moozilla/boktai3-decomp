import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { test } from 'node:test';
import { runRomCached } from './romcache.mjs';

test('a ROM run is reused only for identical inputs', t => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'portcov-romcache-'));
  t.after(() => fs.rmSync(dir, { recursive: true, force: true }));
  const harness = path.join(dir, 'harness');
  const counter = path.join(dir, 'runs');
  // The fake harness counts its runs and writes one output from the expected stream.
  fs.writeFileSync(harness, `#!/bin/sh\necho run >> ${counter}\ncat "$3/portcov-expected.bin" "$2" > "$3/portcov-v3.bin"\n`);
  fs.chmodSync(harness, 0o755);
  const saved = { ...process.env };
  t.after(() => { process.env = saved; });
  Object.assign(process.env, { BOKTAI3_HARNESS: harness, PORTCOV_ROM_CACHE: path.join(dir, 'cache'),
    PORTCOV_ROM_FINGERPRINT: 'rom+harness', PORTCOV_ROM_CACHE_READ: '1' });
  const out = path.join(dir, 'out');
  fs.mkdirSync(out);
  const script = path.join(out, 'harness.txt');
  const attempt = (expected, text = 'trace\n') => {
    fs.writeFileSync(script, text);
    fs.writeFileSync(path.join(out, 'portcov-expected.bin'), expected);
    fs.rmSync(path.join(out, 'portcov-v3.bin'), { force: true });
    runRomCached(script, out, { render: false });
    return fs.readFileSync(path.join(out, 'portcov-v3.bin'), 'utf8');
  };
  const runs = () => fs.readFileSync(counter, 'utf8').split('\n').filter(Boolean).length;
  assert.equal(attempt('A'), 'Atrace\n');
  assert.equal(attempt('A'), 'Atrace\n');
  assert.equal(runs(), 1);
  assert.equal(attempt('B'), 'Btrace\n');
  assert.equal(attempt('A', 'check\n'), 'Acheck\n');
  assert.equal(runs(), 3);
  process.env.PORTCOV_ROM_FINGERPRINT = 'other harness';
  attempt('A');
  process.env.PORTCOV_ROM_CACHE_READ = '0';
  attempt('A');
  assert.equal(runs(), 5);
});
