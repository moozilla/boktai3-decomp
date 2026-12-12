// Run the gclsubset suites under `node --test` so tools/test_all.py picks them up.
// The ROM audit (every procedure and the linked bank recompile byte for byte) runs
// only when the local baserom.gba is present; it reads the image and writes nothing.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { existsSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import path from 'node:path';

const here = path.dirname(fileURLToPath(import.meta.url));
const rom = path.resolve(here, '../../baserom.gba');

function run(...args) {
  const result = spawnSync(process.execPath, args, { cwd: here, encoding: 'utf8' });
  assert.equal(result.status, 0, result.stdout + result.stderr);
  return result.stdout;
}

test('language, encoding and linker', () => { run('test.js'); });
test('lab page scripts', () => { run('test_lab.js'); });
test('ROM audit: every procedure and the bank round-trip', { skip: !existsSync(rom) && 'no baserom.gba' }, () => {
  const report = JSON.parse(run('audit.js', rom));
  assert.equal(report.rejected, 0);
  assert.equal(report.procedures, 5616);
  assert.equal(report.aliases, 11376);
  assert.equal(report.procedureBytes, 558244);
  assert.equal(report.unresolvedTargets, 0);
  assert.ok(report.linked);
  run('test_edit.js', rom);
});
