// Compare Earth Armor's attack entries and Django's life during a native approach.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const PROBES = [
  ['init', 0x0818c0bc], // Armor_InitFromScript
  ['action6', 0x081854dc], // Armor_BehaviorFaceAndSwing
  ['action9', 0x08185560], // Armor_BehaviorFaceAndSlam
];
const PLAYER_LIFE = [[0x424, 2, 0x02000580]];

function actions(events, closing) {
  const active = events.filter(event => event.tick < closing);
  const inits = active.filter(event => event.name === 'init');
  assert.equal(inits.length, 1, 'Expected one initialized Armor');
  const armor = inits[0].args[0];
  assert(armor, 'Missing Armor owner');
  const observed = [];
  for (const { name, tick, args: [owner] } of active) {
    assert.equal(owner, armor, 'Attack event came from a different Armor');
    observed.push({ tick, name });
  }
  return observed;
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/armor-approach.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.armorApproachV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, PLAYER_LIFE, (g, tick) => {
    for (const [name, address] of PROBES)
      g.on(address, args => { port.push({ tick: tick(), name, args }); });
  });
  const rom = playRom(replay, out, PLAYER_LIFE, PROBES);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);

  const portActions = actions(port, watch.through);
  const romActions = actions(rom.events, watch.through);
  compare(portActions, romActions, 'Port and ROM Armor events differ');
  const first = PROBES.map(([name]) => [name, portActions.find(event => event.name === name)?.tick]);
  assert.deepEqual(first, watch.firstEvents, 'Wrong Armor attack sequence');

  const life = samples.flatMap((sample, tick) =>
    tick >= watch.from && (tick === watch.from || sample[2] !== samples[tick - 1][2]) ? [[tick, sample[2]]] : []);
  assert.deepEqual(life, watch.lifeChanges, 'Wrong player life sequence');
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify({ first, life }) + '\n');
  console.log(`${file}: matched Armor attack entries and player life through poll ${watch.through}`);
}

await main();
