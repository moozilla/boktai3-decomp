// Follow the native Dark Generator start prompt, running display and debt payoff.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from '../../movie.mjs';

const PLAYER = 0x02000580; // gPlayers[0]
const PANEL = 0x02000260; // gSegmentDisplay
const FIELDS = [
  [0x50c, 4], // GameState.menuRewardBalance, the outstanding debt.
  [0x30, 2, PLAYER], // Player.position.x
  [0x522, 2, PLAYER], // Player.displaySegmentCount
  [0x590, 2, PANEL], // ControlPanel.multiplier
  [0x588, 2, PANEL], // ControlPanel.sustainedInput
  [0x59c, 4, PANEL], // ControlPanel.total
  [0x28c, 2, PANEL], // ControlPanel.markers[1].frame, the multiplier digit.
  [0x27c, 4, PANEL], // ControlPanel.markers[1].flags
  [0x100, 4, PANEL], // ControlPanel.segments[0].flags
];
const DATE = ['date', 0x08228c40]; // SunClock_SetDateTime
const PROBES = [
  DATE,
  ['begin', 0x081c1e00], // DarkGenerator_BeginInteraction
  ['ready', 0x081c1d5c], // DarkGenerator_OnStartPromptComplete
  ['reset', 0x081c1820], // DarkGenerator_ResetPlayerForInteractionPrompt
  ['show', 0x081c1d2c], // DarkGenerator_ShowInteractionDisplay
  ['multiplier', 0x081c1b20], // DarkGenerator_ApplyMultiplierMode
  ['idle', 0x081c1f20], // DarkGenerator_BeginIdle
  ['end', 0x081c1d88], // DarkGenerator_CallEndScript
];

function eventsFor(events, watch) {
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through && event.name !== DATE[0]);
  const owner = active.find(event => event.name === 'ready')?.args[0];
  assert(owner, 'The Dark Generator start prompt never completed');
  for (const { name, args } of active) {
    if (name !== 'begin') assert.equal(args[0], owner, `The ${name} callback used a different panel`);
    if (name === 'idle') assert.equal(args[1], 0, 'Dark Generator ended because of the time limit');
  }
  return active.map(({ tick, name }) => [tick, name]);
}

function stateChanges(samples, watch) {
  const multipliers = [];
  for (let tick = watch.from; tick <= watch.through; tick++) {
    const [, , debt, x, segments, multiplier, sustained, total, frame, markerFlags] = samples[tick];
    if (tick === watch.from || multiplier !== samples[tick - 1][5]) {
      if (multiplier > 1) assert.equal(markerFlags & 1, 0, `Hidden multiplier at poll ${tick}`);
      multipliers.push([tick, multiplier, frame, debt, x, segments, sustained, total]);
    }
  }
  const gauge = watch.gauge.map(tick => [tick, samples[tick][10] & 1]);
  const closing = samples[watch.through];
  return { multipliers, gauge, closing: [closing[2], closing[7]] };
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node observer.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.darkGeneratorPayoffV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, FIELDS, (g, tick) => {
    for (const [name, address] of PROBES) g.on(address, args => { port.push({ tick: tick(), name, args }); });
  });
  const rom = playRom(replay, out, FIELDS, PROBES);
  verifySamples(samples.map(row => row.slice(0, 2)), rom.samples.map(row => row.slice(0, 2)), replay.keys, watch.scene);
  const dates = events => events.filter(event => event.name === DATE[0] && event.tick >= 0)
    .map(({ tick, args }) => [tick, ...args.slice(0, 4)]);
  compare(dates(port), dates(rom.events), 'Port and ROM clock synchronization differs');
  compare(samples.slice(watch.from), rom.samples.slice(watch.from), 'Port and ROM Dark Generator state differs');
  const events = eventsFor(port, watch);
  compare(events, eventsFor(rom.events, watch), 'Port and ROM Dark Generator events differ');
  const state = stateChanges(samples, watch);
  const outcome = { events, ...state };
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify(outcome) + '\n');
  assert.deepEqual(outcome, watch.outcome, 'Wrong Dark Generator cadence or payoff');
  console.log(`${file}: matched Dark Generator cadence, gauge and debt payoff through poll ${watch.through}`);
}

await main();
