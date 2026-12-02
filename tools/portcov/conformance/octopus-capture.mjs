// Link a native Octopus's capture, hold and throw to Django's displacement and damage.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const INIT = 0x080ec3f8; // Octopus_Init
const REQUEST = 0x08159978; // Player_BeginPositionRequest
const PLAYER = 0x02000580;
const FIELDS = [[0x424, 2, PLAYER], [0x30, 2, PLAYER], [0x32, 2, PLAYER], [0x34, 2, PLAYER], [0x456, 2, PLAYER]];
const PHASES = [
  ['attack', 0x080e9c20], // Octopus_UpdateCaptureAttack
  ['hold', 0x080ea064], // Octopus_UpdateHold
  ['throw', 0x080ea410], // Octopus_ThrowCapturedTarget
  ['release', 0x080ea65c], // Octopus_ReleaseCapturedTarget
];
const RETURN_PHASES = new Map([
  [0x080e9e25, 'attack'],
  [0x080ea3ad, 'hold'], [0x080ea3cf, 'hold'],
  [0x080ea595, 'throw'], [0x080ea639, 'throw'],
  [0x080ea805, 'release'],
]);

function phaseTimeline(events, watch) {
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through);
  const octopus = active.find(event => event.name === 'attack')?.owner;
  assert(octopus, 'The Octopus never attacked');
  assert(events.some(event => event.name === 'init' && event.owner === octopus), 'The attacking Octopus was never initialized');
  const player = active.find(event => event.name === 'request')?.owner;
  assert(player, 'No player position request during capture');
  return active.map(({ tick, name, owner, phase, animation }) => {
    if (name === 'request') {
      assert.equal(owner, player, 'Capture requests used different players');
      return [tick, name, phase, animation];
    }
    assert.equal(owner, octopus, 'Capture phases used different Octopuses');
    return [tick, name];
  });
}

function summarize(timeline, samples, watch) {
  const phases = PHASES.map(([name]) => {
    const rows = timeline.filter(row => row[1] === name);
    assert(rows.length, `Missing Octopus ${name}`);
    return [name, rows[0][0], rows.at(-1)[0], rows.length];
  });
  const requests = PHASES.map(([name]) => {
    const rows = timeline.filter(row => row[1] === 'request' && row[2] === name);
    assert(rows.length, `Missing player position request during ${name}`);
    return [name, rows[0][0], rows.at(-1)[0], rows.length];
  });
  const position = watch.positions.map(tick => {
    const [, , , x, y, z, modeWord] = samples[tick];
    return [tick, x, y, z, (modeWord >>> 8) & 255];
  });
  const life = samples.flatMap((sample, tick) =>
    tick >= watch.from && (tick === watch.from || sample[2] !== samples[tick - 1][2]) ? [[tick, sample[2]]] : []);
  return { phases, requests, position, life };
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/octopus-capture.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.octopusCaptureV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, FIELDS, (g, tick) => {
    let phase;
    g.on(INIT, ([owner]) => { port.push({ tick: tick(), name: 'init', owner }); });
    for (const [name, address] of PHASES) {
      g.on(address, ([owner]) => { phase = name; port.push({ tick: tick(), name, owner }); });
      g.on(address, () => { phase = undefined; }, { exit: true });
    }
    g.on(REQUEST, ([owner, , , animation]) => {
      if (!phase) return;
      assert.equal(owner, g.u32(PLAYER), 'Octopus position request targeted a different player');
      port.push({ tick: tick(), name: 'request', owner, phase, animation });
    });
  });
  const rom = playRom(replay, out, FIELDS, [['init', INIT], ...PHASES, ['request', REQUEST]]);
  verifySamples(samples.map(row => row.slice(0, 2)), rom.samples.map(row => row.slice(0, 2)), replay.keys, watch.scene);
  compare(samples.slice(watch.from), rom.samples.slice(watch.from), 'Port and ROM captured player state differs');
  const events = rom.events.flatMap(({ tick, name, args }) => {
    const owner = args[0];
    if (name !== 'request') return [{ tick, name, owner }];
    const phase = RETURN_PHASES.get(args[14]);
    return phase ? [{ tick, name, owner, phase, animation: args[3] }] : [];
  });
  const timeline = phaseTimeline(port, watch);
  compare(timeline, phaseTimeline(events, watch), 'Port and ROM Octopus capture events differ');
  const outcome = summarize(timeline, samples, watch);
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify(outcome) + '\n');
  assert.deepEqual(outcome, watch.outcome, 'Wrong Octopus capture, throw or damage sequence');
  console.log(`${file}: matched the Octopus capture, throw and Django's damage through poll ${watch.through}`);
}

await main();
