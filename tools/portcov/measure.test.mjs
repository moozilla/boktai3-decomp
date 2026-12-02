import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { validatePort, validateRom } from './measure.mjs';
import { describeSample, KEYS_OFFSET, project, SAMPLE_BYTES } from './projection.mjs';

function fixture() {
  const samples = Buffer.alloc(3 * SAMPLE_BYTES);
  samples.writeUInt16LE(1, SAMPLE_BYTES + KEYS_OFFSET);
  return {
    observations: { samples, frames: [3, 4, 8], applied: 0 },
    keys: [0, 1, 0], footer: { status: 'complete', polls: 3, commands: 0 },
  };
}

test('requires complete observations from both executors', () => {
  const { observations, keys, footer } = fixture();
  assert.equal(validatePort(observations, keys, [], true), null);
  assert.equal(validateRom(observations, observations.samples, footer, keys.length, 0).status, 'match');
  const truncated = observations.samples.subarray(0, -SAMPLE_BYTES);
  assert.equal(validateRom(observations, truncated, footer, keys.length, 0).status, 'incomplete');
  assert.equal(validatePort({ ...observations, samples: truncated, frames: [3, 4] }, keys, [], true).status, 'incomplete');
  assert.equal(validatePort(observations, keys, [], false).status, 'incomplete');
  assert.equal(validateRom(observations, observations.samples, { ...footer, commands: 1 }, keys.length, 0).status, 'incomplete');
});

test('one changed input fails a recipe', () => {
  const { observations, keys } = fixture();
  keys[1] = 2;
  const result = validatePort(observations, keys, [], true);
  assert.equal(result.status, 'different');
  assert.equal(result.through, -1);
  assert.equal(result.tick, 1);
});

test('changing observed HP invalidates the entire interval', () => {
  const { observations, keys, footer } = fixture();
  observations.samples[19] = 1;
  observations.samples.writeInt16LE(8, 22);
  const rom = Buffer.from(observations.samples);
  rom.writeInt16LE(7, 22);
  assert.equal(validateRom(observations, rom, footer, keys.length, 0).status, 'incomplete');
  const failed = validateRom(observations, rom.subarray(0, SAMPLE_BYTES),
    { status: 'different', polls: 1, commands: 0 }, keys.length, 0);
  assert.equal(failed.status, 'different');
  assert.equal(failed.through, -1);
  assert.equal(failed.changes.actors.port[0].hp, 8);
  assert.equal(failed.changes.actors.rom[0].hp, 7);
});

test('registry actors retain type, position and HP in spawn order', () => {
  const older = 0x02001000, newer = 0x02001400;
  const tail = 0x02002000, head = tail + 8;
  const memory = new Map([
    [0x020004a8, 0x02002100],
    [0x020004ac, head], [head, tail], [head + 4, newer], [tail + 4, older],
    [older + 0x98, 4], [older + 0x9c, 17], [older + 0x5c, 150],
    [newer + 0x98, 5], [newer + 0x9c, 29], [newer + 0x5e, 121],
  ]);
  const read = addr => memory.get(addr) ?? 0;
  const sample = Buffer.alloc(SAMPLE_BYTES);
  assert.ok(project({ getUint8: read, getUint16: read, getUint32: read }, sample));
  assert.deepEqual(describeSample(sample).actors, [
    { type: 4, hp: 17, id: 0, position: [150, 0, 0] },
    { type: 5, hp: 29, id: 0, position: [0, 121, 0] },
  ]);
});

test('the actor list belongs to the live registry manager', () => {
  const head = 0x02002000;
  const memory = new Map([[0x020004ac, head], [head + 4, 0x00260359]]);
  const read = addr => memory.get(addr) ?? 0;
  const view = { getUint8: read, getUint16: read, getUint32: read };
  const sample = Buffer.alloc(SAMPLE_BYTES);
  assert.ok(project(view, sample));
  assert.deepEqual(describeSample(sample).actors, []);
  memory.set(0x020004a8, 0x02002100);
  assert.equal(project(view, sample), false);
});
