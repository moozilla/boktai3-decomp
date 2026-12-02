// Follow every grid contact into the duel pool and tie one slot to Django's damage.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const PLAYER = 0x02000580;
const PLAYER_FIELDS = [[0x424, 2, PLAYER], [0x34, 2, PLAYER]];
const PATTERN = 0x08029aa8; // NidhoggrDuel_SpawnGridPattern
const CELL = 0x08029a78; // NidhoggrDuel_SpawnGridContact
const SPAWN = 0x080466e4; // NidhoggrDuelMinionPool_SpawnActor
const FIND_SLOT = 0x080466c0; // NidhoggrDuelMinionPool_FindInactiveActor
const RESPONSE = 0x0815e1f0; // PlayerContact_ApplyResponse
const POOL_ACTORS = 0x34, ACTOR_SIZE = 0x118, RESOURCE_COLLIDER = 0x18;

function describeGrid(events, watch) {
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through);
  const pattern = active.shift(), response = active.pop();
  assert.equal(pattern?.name, 'pattern', 'Missing grid pattern');
  assert.equal(response?.name, 'response', 'Missing player response');
  assert(active.length > 0 && active.length % 3 === 0, 'Incomplete grid spawns');
  const [boss] = pattern.args;
  const pool = active[1].args[0];
  assert(boss && pool, 'Missing duel actor or grid pool');

  const cells = [];
  let contactCell;
  for (let i = 0; i < active.length; i += 3) {
    const [cell, spawn, slot] = active.slice(i, i + 3);
    assert.deepEqual([cell.name, spawn.name, slot.name], ['cell', 'spawn', 'slot']);
    assert([cell, spawn, slot].every(event => event.tick === pattern.tick), 'Grid spawn missed the pattern poll');
    const [owner, x, z] = cell.args;
    assert.equal(owner, boss, 'Grid cell belongs to a different duel actor');
    assert(x < 3 && z < 5 && (x !== 1 || z !== 0), 'Invalid grid cell');
    const variant = x + 3 * z;
    assert.deepEqual([spawn.args[0], spawn.args[2]], [pool, variant], 'Wrong pool or cell variant');
    const [actor] = slot.args;
    const index = (actor - pool - POOL_ACTORS) / ACTOR_SIZE;
    assert(Number.isInteger(index) && index >= 0 && index < 8, 'Grid contact is outside the pool');
    cells.push([variant, index]);
    if (response.args[1] === actor + RESOURCE_COLLIDER) contactCell = variant;
  }

  assert.equal(new Set(cells.map(([, slot]) => slot)).size, cells.length, 'A grid slot was reused during the pattern');
  const [player, , defender] = response.args;
  assert(player && defender === player + 0x230, 'Contact did not target the player body collider');
  assert(Number.isInteger(contactCell), 'The damage source was outside this grid pattern');
  return { pattern: pattern.tick, cells, response: response.tick, contactCell };
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/nidhoggr-duel.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.nidhoggrDuelGridV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, PLAYER_FIELDS, (g, tick) => {
    for (const [name, address] of [['pattern', PATTERN], ['cell', CELL], ['spawn', SPAWN], ['response', RESPONSE]]) {
      g.on(address, args => { port.push({ tick: tick(), name, args }); });
    }
    g.on(FIND_SLOT, args => { port.push({ tick: tick(), name: 'slot', args }); }, { exit: true });
  });
  const rom = playRom(replay, out, PLAYER_FIELDS, [
    ['pattern', PATTERN], ['cell', CELL], ['spawn', SPAWN],
    ['slot', 0x08046700], // r0 is the returned actor, immediately after FindInactiveActor.
    ['response', RESPONSE],
  ]);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const portHit = describeGrid(port, watch), romHit = describeGrid(rom.events, watch);
  compare([portHit], [romHit], 'Port and ROM grid outcome differs');
  assert.deepEqual(portHit, watch.event, 'Wrong grid contact outcome');
  assert.equal(samples[portHit.pattern][3], watch.depth, 'Wrong target depth at grid spawn');
  const health = watch.health.map(([tick]) => [tick, samples[tick][2]]);
  assert.deepEqual(health, watch.health, 'Wrong player HP sequence');
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify({ portHit, health }) + '\n');
  console.log(`${file}: matched Nidhoggr duel grid contact and player damage through poll ${watch.through}`);
}

await main();
