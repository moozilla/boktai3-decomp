// Run the ROM-free graph regressions under `node --test` so tools/test_all.py picks
// them up. test_build.py (unittest) covers the generator against the local ROM.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import path from 'node:path';

const here = path.dirname(fileURLToPath(import.meta.url));

test('graph regressions', () => {
  const result = spawnSync(process.execPath, ['test_graph.cjs'], { cwd: here, encoding: 'utf8' });
  assert.equal(result.status, 0, result.stdout + result.stderr);
});
