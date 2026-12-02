// Link a live Hresvelgr shot, its collision, and the player's contact response.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const PROBES = [
  ['initialize', 0x081a34b4], // Hresvelgr_InitShotCollider
  ['collide', 0x081a349c], // Hresvelgr_OnShotCollision
  ['release', 0x081a3380], // Hresvelgr_ReleaseShot
  ['response', 0x0815e1f0], // PlayerContact_ApplyResponse
];
const HEALTH = [[0x424, 2, 0x02000580], [0x94, 2, 0x020005ac]];
const SHOT_COLLIDER = 0x2c;
const PLAYER_COLLIDER = 0x230;

function describeHit(events, watch) {
  const shots = events.filter(event => event.name === 'initialize' && event.tick < watch.from)
    .map(event => event.args[0]);
  assert.equal(shots.length, 32, 'Expected one initialized shot pool');
  assert.equal(new Set(shots).size, 32, 'Ambiguous shot identities');
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through);
  assert.deepEqual(active.map(event => event.name), ['collide', 'release', 'response'],
    'Expected one collision, shot release and player response');
  const [hit, release, response] = active;
  const [attack, defender, shot] = hit.args;
  const [player, source, target] = response.args;
  const slot = shots.indexOf(shot);
  assert(slot >= 0 && player, 'Unidentified shot or player');
  assert.equal(attack, shot + SHOT_COLLIDER, 'Collision does not belong to that shot');
  assert.equal(release.args[0], shot, 'Collision released a different shot');
  assert.equal(source, attack, 'Player response used a different attack collider');
  assert.equal(target, defender, 'Player response used a different defender');
  assert.equal(target, player + PLAYER_COLLIDER, 'Contact did not target the player body collider');
  return { slot, collision: hit.tick, release: release.tick, response: response.tick };
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/hresvelgr-shot.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.hresvelgrShotV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const events = [];
  const samples = await playPort(replay, wasm, HEALTH, (g, tick) => {
    for (const [name, address] of PROBES)
      g.on(address, args => { events.push({ tick: tick(), name, args }); });
  });
  const rom = playRom(replay, out, HEALTH, PROBES);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const portHit = describeHit(events, watch);
  const romHit = describeHit(rom.events, watch);
  compare([portHit], [romHit], 'Port and ROM shot outcome differs');
  assert.deepEqual(portHit, watch.event, 'Wrong Hresvelgr shot outcome');
  const health = watch.health.map(([tick]) => [tick, ...samples[tick].slice(2)]);
  assert.deepEqual(health, watch.health, 'Wrong player or boss HP sequence');
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify({ portHit, health }) + '\n');
  console.log(`${file}: matched shot ${portHit.slot} and its player damage through poll ${watch.through}`);
}

await main();
