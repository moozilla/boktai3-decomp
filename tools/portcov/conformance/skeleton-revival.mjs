// Follow one Skeleton through its temporary defeat, hidden timeout and revival.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const DEFEAT = 0x080bd1f0; // Skeleton_UpdateDefeat
const HIDDEN = 0x080bb7bc; // SceneActorReaction_TickHiddenTimeout
const RESTORE = 0x080bb924; // Actor_RestoreSnapshot
const RESET = 0x080772c0; // SceneActorPlacement_ResetActorState
const ANIMATION = 0x08076034; // SceneActorAnimation_SelectDirectionalEntry
const ANIMATION_RETURNS = [0x080bd235, 0x080bb823, 0x080bb969];
const POSES = new Map([[DEFEAT, 10], [HIDDEN, 17], [RESTORE, 13]]);
const RESET_RETURN = 0x080bb88b; // Thumb return to the hidden timeout handler.
const HEALTH_OFFSET = 0x9c; // RoomActor.health
const PLAYER_FIELDS = [[0x424, 2, 0x02000580]];

function describeRevival(events, watch) {
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through);
  const hidden = active.filter(event => event.name === 'hidden');
  const outcomes = active.filter(event => event.name !== 'hidden');
  assert.deepEqual(outcomes.map(event => event.name), ['pose', 'hold', 'pose', 'reset', 'pose', 'full'],
    'Wrong skeleton revival sequence');
  const owner = outcomes[0].actor;
  assert(owner && active.every(event => event.actor === owner), 'Revival combined different skeletons');
  assert(hidden.length, 'Skeleton never entered the hidden timeout');
  const first = hidden[0].tick;
  assert(hidden.every((event, i) => event.tick === first + i && event.value === i),
    'Hidden timer skipped or repeated a frame');
  assert.equal(outcomes[2].tick, first, 'Hidden animation missed the first timeout tick');
  assert.equal(outcomes[3].tick, hidden.at(-1).tick, 'Reset missed the final timeout tick');
  return { hiddenTicks: hidden.length, outcomes: outcomes.map(({ tick, name, value }) => [tick, name, value]) };
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/skeleton-revival.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.skeletonRevivalV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, PLAYER_FIELDS, (g, tick) => {
    const record = (name, actor, value) => { port.push({ tick: tick(), name, actor, value }); };
    let current, previousHealth;
    for (const callback of [DEFEAT, HIDDEN, RESTORE]) {
      g.on(callback, ([actor, elapsed]) => {
        current = { callback, actor };
        previousHealth = g.s16(actor + HEALTH_OFFSET);
        if (callback === HIDDEN) record('hidden', actor, elapsed);
      });
      g.on(callback, () => {
        const actor = current.actor, health = g.s16(actor + HEALTH_OFFSET);
        if (callback === DEFEAT && health === 1 && previousHealth !== health) record('hold', actor, health);
        if (callback === RESTORE && previousHealth !== health) record('full', actor, health);
        current = undefined;
      }, { exit: true });
    }
    g.on(ANIMATION, ([actor, sequence]) => {
      if (current && POSES.get(current.callback) === sequence) record('pose', actor, sequence);
    });
    g.on(RESET, ([actor, mode]) => { if (current?.callback === HIDDEN) record('reset', actor, g.u16(mode)); });
  });
  const rom = playRom(replay, out, PLAYER_FIELDS, [
    ['hidden', HIDDEN], ['reset', RESET], ['pose', ANIMATION],
    ['hold', 0x080bd7ce], // Health store: r0 points to the field, r3 holds its value.
    ['full', 0x080bba7c], // Health store: r0 points to the field, r1 holds its value.
  ]);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const events = [];
  for (const { name, tick, args } of rom.events) {
    let [actor, value] = args;
    if (name === 'pose' && !ANIMATION_RETURNS.includes(args[14])) continue;
    if (name === 'reset') {
      if (args[14] !== RESET_RETURN) continue;
      value = 1;
    }
    if (name === 'hold' || name === 'full') {
      actor -= HEALTH_OFFSET;
      if (name === 'hold') value = args[3];
    }
    events.push({ name, tick, actor, value });
  }
  const portRevival = describeRevival(port, watch), romRevival = describeRevival(events, watch);
  compare([portRevival], [romRevival], 'Port and ROM skeleton revival differs');
  assert.deepEqual(portRevival, watch.event, 'Wrong revival timing or outcome');
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify(portRevival) + '\n');
  console.log(`${file}: matched the Skeleton's hidden timeout and revival through poll ${watch.through}`);
}

await main();
