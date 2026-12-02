// Check when ordinary sword contacts start dealing damage to Ratatosk.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const DEFEAT_CHECK = 0x081f79f8; // Ratatosk_ProcessDefeatState
const HEALTH_LOADED = DEFEAT_CHECK + 0x0a; // r0 = signed health, r3 = owner
const CONTACT = 0x081f9bec; // Ratatosk_OnDamageCollision
const HEALTH = 0x94;
const HURT_COLLIDER = 0x188;

function append(events, watch, tick, identity, data) {
  if (tick >= watch.from && tick < watch.through) events.push({ identity, tick, ...data });
}

function contact(events, watch, tick, defender, owner) {
  if (tick < watch.from || tick >= watch.through) return;
  assert.equal(defender, owner + HURT_COLLIDER, 'Contact used a different defender');
  append(events, watch, tick, owner, { contact: true });
}

function oneActor(events) {
  const identity = events.find(event => 'health' in event)?.identity;
  assert(identity, 'Ratatosk health was never observed');
  return events.map(event => {
    assert.equal(event.identity, identity, 'Ambiguous Ratatosk identity');
    const { identity: address, ...observation } = event;
    return observation;
  });
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/ratatosk-damage.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.ratatoskDamageV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, [], (g, tick) => {
    g.on(DEFEAT_CHECK, ([boss]) => {
      append(port, watch, tick(), boss, { health: g.s16(boss + HEALTH) });
    });
    g.on(CONTACT, ([, defender, owner]) => { contact(port, watch, tick(), defender, owner); });
  });

  const rom = playRom(replay, out, [], [['health', HEALTH_LOADED], ['contact', CONTACT]]);
  const events = [];
  for (const { tick, name, args: [r0, r1, r2, r3] } of rom.events) {
    if (name === 'health') append(events, watch, tick, r3, { health: r0 | 0 });
    else contact(events, watch, tick, r1, r2);
  }

  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const portActor = oneActor(port), romActor = oneActor(events);
  fs.writeFileSync(path.join(out, 'events.json'), JSON.stringify({ port: portActor, rom: romActor }) + '\n');
  compare(portActor, romActor, 'Port and ROM Ratatosk outcome differs');

  const ticks = portActor.filter(event => event.contact).map(event => event.tick);
  const starts = ticks.filter((tick, i) => i === 0 || tick > ticks[i - 1] + 1);
  assert.deepEqual(starts, watch.contactStarts, 'Wrong contact clusters');
  const hp = portActor.filter(event => 'health' in event);
  assert.deepEqual(hp.filter((event, i) => i === 0 || event.health !== hp[i - 1].health)
    .map(({ tick, health }) => [tick, health]), watch.healthChanges, 'Wrong Ratatosk health sequence');
  assert.equal(hp.at(-1).tick, watch.through - 1, 'Missing Ratatosk observation before the closing poll');
  console.log(`${file}: matched ${ticks.length} Ratatosk contacts and the HP change through poll ${watch.through}`);
}

await main();
