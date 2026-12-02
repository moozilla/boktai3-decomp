// Review a bank movie's declared outcome after a fresh ledger replay.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import * as projection from './projection.mjs';

const [file, run] = process.argv.slice(2);
if (!file || !run) throw new Error('Usage: node tools/portcov/bank-outcome.mjs RECIPE RUN_DIR');
const { expectedOutcome } = JSON.parse(fs.readFileSync(file, 'utf8'));
const { status, rom, polls } = JSON.parse(fs.readFileSync(path.join(run, 'measurement.json'), 'utf8'));
assert.equal(status, 'pass');
assert.equal(rom.status, 'match');
assert.equal(rom.projection, projection.PROJECTION);
assert.equal(rom.through, polls - 1);
assert.ok(Array.isArray(expectedOutcome) && expectedOutcome.length >= 2, 'An outcome needs pre- and postconditions');
assert.equal(expectedOutcome.at(-1).tick, rom.through, 'Check the closing poll');

function check(engine, samples) {
  let offset = 0, tick = 0, next = 0;
  while (offset < samples.length) {
    const size = projection.sampleSize?.(samples, offset) ?? projection.SAMPLE_BYTES;
    assert.ok(size > 0 && offset + size <= samples.length, `${engine}: incomplete observation at poll ${tick}`);
    if (tick === expectedOutcome[next]?.tick) {
      const seen = projection.describeSample(samples.subarray(offset, offset + size));
      const { tick: _, ...fields } = expectedOutcome[next++];
      assert.ok(Object.keys(fields).length, `Empty expectation at poll ${tick}`);
      for (const [key, value] of Object.entries(fields))
        assert.deepEqual(seen[key], value, `${engine} poll ${tick}: ${key}`);
    }
    tick++;
    offset += size;
  }
  assert.equal(tick, polls, `${engine}: completed poll count`);
  assert.equal(next, expectedOutcome.length, `${engine}: completed outcome samples`);
}

const dir = path.join(run, 'rom');
check('port', fs.readFileSync(path.join(dir, 'portcov-expected.bin')));
check('ROM', fs.readFileSync(path.join(dir, `${projection.PROJECTION}.bin`)));
console.log(`${path.basename(file)}: both engines witnessed ${expectedOutcome.length} outcome samples through poll ${rom.through}`);
