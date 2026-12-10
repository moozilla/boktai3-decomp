import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { scriptFor, validatePort, validateRom } from './measure.mjs';
import { ACTOR_BYTES, ACTOR_HP_OFFSET, describeSample, HEADER_BYTES, KEYS_OFFSET, MAX_SAMPLE_BYTES, project } from './projection.mjs';

function fixture() {
  const samples = Buffer.alloc(3 * HEADER_BYTES);
  samples.writeUInt16LE(1, HEADER_BYTES + KEYS_OFFSET);
  return {
    observations: { samples, frames: [3, 4, 8], applied: 0 },
    keys: [0, 1, 0], footer: { status: 'complete', polls: 3, commands: 0 },
  };
}

test('requires complete observations from both executors', () => {
  const { observations, keys, footer } = fixture();
  assert.equal(validatePort(observations, keys, [], true), null);
  assert.equal(validateRom(observations, observations.samples, footer, keys.length, 0).status, 'match');
  const truncated = observations.samples.subarray(0, -HEADER_BYTES);
  assert.equal(validateRom(observations, truncated, footer, keys.length, 0).status, 'incomplete');
  assert.equal(validatePort({ ...observations, samples: truncated, frames: [3, 4] }, keys, [], true).status, 'incomplete');
  assert.equal(validatePort(observations, keys, [], false).status, 'incomplete');
  assert.equal(validatePort({ ...observations, samples: truncated }, keys, [], true).status, 'incomplete');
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
  const actorFrame = Buffer.alloc(HEADER_BYTES + ACTOR_BYTES);
  actorFrame[19] = 1;
  actorFrame[HEADER_BYTES + 21] = 1;
  const health = HEADER_BYTES + ACTOR_HP_OFFSET;
  actorFrame.writeInt16LE(8, health);
  observations.samples = Buffer.concat([actorFrame, observations.samples.subarray(HEADER_BYTES)]);
  assert.equal(validatePort(observations, keys, [], true), null);
  const rom = Buffer.from(observations.samples);
  rom.writeInt16LE(7, health);
  assert.equal(validateRom(observations, rom, footer, keys.length, 0).status, 'incomplete');
  const failed = validateRom(observations, rom.subarray(0, actorFrame.length),
    { status: 'different', polls: 1, commands: 0 }, keys.length, 0);
  assert.equal(failed.status, 'different');
  assert.equal(failed.through, -1);
  assert.equal(failed.changes.actors.port[0].hp, 8);
  assert.equal(failed.changes.actors.rom[0].hp, 7);
});

test('room, scene and boss actors retain type, position and HP in spawn order', () => {
  const older = 0x02001000, newer = 0x02001400;
  const tail = 0x02002000, head = tail + 8;
  const manager = 0x02002500, npc = 0x02003000, inactiveNpc = 0x02003400, resource = 0x086054d4;
  const count = 0x02004000, nidhoggr = 0x02008000;
  const memory = new Map([
    [0x020004a8, 0x02002300], [0x020004ac, head], [head, tail], [head + 4, newer], [tail + 4, older],
    [older + 0x98, 4], [older + 0x9c, 17], [older + 0x5c, 150],
    [newer + 0x98, 5], [newer + 0x9c, 29], [newer + 0x5e, 121],
    [0x02000480, manager], [manager + 0x1c, inactiveNpc], [inactiveNpc + 0x2ec, npc],
    [npc, 1], [npc + 0x2bc, resource], [resource, 2], [resource + 2, 5], [npc + 0x5c, 3], [npc + 0x68, 11],
    [0x03005240, 3], [0x03005280 + 8 * 8, count], [0x03005280 + 9 * 8, nidhoggr],
    [count + 0xc, 0x08028f49], [count + 0x10, 2], [count + 0x54, 110], [count + 0x94, 200],
    [nidhoggr + 0xc, 0x0819744d], [nidhoggr + 0x10, 0xffff], [nidhoggr + 0x5404, 7],
    [nidhoggr + 0x7276, 220], [nidhoggr + 0x728a, 50],
  ]);
  const read = addr => memory.get(addr) ?? 0;
  const sample = Buffer.alloc(MAX_SAMPLE_BYTES);
  const size = project({ getUint8: read, getUint16: read, getUint32: read }, sample);
  assert.equal(size, HEADER_BYTES + 5 * ACTOR_BYTES);
  assert.deepEqual(describeSample(sample.subarray(0, size)).actors, [
    { family: 'room', type: 4, hp: 17, id: 0, position: [150, 0, 0] },
    { family: 'room', type: 5, hp: 29, id: 0, position: [0, 121, 0] },
    { family: 'scene', type: 517, hp: null, id: 3, position: [11, 0, 0] },
    { family: 'boss', type: 0x0819744c, hp: 220, id: 0xffff, position: [7, 0, 0],
      partHp: [0, 0, 0, 0, 0, 0, 0, 0, 0, 50, 0] },
    { family: 'boss', type: 0x08028f48, hp: 200, id: 2, position: [110, 0, 0] },
  ]);
});

test('the room registry head can point to freed storage after teardown', () => {
  const read = addr => addr === 0x020004ac ? 0xffffffff : 0;
  const sample = Buffer.alloc(MAX_SAMPLE_BYTES);
  const size = project({ getUint8: read, getUint16: read, getUint32: read }, sample);
  assert.equal(size, HEADER_BYTES);
  assert.deepEqual(describeSample(sample.subarray(0, size)).actors, []);
});

test('Vanargand head supplies its live 32-bit collision position', () => {
  const head = 0x02004000;
  const memory = new Map([
    [0x03005280 + 8 * 8, head], [head + 0xc, 0x081f1bf9], [head + 0x10, 7],
    [head + 0x54, 0xeeee], [head + 0x94, 1000],
    [head + 0x268, 0xfff9c001], [head + 0x26c, 0x12002], [head + 0x270, 0x1c003],
  ]);
  const read = addr => memory.get(addr) ?? 0;
  const sample = Buffer.alloc(MAX_SAMPLE_BYTES);
  const size = project({ getUint8: read, getUint16: read, getUint32: read }, sample);
  assert.equal(size, HEADER_BYTES + ACTOR_BYTES);
  assert.deepEqual(describeSample(sample.subarray(0, size)).actors, [
    { family: 'boss', type: 0x081f1bf8, id: 7, position: [-409599, 73730, 114691], hp: 1000 },
  ]);
});

test('the actor list belongs to the live registry manager', () => {
  const head = 0x02002000;
  const memory = new Map([[0x020004ac, head], [head + 4, 0x00260359]]);
  const read = addr => memory.get(addr) ?? 0;
  const view = { getUint8: read, getUint16: read, getUint32: read };
  const sample = Buffer.alloc(MAX_SAMPLE_BYTES);
  const size = project(view, sample);
  assert.equal(size, HEADER_BYTES);
  assert.deepEqual(describeSample(sample.subarray(0, size)).actors, []);
  memory.set(0x020004a8, 0x02002100);
  assert.equal(project(view, sample), 0);
});


test('the Bike Battle peer attaches at power-on only for a configured replay', () => {
  const replay = { ticks: [0], time: '2005-10-01T07:00:00Z', solar: 100, solarLog: [] };
  const script = (options) => scriptFor(options, [], 0x08219b24, [0], 'check');
  assert.doesNotMatch(script(replay), /cable /);
  const connected = script({ ...replay, cablePeer: 'bike-lobby' });
  assert(connected.indexOf('cable bike-lobby\n') >= 0);
  assert(connected.indexOf('cable bike-lobby\n') < connected.indexOf('holdt '));
  assert.match(script({ ...replay, cablePeer: 'bike-race' }), /^cable bike-race$/m);
  assert.match(script({ ...replay, cablePeer: 'data-distribution' }), /^cable data-distribution$/m);
  assert.match(script({ ...replay, cablePeer: 'rfu-adapter' }), /^cable rfu-adapter$/m);
  assert.match(script({ ...replay, cablePeer: 'rfu-crossover' }), /^cable rfu-crossover$/m);
  assert.match(script({ ...replay, cablePeer: 'rfu-crossover-win' }), /^cable rfu-crossover-win$/m);
  assert.match(script({ ...replay, cablePeer: 'rfu-crossover-timeout' }), /^cable rfu-crossover-timeout$/m);
  assert.match(script({ ...replay, cablePeer: 'rfu-crossover-four-timeouts' }), /^cable rfu-crossover-four-timeouts$/m);
  assert.match(script({ ...replay, cablePeer: 'rfu-crossover-fruit' }), /^cable rfu-crossover-fruit$/m);
  assert.match(script({ ...replay, cablePeer: 'rfu-crossover-signal-loss' }), /^cable rfu-crossover-signal-loss$/m);
  assert.match(script({ ...replay, cablePeer: 'rfu-crossover-recovery' }), /^cable rfu-crossover-recovery$/m);
  assert.match(script({ ...replay, cablePeer: 'rfu-crossover-request-error' }), /^cable rfu-crossover-request-error$/m);
  assert.match(script({ ...replay, cablePeer: 'rfu-crossover-wrong-serial' }), /^cable rfu-crossover-wrong-serial$/m);
  assert.match(script({ ...replay, cablePeer: 'rfu-crossover-oversize-status' }), /^cable rfu-crossover-oversize-status$/m);
  assert.throws(() => script({ ...replay, cablePeer: 'unknown' }), /Unknown cable peer/);
});
