// Match Axe's contacts, orbit, defeat, and the arena's completion flag.
import assert from 'node:assert/strict';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const PLAYER = 0x02000580;
const VARIABLES = 0x02000708;
const FIELDS = [[0x424, 2, PLAYER], [0x30, 2, PLAYER], [0x32, 2, PLAYER], [0x34, 2, PLAYER],
  [0x3c, 2, VARIABLES], [0x148, 2, VARIABLES]];
const COMPLETED = 0x20; // r708[0x148.5], set by proc 4001
const AXE_NAME = 0xccfe;
const PHASES = [
  ['init', 0x080fe68c, 0], // Axe_Init
  ['body', 0x080f75c0, 2], // Axe_OnBodyContact
  ['orbit', 0x080f79a8, 0], // Axe_UpdateOrbitAttack
  ['latch', 0x080f7580, 2], // Axe_LatchColliderContact
  ['defeat', 0x080f9be4, 0], // Axe_UpdateDefeat
];
const ATTACK = 0x080f75bc; // Axe_OnAttackColliderContact
const RESPONSE = 0x0815e1f0; // PlayerContact_ApplyResponse
const HUD = 0x081781b4; // SceneHud_SetTimedState

function inspect(events, watch, native) {
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through);
  const owner = active.find(event => event.name === 'init')?.args[0];
  assert(owner, 'Axe never materialized');
  const phaseNames = new Map(PHASES.map(([name, , ownerRegister]) => [name, ownerRegister]));
  const phases = active.filter(event => phaseNames.has(event.name)).map(({ tick, name, args }) => {
    assert.equal(args[phaseNames.get(name)], owner, `Axe ${name} used a different actor`);
    if (name === 'body' || name === 'latch') return [tick, name, args[1] - owner];
    if (name === 'orbit' || name === 'defeat') return [tick, name, args[1]];
    return [tick, name];
  });
  const strikes = new Set();
  for (const { tick, name, args } of active) {
    if (name !== 'attack') continue;
    assert.equal(args[2], owner, 'A ROM attack collider belonged to a different actor');
    strikes.add(`${tick}:${args[0]}:${args[1]}`);
  }
  const hits = active.filter(({ tick, name, args, sourceOwner }) => name === 'response' &&
    (native ? strikes.has(`${tick}:${args[1]}:${args[2]}`) : sourceOwner === owner))
    .map(({ tick, args }) => [tick, args[1] - owner]);
  const health = active.filter(event => event.name === 'hud' && event.args[0] === AXE_NAME)
    .map(({ tick, args }) => [tick, args[1] | 0, args[2]]);
  return { phases, hits, health };
}

const [file, out, wasm] = process.argv.slice(2);
assert(file && out, 'Usage: node tools/portcov/conformance/axe-encounter.mjs RECIPE OUT [WASM]');
const replay = loadMovie(file);
const watch = replay.movie.axeEncounterV1;
assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
  watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid Axe closing poll');

const events = [];
const port = await playPort(replay, wasm, FIELDS, (g, tick) => {
  for (const [name, address] of [...PHASES, ['hud', HUD]]) {
    g.on(address, args => events.push({ tick: tick(), name, args }));
  }
  g.on(RESPONSE, args => {
    if (tick() < watch.from) return;
    assert.equal(args[0], g.u32(PLAYER), 'Axe contact targeted a different player');
    events.push({ tick: tick(), name: 'response', args, sourceOwner: g.u32(args[1] + 0x50) });
  });
});
const rom = playRom(replay, out, FIELDS, [...PHASES, ['attack', ATTACK], ['response', RESPONSE], ['hud', HUD]]);
verifySamples(port, rom.samples, replay.keys, watch.scene);
const outcome = inspect(events, watch, false);
const reference = inspect(rom.events, watch, true);
compare(outcome.phases, reference.phases, 'Port and ROM Axe callbacks differ');
assert.deepEqual(outcome.hits, reference.hits, 'Port and ROM Axe hits on Django differ');
assert.deepEqual(outcome.health, reference.health, 'Port and ROM Axe health differs');
const phases = PHASES.map(([name]) => {
  const matches = outcome.phases.filter(row => row[1] === name);
  return [name, matches[0]?.[0], matches.at(-1)?.[0], matches.length];
});
const life = port.flatMap((row, tick) => tick >= watch.from &&
  (tick === watch.from || row[2] !== port[tick - 1][2]) ? [[tick, row[2]]] : []);
const completion = port.flatMap((row, tick) => tick > watch.from &&
  ((row[7] ^ port[tick - 1][7]) & COMPLETED) !== 0 ? [[tick, Boolean(row[7] & COMPLETED)]] : []);
assert.equal(port[watch.from][7] & COMPLETED, 0, 'Axe was defeated before the encounter');
const observed = { phases, hits: outcome.hits, health: outcome.health, life, completion };
assert.deepEqual(observed, watch.outcome, 'Wrong Axe attack, damage, defeat or reward sequence');
console.log(`${file}: matched Axe's contact, orbit and defeat through poll ${watch.through}`);
