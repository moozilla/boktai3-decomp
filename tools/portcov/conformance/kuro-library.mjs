// Follow Kuro's queued commands through his displayed walk and the next dialogue.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const CREATE = 0x081d2a38; // Kuro_Create
const UPDATE = 0x081d29fc; // Kuro_OnFrameUpdate
const TRIGGER = 0x08020d54; // SceneMessages_SetPendingTrigger
const MODE = 0x081d18d8; // Kuro_DispatchMode
const MOVEMENT = 0x0802d9f8; // Actor_UpdateMovementAnimationAndEffects
const POSITION = 0x080426b0; // DisplayAnimation_SetPosition
const DRAWABLE = 0xd4;
const RECEIVER = 0x168;
const MESSAGE = 0x08030c84; // MessageWindow_SetMessageTable
const PAGES = new Map([
  [0x08dfbe9b, 3497], [0x08dfbed0, 3509], [0x08dfbf5c, 3511],
  [0x08dfbf91, 3515], [0x08dfc02a, 3517],
]);
const ROM_PROBES = [
  ['create', CREATE], ['update', UPDATE], ['page', MESSAGE],
  ['packet', 0x081d2662], // The dispatcher has loaded the command into r0, actor in r6.
  ['mode', 0x081d18de], // The dispatcher has loaded the mode into r2, actor in r1.
  ['position', 0x080426cc], // The drawable's packed position is in r1 and r2, before stores.
];
const MOVEMENT_RETURN = 0x0802daad; // Return to the drawable position caller.
const halfword = word => word << 16 >> 16;

function observePort(g, tick, events) {
  const record = (name, ...values) => { events.push([tick(), name, ...values]); };
  let actor, moving = false;
  g.on(CREATE, ([tag]) => { record('create', tag); });
  g.on(UPDATE, ([, owner]) => { actor = owner; });
  g.on(MESSAGE, ([text]) => { if (PAGES.has(text)) record('page', PAGES.get(text)); });
  g.on(TRIGGER, ([receiver, packet]) => { if (receiver === actor + RECEIVER) record('packet', g.u8(packet + 6)); });
  g.on(MODE, ([, owner]) => { if (owner === actor) record('mode', g.u8(actor + 4)); });
  g.on(MOVEMENT, ([, owner]) => { moving = owner === actor; });
  g.on(MOVEMENT, () => { moving = false; }, { exit: true });
  g.on(POSITION, ([draw, position]) => {
    if (moving && draw === actor + DRAWABLE) record('position', ...[0, 2, 4].map(offset => g.s16(position + offset)));
  });
}

function readRom(events) {
  const observations = [];
  let actor;
  for (const { tick, name, args } of events) {
    if (name === 'update') actor = args[1];
    else if (name === 'create') observations.push([tick, name, args[0]]);
    else if (name === 'packet' && args[6] === actor) observations.push([tick, name, args[0]]);
    else if (name === 'mode' && args[1] === actor) observations.push([tick, name, args[2]]);
    else if (name === 'page' && PAGES.has(args[0])) observations.push([tick, name, PAGES.get(args[0])]);
    else if (name === 'position' && args[14] === MOVEMENT_RETURN && args[5] === actor) {
      observations.push([tick, name, halfword(args[1]), args[1] >> 16, halfword(args[2])]);
    }
  }
  return observations;
}

function outcome(events) {
  const modes = [], positions = [];
  const commandsAndPages = [];
  for (const event of events) {
    const [tick, name, value] = event;
    if (name === 'position') positions.push([tick, ...event.slice(2)]);
    else if (name === 'mode') {
      if (value !== modes.at(-1)?.[1]) modes.push([tick, value]);
    } else commandsAndPages.push(event);
  }
  assert(positions.length, 'Kuro never updated his drawable');
  const first = positions[0], last = positions.at(-1);
  const arrival = positions.find(row => row[3] === last[3]);
  assert(first[3] < last[3] && positions.every(row => row[1] === first[1]), 'Kuro did not walk south');
  return { commandsAndPages, modes, positions: [first, arrival, last] };
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/kuro-library.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.kuroLibraryV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, [], (g, tick) => observePort(g, tick, port));
  const rom = playRom(replay, out, [], ROM_PROBES);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const window = row => row[0] >= watch.from && row[0] < watch.through;
  const observed = port.filter(window);
  compare(observed, readRom(rom.events).filter(window), 'Port and ROM Kuro movement or events differ');
  const result = outcome(observed);
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify(result) + '\n');
  assert.deepEqual(result, watch.outcome, 'Wrong Kuro packet, movement or dialogue outcome');
  console.log(`${file}: matched Kuro's commands, displayed walk and dialogue through poll ${watch.through}`);
}

await main();
