// Check the defeated head's shake, dispersal, particle cadence and completion.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const HEAD_SLOT = 0x020000d4; // gSceneActorRegistry[7]
const HEAD_FIELDS = [ // DepartureActor fields sampled at the next input poll.
  [0x94, 2], [0x5e6, 2], [0x5e8, 2], [0x5a0, 4], [0x5dc, 2], [0xae, 2], [0x100, 4],
].map(([offset, width]) => [offset, width, HEAD_SLOT]);
const SHAKE = 0x081eeecc; // VanargandHead_UpdateShakingDeparture
const EMIT = 0x081ff09c; // VanargandParticle_Emit
const EMIT_RETURN = 0x081ef0a5; // Thumb return from the particle emission in SHAKE.

function describeDeparture(events, watch) {
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through);
  const updates = active.filter(event => event.name === 'shake');
  const particles = active.filter(event => event.name === 'emit');
  assert(updates.length, 'The head did not start shaking');
  const [owner] = updates[0].args;
  for (let frame = 0; frame < updates.length; frame++) {
    const update = updates[frame];
    assert(owner && update.args[0] === owner, 'The shaking callback changed actors');
    assert.equal(update.args[1], frame, 'Missing or repeated departure frame');
    assert.equal(update.tick, updates[0].tick + frame, 'Departure was interrupted');
  }
  const expectedParticles = updates.filter(event => event.args[1] > 60 && event.args[1] % 2).map(event => event.tick);
  assert.deepEqual(particles.map(event => event.tick), expectedParticles, 'Wrong departure particle cadence');
  return { first: updates[0].tick, last: updates.at(-1).tick, particles: particles.length };
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/vanargand-head.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.vanargandHeadDepartureV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, HEAD_FIELDS, (g, tick) => {
    let shaking = false;
    g.on(SHAKE, args => {
      assert.equal(args[0], g.u32(HEAD_SLOT), 'Shaking actor is outside scene slot seven');
      shaking = true;
      port.push({ tick: tick(), name: 'shake', args });
    });
    g.on(SHAKE, () => { shaking = false; }, { exit: true });
    g.on(EMIT, args => { if (shaking) port.push({ tick: tick(), name: 'emit', args }); });
  });
  const rom = playRom(replay, out, HEAD_FIELDS, [['shake', SHAKE], ['emit', EMIT]]);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const romEvents = rom.events.filter(event => event.name !== 'emit' || event.args[14] === EMIT_RETURN);
  const portExit = describeDeparture(port, watch), romExit = describeDeparture(romEvents, watch);
  compare([portExit], [romExit], 'Port and ROM head departure differs');
  assert.deepEqual(portExit, watch.event, 'Wrong departure timing or particle count');
  const state = watch.state.map(([tick]) => {
    const [, , hp, x, z, dispersal, burst, phase, callback] = samples[tick];
    return [tick, hp, x, z, dispersal, burst, (phase >>> 8) & 0xff, callback === (SHAKE | 1)];
  });
  assert.deepEqual(state, watch.state, 'Wrong head shake, dispersal or completion state');
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify({ portExit, state }) + '\n');
  console.log(`${file}: matched Vanargand's shaking departure through poll ${watch.through}`);
}

await main();
