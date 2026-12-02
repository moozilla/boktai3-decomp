// Verify that the warehouse keeps an equipped sword and deposits an unassigned one.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const SELECTION = 0x081bf04c; // Storage_UpdateSwapSelection
const CHECK = 0x081bda44; // MenuPanel_IsEntryAvailable
const TRANSITION = 0x081bde94; // Storage_BeginSwapTransition
const SWAP = 0x0822d94c; // Inventory_SwapEquipmentEntries
const CHECK_RESULTS = [0x081bf116, 0x081bf122]; // r0 after the two availability checks.
const CHECK_RETURNS = CHECK_RESULTS.map(address => address | 1);
const FIELDS = [[0x1c0, 4], [0x1d0, 4], [0x2c0, 4], [0x68, 2]]; // Sword slots 0, 1, 16 and first assignment.

function describeSwap(events, watch) {
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through);
  const checks = active.filter(event => event.name === 'check');
  const results = active.filter(event => event.name === 'result');
  const transitions = active.filter(event => event.name === 'transition');
  const swaps = active.filter(event => event.name === 'swap');
  const panel = checks[0]?.args[0];
  assert(panel && checks.every(event => event.args[0] === panel), 'Availability checked different panels');
  assert.equal(results.length, checks.length, 'Missing availability result');
  assert(transitions.length === 1 && transitions[0].args[0] === panel, 'Expected one transition on that panel');
  assert.equal(swaps.length, 1, 'Expected exactly one equipment swap');
  const gate = checks.map((event, index) => {
    const result = results[index];
    assert.equal(result.tick, event.tick, 'Availability result missed the checked input');
    return [event.tick, event.args[1], result.args[0]];
  });
  return { gate, transition: transitions[0].tick, swap: [swaps[0].tick, ...swaps[0].args.slice(0, 2)] };
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/storage-equipment.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.storageEquipmentV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, FIELDS, (g, tick) => {
    const record = (name, args) => { port.push({ tick: tick(), name, args }); };
    let selecting = false;
    g.on(SELECTION, () => { selecting = true; });
    g.on(SELECTION, () => { selecting = false; }, { exit: true });
    g.on(CHECK, args => { if (selecting) record('check', args); });
    g.on(CHECK, args => { if (selecting) record('result', args); }, { exit: true });
    g.on(TRANSITION, args => { record('transition', args); });
    g.on(SWAP, args => { record('swap', args); });
  });
  const rom = playRom(replay, out, FIELDS, [
    ['check', CHECK], ['transition', TRANSITION], ['swap', SWAP],
    ...CHECK_RESULTS.map(address => ['result', address]),
  ]);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const romEvents = rom.events.filter(event => event.name !== 'check' || CHECK_RETURNS.includes(event.args[14]));
  const portSwap = describeSwap(port, watch), romSwap = describeSwap(romEvents, watch);
  compare([portSwap], [romSwap], 'Port and ROM warehouse outcome differs');
  assert.deepEqual(portSwap, watch.event, 'Wrong warehouse guard or accepted swap');
  const inventory = watch.inventory.map(([tick]) => {
    const [, , carried, equipped, stored, assignment] = samples[tick];
    return [tick, ...[carried, equipped, stored].map(entry => [entry & 0xff, entry >>> 16]), assignment];
  });
  assert.deepEqual(inventory, watch.inventory, 'Wrong equipment ID, condition or assignment');
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify({ portSwap, inventory }) + '\n');
  console.log(`${file}: matched warehouse equipped-slot guard and deposit through poll ${watch.through}`);
}

await main();
