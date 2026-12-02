// Check the native Monster Book's Centipede chain and Nidhoggr wobble displays.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const CHAIN = 0x081d3c90; // Update the articulated positions.
const WOBBLE = 0x081d39e0; // PaletteTransition_UpdateWobble
const EVENTS = [
  ['entry', 0x081d4de4], // BestiaryDisplay_SetEntry
  ['show', 0x081d4dfc], // BestiaryDisplay_Show
  ['hide', 0x081d4df4], // BestiaryDisplay_Hide
  ['chainInit', 0x081d3b58], // PaletteTransition_InitializeChainDisplays
  ['wobbleInit', 0x081d46b4], // PaletteTransition_InitDisplays
];
const POSITION_POINTER = 0xb4, ANIMATION_SIZE = 0x94;

function describeDisplay(events, watch) {
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through);
  const owner = active[0]?.args[0];
  assert(owner && active.every(event => event.args[0] === owner), 'Motion combined different display tasks');
  const lifecycle = active.filter(event => event.name !== 'chain' && event.name !== 'wobble')
    .map(({ name, tick, args }) => name === 'entry' ? [tick, name, args[1]] : [tick, name]);
  assert.deepEqual(lifecycle, watch.lifecycle, 'Wrong Monster Book selection or display lifecycle');

  const tracks = {};
  for (const [name, length] of [['chain', 5], ['wobble', 2]]) {
    const frames = new Map();
    for (const { tick, args: [, index, value] } of active.filter(event => event.name === name)) {
      if (!frames.has(tick)) frames.set(tick, []);
      const coordinates = frames.get(tick);
      assert.equal(index, coordinates.length, 'Display sprite order differs');
      coordinates.push(value);
    }
    const track = [...frames];
    assert(track.length && track.every(([tick, coordinates], i) =>
      tick === track[0][0] + i && coordinates.length === length), 'Incomplete display animation');
    const [first, last] = watch.spans[name];
    assert.deepEqual([track[0][0], track.at(-1)[0]], [first, last], 'Wrong display span');
    assert.deepEqual(watch.poses[name].map(([tick]) => [tick, frames.get(tick)]), watch.poses[name],
      'Wrong sprite motion');
    tracks[name] = track;
  }
  return tracks;
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/bestiary-motion.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.bestiaryMotionV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, [], (g, tick) => {
    const record = (name, args) => { port.push({ tick: tick(), name, args }); };
    for (const [name, address] of EVENTS) g.on(address, args => { record(name, args); });
    for (const [name, address, parts, axis] of [
      ['chain', CHAIN, [0, 1, 2, 3, 4], 0], ['wobble', WOBBLE, [1, 0], 2],
    ]) {
      let owner;
      g.on(address, ([actor]) => { owner = actor; });
      g.on(address, () => {
        for (const [index, part] of parts.entries()) {
          const position = g.u32(owner + POSITION_POINTER + part * ANIMATION_SIZE);
          assert(position, 'Expected an allocated display position');
          record(name, [owner, index, g.s16(position + axis)]);
        }
      }, { exit: true });
    }
  });
  const rom = playRom(replay, out, [], [
    ...EVENTS,
    ['chain', 0x081d3d44], // Store chain X from r0, owner r6, part index r12.
    ['wobble1', 0x081d3a7a], ['wobble0', 0x081d3a86], // Store each Y from r0, owner r5.
  ]);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const signedHalfword = word => word << 16 >> 16;
  const romEvents = rom.events.filter(event => event.name !== 'chain' || event.args[12] < 5).map(event => {
    const { name, args } = event;
    if (name === 'chain') return { ...event, args: [args[6], args[12], signedHalfword(args[0])] };
    if (name === 'wobble0' || name === 'wobble1')
      return { ...event, name: 'wobble', args: [args[5], name === 'wobble1' ? 0 : 1, signedHalfword(args[0])] };
    return event;
  });
  const portDisplay = describeDisplay(port, watch), romDisplay = describeDisplay(romEvents, watch);
  for (const name of ['chain', 'wobble']) compare(portDisplay[name], romDisplay[name], `Port and ROM ${name} differs`);
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify(portDisplay) + '\n');
  console.log(`${file}: matched Centipede and Nidhoggr displays through poll ${watch.through}`);
}

await main();
