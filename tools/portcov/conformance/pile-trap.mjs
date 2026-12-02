// Follow the selected Pile Trap from placement into active Solar Pile and recovery.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const PLACEMENT = 0x0814499c; // PileTrap_UpdatePlacementAction
const RESOURCE = 0x0813f8b4; // Player_CanSpendSharedResource
const PLACE = 0x08162be4; // PileTrap_TryPlace
const USE = 0x08144aac; // PileTrap_UpdateSolarPileRecovery
const ACTIVATE = 0x08162d58; // PileTrap_TryActivate
const RECOVER = 0x08162dac; // PileTrap_BeginRecovery
const MARKER = 0x081627a4; // PileTrap_Update
const FIELDS = [[0x457, 2, 0x02000580], [0x77c, 4]]; // Player motion/phase and remaining Solar Pile duration.
const CALLS = [
  ['placement', PLACEMENT], ['resource', RESOURCE], ['place', PLACE],
  ['use', USE], ['activate', ACTIVATE], ['recover', RECOVER],
];
const RESULTS = [
  ['resourceResult', RESOURCE, 0x081449cc], // r0 after the placement action's resource check.
  ['placeResult', PLACE, 0x08162d54], // r0 at the final Thumb return.
  ['activateResult', ACTIVATE, 0x08162da8],
];

function describeTrap(events, watch) {
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through);
  const first = name => {
    const event = active.find(entry => entry.name === name);
    assert(event, `Missing Pile Trap event ${name}`);
    return event;
  };
  const placement = first('placement'), use = first('use'), resource = first('resource');
  const [player] = placement.args;
  assert(player && use.args[0] === player && resource.args[0] === player, 'Pile Trap actions changed players');
  assert.deepEqual([resource.tick, resource.args[1]], [placement.tick, 3], 'Wrong placement resource check');
  const place = first('place'), recover = first('recover');
  const [marker, source] = place.args;
  assert(marker && source === player + 0x30, 'Wrong marker or placement position');
  assert.equal(recover.args[0], marker, 'Recovery used a different trap');
  const activations = active.filter(event => event.name === 'activate');
  assert(activations.length && activations.every(event => event.args[0] === marker),
    'Solar Pile activated a different trap');
  assert.equal(activations[0].tick, use.tick, 'Solar Pile activation missed the action poll');
  const updates = active.filter(event => event.name === 'marker' && event.args[0] === marker);
  assert(updates.length === watch.through - watch.from &&
    updates.every((event, i) => event.tick === watch.from + i), 'Missing or repeated marker update');
  const states = updates.filter((event, i) => i === 0 || event.args[1] !== updates[i - 1].args[1]);
  return {
    placement: placement.tick, placed: place.tick, used: use.tick, recovered: recover.tick,
    results: RESULTS.map(([name]) => first(name).args[0]),
    states: states.map(event => [event.tick, event.args[1]]),
  };
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/pile-trap.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.pileTrapActivationV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, FIELDS, (g, tick) => {
    const record = (name, args) => { port.push({ tick: tick(), name, args }); };
    for (const [name, address] of CALLS) g.on(address, args => { record(name, args); });
    for (const [name, address] of RESULTS) g.on(address, args => { record(name, args); }, { exit: true });
    g.on(MARKER, ([marker]) => { record('marker', [marker, g.u32(marker + 0xb8)]); });
  });
  const rom = playRom(replay, out, FIELDS, [
    ...CALLS, ...RESULTS.map(([name, , address]) => [name, address]),
    ['marker', 0x08162812], // Marker owner in r4 and its selected collider state in r5.
  ]);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const romEvents = rom.events.map(event => event.name === 'marker'
    ? { ...event, args: event.args.slice(4, 6) } : event);
  const portTrap = describeTrap(port, watch), romTrap = describeTrap(romEvents, watch);
  compare([portTrap], [romTrap], 'Port and ROM Pile Trap outcome differs');
  assert.deepEqual(portTrap, watch.event, 'Wrong trap timing, result or state');
  const duration = watch.duration.map(([tick]) => [tick, samples[tick][3]]);
  assert.deepEqual(duration, watch.duration, 'Wrong Solar Pile duration');
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify({ portTrap, duration }) + '\n');
  console.log(`${file}: matched Pile Trap placement and activation through poll ${watch.through}`);
}

await main();
