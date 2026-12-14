// Check the native weapon shop's buy and sell animations and inventory effects.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const SELECT = 0x0806158c; // Shop_BeginTradeSelection
const PURCHASE = 0x080607b0; // Shop_BeginEquipmentCatalogMove
const SALE = 0x08060660; // Shop_BeginEquipmentSpecialMove
const PAIR = 0x0805e484; // SceneInput_BeginPairTransition
const SET_ENTRY = 0x0822d83c; // Inventory_SetEquipmentEntry
const REMOVE_ENTRY = 0x0822d918; // Inventory_RemoveEquipmentEntry
const MOVES = [['purchase', PURCHASE], ['sale', SALE]];
const EVENTS = [['select', SELECT], ['set', SET_ENTRY], ['remove', REMOVE_ENTRY]];
const PAIR_RETURNS = [0x08060831, 0x080606e1]; // Returns from the purchase and sale animation calls.

function describeTrade(events, watch) {
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through);
  assert.deepEqual(active.map(event => event.name), ['select', 'purchase', 'pair', 'set', 'sale', 'pair', 'remove'],
    'Wrong weapon shop action sequence');
  const [select, purchase, purchasePair, set, sale, salePair, remove] = active;
  const [panel] = select.args;
  assert(panel && purchase.args[0] === panel && sale.args[0] === panel, 'Trade changed shop panels');
  for (const [move, pair] of [[purchase, purchasePair], [sale, salePair]]) {
    assert.equal(pair.args[0], panel + 0x1af0, 'Wrong panel animation');
    assert.equal(pair.tick, move.tick, 'Animation missed the shop transition');
  }
  const [slot] = set.args;
  assert.equal(slot, remove.args[0], 'Sale removed another slot');
  assert(set.tick > purchase.tick && remove.tick > sale.tick, 'Inventory changed before the animation');
  return { slot, purchase: purchase.tick, delivered: set.tick, sale: sale.tick, removed: remove.tick };
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/shop-equipment.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.shopEquipmentTradeV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');
  const { slot } = watch.event;
  assert(Number.isInteger(slot) && slot >= 0 && slot < 16, 'Invalid equipment inventory slot');
  const fields = [[0x7b0, 2], [0x1c0 + slot * 16, 4]];

  const port = [];
  const samples = await playPort(replay, wasm, fields, (g, tick) => {
    const record = (name, args) => { port.push({ tick: tick(), name, args }); };
    let moving = false;
    for (const [name, address] of MOVES) {
      g.on(address, args => { moving = true; record(name, args); });
      g.on(address, () => { moving = false; }, { exit: true });
    }
    for (const [name, address] of EVENTS) g.on(address, args => { record(name, args); });
    g.on(PAIR, args => { if (moving) record('pair', args); });
  });
  const rom = playRom(replay, out, fields, [...MOVES, ...EVENTS, ['pair', PAIR]]);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const romEvents = rom.events.filter(event => event.name !== 'pair' || PAIR_RETURNS.includes(event.args[14]));
  const portTrade = describeTrade(port, watch), romTrade = describeTrade(romEvents, watch);
  compare([portTrade], [romTrade], 'Port and ROM weapon shop outcome differs');
  assert.deepEqual(portTrade, watch.event, 'Wrong trade timing or inventory slot');
  const inventory = watch.inventory.map(([tick]) => {
    const [, , funds, entry] = samples[tick];
    return [tick, funds, entry & 0xff, entry >>> 16];
  });
  assert.deepEqual(inventory, watch.inventory, 'Wrong funds, equipment ID or condition');
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify({ portTrade, inventory }) + '\n');
  console.log(`${file}: matched weapon shop purchase and sale through poll ${watch.through}`);
}

await main();
