// Match the blast, wall cleanup, and the door that opens after Trinity's scene.
import assert from 'node:assert/strict';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const PLAYER = 0x02000580;
const STORY = 0x02000708;
const FIELDS = [[0x30, 2, PLAYER], [0x32, 2, PLAYER], [0x34, 2, PLAYER], [0x424, 2, PLAYER], [0x3c, 2, STORY]];
const PROBES = [
  ['create', 0x080519f8], // QuestBarrier_CreateFromScript
  ['contact', 0x080515c0], // QuestBarrier_RequestBreakOnContact
  ['particles', 0x080515dc], // QuestBarrier_EmitBreakParticles
  ['destroy', 0x0805173c], // QuestBarrier_Destroy
];

function timeline(events, from) {
  const active = events.filter(event => event.tick >= from);
  const hit = active.find(event => event.name === 'contact');
  const [source, collider, wall] = hit?.args ?? [];
  assert(source && collider && wall, 'The blast never contacted the quest barrier');
  return active.map(({ tick, name, args }) => {
    if (name === 'create') return [tick, name, args[0]];
    if (name === 'contact') {
      assert.deepEqual(args.slice(0, 3), [source, collider, wall], 'The blast switched source or wall');
    } else {
      assert.equal(args[0], wall, 'The wall emitted particles or was destroyed on a different task');
    }
    return [tick, name];
  });
}

const [file, out, wasm] = process.argv.slice(2);
assert(file && out, 'Usage: node tools/portcov/conformance/trinity-wall.mjs RECIPE OUT [WASM]');
const replay = loadMovie(file);
const watch = replay.movie.trinityWallV1;
assert(watch && Number.isInteger(watch.from) && watch.from >= 0 && watch.from < replay.keys.length - 1,
  'Invalid wall observation interval');

const portEvents = [];
const port = await playPort(replay, wasm, FIELDS, (g, tick) => {
  for (const [name, address] of PROBES) {
    g.on(address, args => portEvents.push({ tick: tick(), name, args }));
  }
});
const rom = playRom(replay, out, FIELDS, PROBES);
const observed = timeline(portEvents, watch.from);
compare(observed, timeline(rom.events, watch.from), 'Port and ROM wall lifecycle differs');
compare(observed, watch.lifecycle, 'Quest barrier lifecycle differs');
verifySamples(port, rom.samples, replay.keys, watch.arrival[1]);
const story = (tick) => [tick, port[tick][1], port[tick][6]];
const { before, opened, arrival } = watch;
assert.deepEqual(story(before[0]), before, 'Wrong story before the blast');
assert.deepEqual(story(opened[0] - 1), [opened[0] - 1, before[1], before[2]], 'The wall scene advanced story too early');
assert.deepEqual(story(opened[0]), opened, 'The wall scene failed to advance the story');
assert.deepEqual(story(arrival[0] - 1), [arrival[0] - 1, opened[1], opened[2]], 'The exit opened too early');
assert.deepEqual(story(arrival[0]), arrival, 'Django missed the newly opened exit');
console.log(`${file}: matched the barrier blast, cutscene and exit through poll ${replay.keys.length - 1}`);
