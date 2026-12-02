// Verify that the deck cannon's projectile destroys the reviewed Nidhoggr part.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const PROBES = [
  ['spawn', 0x08199f34], // DeckCannon_InitProjectile
  ['collide', 0x08199f00], // DeckCannon_OnProjectileCollision
  ['receive', 0x08193874], // Nidhoggr_ReceivePartContact
];
const BOSS_LIFE = [[0x618, 4]]; // The active boss HUD reads GameState+0x618.
const PART_COLLIDERS = 0x66d8;
const COLLIDER_SIZE = 0x54;
const SHOT_COLLIDER = 0x60;

function describeHit(events, through) {
  const active = events.filter(event => event.tick < through);
  const [spawn, collision, receive] = active;
  assert.deepEqual(active.map(event => event.name), ['spawn', 'collide', 'receive'],
    'Expected one cannon projectile, collision and Nidhoggr contact in order');
  const [, shot, , orientation] = spawn.args;
  const [collider, opponent, owner] = collision.args;
  const [, defender, boss] = receive.args;
  assert(shot && boss && defender, 'Missing shot, boss or defender');
  assert.equal(collider, shot + SHOT_COLLIDER, 'Collision came from a different projectile');
  assert.equal(owner, shot, 'Collision callback reported a different shot owner');
  // The contact manager passes a copy of the attacking collider to this callback.
  assert.equal(defender, opponent, 'Cannon projectile hit a different defender');
  const part = (defender - boss - PART_COLLIDERS) / COLLIDER_SIZE;
  assert(Number.isInteger(part) && part >= 0 && part < 26, 'Defender is outside the boss part array');
  return { firedAt: spawn.tick, orientation, collidedAt: collision.tick, hitAt: receive.tick, part };
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/nidhoggr-cannon.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.nidhoggrCannonV1;
  assert(watch && watch.through === replay.keys.length - 1 &&
    watch.event.hitAt < watch.through, 'Expected a closing poll after the Nidhoggr hit');

  const events = [];
  const samples = await playPort(replay, wasm, BOSS_LIFE, (g, tick) => {
    for (const [name, address] of PROBES) {
      g.on(address, args => { events.push({ tick: tick(), name, args }); });
    }
  });
  const rom = playRom(replay, out, BOSS_LIFE, PROBES);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const portHit = describeHit(events, watch.through);
  const romHit = describeHit(rom.events, watch.through);
  compare([portHit], [romHit], 'Port and ROM cannon outcome differs');
  assert.deepEqual(portHit, watch.event, 'Wrong cannon hit');
  assert.equal(samples[watch.event.hitAt][2], watch.lifeBefore, 'Wrong pre-impact boss life');
  assert.equal(samples[watch.through][2], watch.lifeAfter, 'Wrong closing boss life');
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify(portHit) + '\n');
  console.log(`${file}: matched cannon hit on part ${portHit.part}. Boss life ${watch.lifeBefore} -> ${watch.lifeAfter} through poll ${watch.through}`);
}

await main();
