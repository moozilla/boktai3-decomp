// Tie Vanargand's source-linked sweep projectile to Django's damage.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const SWEEP = 0x081aa788; // Vanargand_UpdateSweepingProjectileAttack
const SPAWN = 0x081b71d4; // VanargandProjectile_CreateWithSource
const FIND_SLOT = 0x081b6810; // VanargandProjectilePool_FindFreeSlot
const RESPONSE = 0x0815e1f0; // PlayerContact_ApplyResponse
const PLAYER_LIFE = [[0x424, 2, 0x02000580]];
const SWEEP_RETURNS = [0x081aab0b, 0x081aabb9]; // Thumb returns from the two source-linked spawn calls.
const POOL_SLOTS = 0x24, SLOT_SIZE = 0x234, SHOT_COLLIDER = 0x68, PLAYER_COLLIDER = 0x230;

function describeSweep(events, watch) {
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through);
  const sweeps = active.filter(event => event.name === 'sweep');
  const actions = active.filter(event => event.name !== 'sweep');
  assert(sweeps.length, 'No sweeping attack');
  const boss = sweeps[0].args[0];
  assert(boss && sweeps.every(event => event.args[0] === boss), 'Ambiguous Vanargand identity');
  assert.deepEqual(actions.map(event => event.name), ['spawn', 'slot', 'response'],
    'Expected one source-linked spawn, allocated slot and player response');
  const [spawn, allocation, response] = actions;
  const [pool, origin, , sourceHalf] = spawn.args;
  assert(pool && sourceHalf, 'Sweep projectile has no originating half');
  assert.equal(origin, boss + 0x54, 'Projectile originated from a different actor');
  assert.equal(spawn.tick, allocation.tick, 'Projectile allocation missed the spawn poll');

  const [slot] = allocation.args;
  const index = (slot - pool - POOL_SLOTS) / SLOT_SIZE;
  assert(Number.isInteger(index) && index >= 0 && index < 8, 'Projectile slot is outside the pool');
  const [player, source, defender] = response.args;
  assert(player, 'Missing player response owner');
  assert.equal(source, slot + SHOT_COLLIDER, 'Player response used a different projectile');
  assert.equal(defender, player + PLAYER_COLLIDER, 'Contact did not target the player body collider');
  return { sweep: sweeps[0].tick, spawn: spawn.tick, slot: index, response: response.tick };
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/vanargand-sweep.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.vanargandSweepV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, PLAYER_LIFE, (g, tick) => {
    let sweeping = false;
    g.on(SWEEP, args => { sweeping = true; port.push({ tick: tick(), name: 'sweep', args }); });
    g.on(SWEEP, () => { sweeping = false; }, { exit: true });
    g.on(SPAWN, args => { if (sweeping) port.push({ tick: tick(), name: 'spawn', args }); });
    g.on(FIND_SLOT, args => { if (sweeping) port.push({ tick: tick(), name: 'slot', args }); }, { exit: true });
    g.on(RESPONSE, args => { port.push({ tick: tick(), name: 'response', args }); });
  });
  const rom = playRom(replay, out, PLAYER_LIFE, [
    ['sweep', SWEEP], ['spawn', SPAWN],
    ['slot', SPAWN + 0x1c], // r0 holds the returned slot, immediately after FindFreeSlot.
    ['response', RESPONSE],
  ]);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const romEvents = rom.events.filter(event => event.name !== 'spawn' || SWEEP_RETURNS.includes(event.args[14]));
  const portHit = describeSweep(port, watch), romHit = describeSweep(romEvents, watch);
  compare([portHit], [romHit], 'Port and ROM sweep outcome differs');
  assert.deepEqual(portHit, watch.event, 'Wrong sweep projectile outcome');
  const health = watch.health.map(([tick]) => [tick, samples[tick][2]]);
  assert.deepEqual(health, watch.health, 'Wrong player HP sequence');
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify({ portHit, health }) + '\n');
  console.log(`${file}: matched Vanargand's projectile and player damage through poll ${watch.through}`);
}

await main();
