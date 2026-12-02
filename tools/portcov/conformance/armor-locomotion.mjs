// Match Cloud Armor's locomotion phases to the position and facing applied to its collider.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const INIT = 0x0818c0bc; // Armor_InitFromScript
const COLLIDER_POSITION = 0x0821ff24; // Collider_SetPosition
const ARMOR_COLLIDER = 0x1e4;
const ARMOR_FACING = 0xb39;
const COLLIDER_RETURN = 0x0818aca9; // Return to the first Collider_SetPosition call in sub_0818A820.
const PLAYER_LIFE = [[0x424, 2, 0x02000580]];
const PHASES = [
  ['walk', 0x081828a0], // Armor_UpdateWalkFast
  ['turnNegative', 0x08182f30], // Armor_UpdateNegativeTurnFast
  ['turnPositive', 0x08182f24], // Armor_UpdatePositiveTurnFast
  ['strafe', 0x08182c90], // Armor_UpdateStrafeFast
  ['run', 0x08182aac], // Armor_UpdateRun
];

function phaseSamples(events, watch) {
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through);
  const positions = new Map(active.filter(event => event.name === 'position').map(event => [event.tick, event.position]));
  return active.filter(event => event.name !== 'position').map(({ tick, name }) => {
    assert(positions.has(tick - 1) && positions.has(tick), `Missing collider samples for ${name} at ${tick}`);
    return [tick, name, positions.get(tick - 1), positions.get(tick)];
  });
}

function summarize(steps) {
  return PHASES.map(([name]) => {
    const phase = steps.filter(step => step[1] === name);
    assert(phase.length, `No ${name} phase observed`);
    const [start, , before] = phase[0];
    const next = phase.findIndex(([tick], i) => tick !== start + i);
    const [end, , , after] = phase[next < 0 ? phase.length - 1 : next - 1];
    if (name.startsWith('turn')) {
      assert.deepEqual(after.slice(0, 2), before.slice(0, 2), `Armor moved during ${name}`);
      const quarterTurn = name === 'turnPositive' ? 64 : -64;
      assert.equal(after[2], (before[2] + quarterTurn) & 255, `Wrong direction for ${name}`);
    } else {
      assert.notDeepEqual(after.slice(0, 2), before.slice(0, 2), `No collider movement during ${name}`);
    }
    return [name, start, end, before, after];
  });
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/armor-locomotion.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.armorLocomotionV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, PLAYER_LIFE, (g, tick) => {
    let armor;
    g.on(INIT, ([owner]) => { armor = owner; });
    for (const [name, address] of PHASES) {
      g.on(address, ([owner]) => { if (owner === armor) port.push({ tick: tick(), name }); });
    }
    g.on(COLLIDER_POSITION, ([collider, position]) => {
      if (collider === armor + ARMOR_COLLIDER) {
        port.push({ tick: tick(), name: 'position',
          position: [g.s16(position), g.s16(position + 4), g.u8(armor + ARMOR_FACING)] });
      }
    });
  });
  const rom = playRom(replay, out, PLAYER_LIFE, [
    ['init', INIT], ...PHASES,
    ['x', 0x0821ff26], // Collider x store, after the position halfword is loaded into r3.
    ['z', 0x0821ff2e], // Collider z store, after the position halfword is loaded into r1.
    ['facing', 0x0818acd8], // Armor collider direction store, with actor in r6 and facing in r1.
  ]);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const inits = rom.events.filter(event => event.name === 'init' && event.tick < watch.through);
  assert.equal(inits.length, 1, 'Expected one initialized Cloud Armor');
  const armor = inits[0].args[0], collider = armor + ARMOR_COLLIDER;
  const events = [];
  let x, z;
  for (const { tick, name, args } of rom.events) {
    if (name === 'init') continue;
    if (name === 'x' || name === 'z') {
      if (args[14] !== COLLIDER_RETURN || args[0] !== collider) continue;
      if (name === 'x') x = [tick, args[3] << 16 >> 16];
      else z = [tick, args[1] << 16 >> 16];
    } else if (name === 'facing') {
      if (args[6] !== armor) continue;
      assert(x?.[0] === tick && z?.[0] === tick, `Missing ROM collider coordinates at ${tick}`);
      events.push({ tick, name: 'position', position: [x[1], z[1], args[1]] });
    } else if (args[0] === armor) events.push({ tick, name });
  }
  const portSteps = phaseSamples(port, watch), romSteps = phaseSamples(events, watch);
  compare(portSteps, romSteps, 'Port and ROM Armor locomotion differs');
  const phases = summarize(portSteps);
  const life = samples.flatMap((sample, tick) =>
    tick >= watch.from && (tick === watch.from || sample[2] !== samples[tick - 1][2]) ? [[tick, sample[2]]] : []);
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify({ phases, life }) + '\n');
  assert.deepEqual(phases, watch.phases, 'Wrong Armor locomotion outcome');
  assert.deepEqual(life, watch.life, 'Wrong player life sequence');
  console.log(`${file}: matched Armor collider positions and facing through poll ${watch.through}`);
}

await main();
