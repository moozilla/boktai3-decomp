// Watch an ordinary loan, five purchases and the date menu's automatic collection.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const FIELDS = [
  [0x50c, 4], // GameState.menuRewardBalance
  [0x2c, 2], // GameState current energy
  [0x7b0, 2], // Solar Bank balance
  [0x77c, 4], // Second balance drawn on during collection
  [0x98, 2, 0x02000708], // Game variables, loan status in the high byte
];
const PROBES = [
  ['adjustment', 0x081bc820], // DarkLoan_BeginAdjustment
  ['dateMenu', 0x081df0ac], // DateMenu_Create
  ['date', 0x08228c40], // SunClock_SetDateTime
  ['write', 0x08248d20], // Rtc_WriteDateTime
];

function timeline(events, watch) {
  return events.filter(event => event.tick >= watch.from && event.tick < watch.through)
    .map(({ tick, name, args }) => name === 'date' ? [tick, name, ...args.slice(0, 4)] : [tick, name]);
}

function balances(samples, watch) {
  return watch.balances.map(([tick]) => {
    const [, scene, debt, energy, bank, reserve, loan] = samples[tick];
    return [tick, scene, debt, energy, bank, reserve, (loan >>> 8) & 255];
  });
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/dark-loan.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.darkLoanCollectionV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');
  assert(watch.balances.every(([tick]) => Number.isInteger(tick) && tick >= watch.from && tick <= watch.through),
    'Balance sample outside the observation window');

  const port = [];
  const samples = await playPort(replay, wasm, FIELDS, (g, tick) => {
    for (const [name, address] of PROBES) g.on(address, args => { port.push({ tick: tick(), name, args }); });
  });
  const rom = playRom(replay, out, FIELDS, PROBES);
  verifySamples(samples.map(row => row.slice(0, 2)), rom.samples.map(row => row.slice(0, 2)), replay.keys, watch.scene);
  const events = timeline(port, watch);
  compare(events, timeline(rom.events, watch), 'Port and ROM loan or clock event differs');
  compare(samples.slice(watch.from), rom.samples.slice(watch.from), 'Port and ROM loan state differs');
  const state = balances(samples, watch);
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify({ events, balances: state }) + '\n');
  assert.deepEqual(events, watch.events, 'Wrong loan or clock sequence');
  assert.deepEqual(state, watch.balances, 'Wrong loan collection outcome');
  console.log(`${file}: matched the loan, clock update and collection through poll ${watch.through}`);
}

await main();
