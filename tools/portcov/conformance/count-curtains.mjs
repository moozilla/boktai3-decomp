// Match the four curtain lifecycles and the Count arena's palette changes.
import assert from 'node:assert/strict';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const PLAYER = 0x02000580;
const COUNT = 0x020000b8; // SceneActors_GetBySlot(0)
const FIELDS = [[0x30, 2, PLAYER], [0x32, 2, PLAYER], [0x34, 2, PLAYER], [0x424, 2, PLAYER],
  [0x384, 2, COUNT], [0x94, 2, COUNT]];
const PROBES = [
  ['init', 0x08012d8c], // BreakableBarrier_Initialize
  ['hit', 0x08012d78], // BreakableBarrier_OnColliderHit
  ['state', 0x08012d08], // BreakableBarrier_SetState
  ['break', 0x0801310c], // BreakableBarrier_UpdateBroken
  ['decrement', 0x08028ddc], // Count_DecrementBarrierCount
  ['slide', 0x08003588], // Palette_StartSlide
  ['replace', 0x080034a8], // Palette_ReplaceResource
];

function timeline(events, watch) {
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through);
  const initializers = active.filter(event => event.name === 'init');
  assert.deepEqual(initializers.map(event => event.args[2]), [0, 1, 2, 3], 'Wrong curtain slots');
  const manager = initializers[0].args[0];
  const slots = new Map(initializers.map(({ args }) => {
    assert.equal(args[0], manager, 'Curtains were initialized by different managers');
    return [args[1], args[2]];
  }));
  assert.equal(slots.size, 4, 'Curtain addresses are aliased');
  const owners = { hit: 2, state: 0, break: 1 };
  return active.map(({ tick, name, args }) => {
    if (name === 'init') return [tick, name, args[2]];
    if (name === 'slide') return [tick, name, ...args.slice(0, 3)];
    if (name === 'replace') return [tick, name, ...args.slice(0, 4)];
    if (name === 'decrement') return [tick, name];
    if (name === 'break') assert.equal(args[0], manager, 'Breaking curtain changed managers');
    const slot = slots.get(args[owners[name]]);
    assert(slot !== undefined, `Uninitialized curtain ${name}`);
    return name === 'state' ? [tick, name, slot, args[1]] : [tick, name, slot];
  });
}

const [file, out, wasm] = process.argv.slice(2);
assert(file && out, 'Usage: node tools/portcov/conformance/count-curtains.mjs RECIPE OUT [WASM]');
const replay = loadMovie(file);
const watch = replay.movie.countCurtainsV1;
assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
  watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid curtain closing poll');
const events = [];
const port = await playPort(replay, wasm, FIELDS, (g, tick) => {
  for (const [name, address] of PROBES) g.on(address, args => events.push({ tick: tick(), name, args }));
});
const rom = playRom(replay, out, FIELDS, PROBES);
const sample = row => row[1] === watch.scene ? row : row.slice(0, 6);
verifySamples(port.map(sample), rom.samples.map(sample), replay.keys, watch.scene);
const observed = timeline(events, watch);
compare(observed, timeline(rom.events, watch), 'Port and ROM curtain sequence differs');
const changes = observed.filter(row => row[1] === 'state' && row[3] === 2).map(([tick, , slot]) => {
  const breaking = observed.filter(row => row[1] === 'break' && row[2] === slot);
  const hidden = observed.find(row => row[1] === 'state' && row[2] === slot && row[3] === 0);
  return [slot, tick, breaking.length, hidden?.[0]];
});
const guard = port.flatMap((row, tick) => {
  if (tick < watch.from + 1) return [];
  const remaining = row[6] & 255;
  return tick === watch.from + 1 || remaining !== (port[tick - 1][6] & 255) ? [[tick, remaining]] : [];
});
const fades = observed.filter(row => row[1] === 'slide' || row[1] === 'replace');
assert.deepEqual({ changes, guard, fades }, watch.outcome, 'Wrong curtain order, guard count or palette sequence');
console.log(`${file}: matched all four curtain breaks and the palette replacement through poll ${watch.through}`);
