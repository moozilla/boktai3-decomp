// Check reviewed scene and actor outcomes in an existing strict replay.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import * as projection from './projection.mjs';

const [recipePath, romRun] = process.argv.slice(2);
assert(recipePath && romRun, 'Usage: check-projection-outcome.mjs RECIPE ROM_RUN_DIR');
const recipe = JSON.parse(fs.readFileSync(recipePath));
const { observer, samples } = recipe.outcome;
assert.equal(observer, projection.PROJECTION, 'Replay and outcome projection versions must agree');
assert.equal(typeof projection.sampleSize, 'function', 'The outcome needs the variable-length actor projection');
assert(samples.length >= 2, 'The outcome needs initial and closing observations');

const runs = recipe.tickKeyRuns;
const keys = runs.flatMap(([key, count]) => Array(count).fill(key));
assert.equal(samples.at(-1).tick, keys.length - 1, 'The last outcome must close the interval');
const log = fs.readFileSync(path.join(romRun, 'harness.log'), 'utf8');
assert(log.split(/\r?\n/).includes(`${observer} complete ${keys.length} 0`),
  'The ROM did not report a complete controller-only replay');
const port = fs.readFileSync(path.join(romRun, 'portcov-expected.bin'));
const rom = fs.readFileSync(path.join(romRun, `${observer}.bin`));
assert(port.equals(rom), 'Port and ROM projections differ');

let offset = 0, sampleIndex = 0;
for (let tick = 0; tick < keys.length; tick++) {
  const size = projection.sampleSize(rom, offset);
  assert(size, `Missing ROM projection at poll ${tick}`);
  assert.equal(rom.readUInt16LE(offset + projection.KEYS_OFFSET), keys[tick], `Incorrect keys at poll ${tick}`);
  const expected = samples[sampleIndex];
  if (expected?.tick === tick) {
    const sample = projection.describeSample(rom.subarray(offset, offset + size));
    const { scene, playerLife, position, boss, roomActor } = expected;
    assert.equal(sample.presence & 1, 1, `Missing game state at poll ${tick}`);
    const hasPlayer = (sample.presence & 4) !== 0;
    assert.equal(hasPlayer ? sample.playerLife : null, playerLife, `Wrong player life at poll ${tick}`);
    assert.equal(sample.scene, scene, `Wrong scene at poll ${tick}`);
    if (position) assert.deepEqual(sample.position, position, `Wrong player position at poll ${tick}`);
    assert(Boolean(boss) !== Boolean(roomActor), 'Outcome must identify one boss or room actor');
    const target = boss ?? roomActor;
    const family = boss ? 'boss' : 'room';
    if (roomActor) assert(Number.isInteger(roomActor.id), 'Expected a room actor ID');
    const actors = sample.actors.filter(actor =>
      actor.family === family && actor.type === target.type && (boss || actor.id === target.id));
    if (target.absent) {
      assert.equal(actors.length, 0, `Unexpected ${family} actor at poll ${tick}`);
      assert(target.hp === undefined && target.partHp === undefined, 'An absent actor cannot have HP observations');
    } else {
      assert.equal(actors.length, 1, `Missing or ambiguous ${family} actor at poll ${tick}`);
      const [actor] = actors;
      assert.equal(actor.hp, target.hp, `Wrong ${family} actor life at poll ${tick}`);
      if (target.partHp) {
        assert.deepEqual(actor.partHp, target.partHp, `Wrong ${family} part life at poll ${tick}`);
      }
    }
    sampleIndex++;
  }
  offset += size;
}
assert.equal(offset, rom.length, 'Unexpected projection data after the closing poll');
assert.equal(sampleIndex, samples.length, 'All outcome samples must appear in poll order');
console.log(`${observer}: ${samples.length} reviewed outcomes matched through poll ${keys.length - 1}`);
