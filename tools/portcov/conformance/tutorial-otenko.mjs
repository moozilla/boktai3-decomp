// Follow Otenko's scripted curve from lesson selection through the return to Options.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const CONTROLLER = 0x020003c8; // gScriptedActorController
const POSITION_FIELDS = [0xdf8, 0xdfa, 0xed0, 0xed2, 0xf5a]; // Sprite X/Y, target X/Y, packed mode/phase.
const FIELDS = [...POSITION_FIELDS.map(offset => [offset, 2, CONTROLLER]), [0xf50, 4, CONTROLLER]];
const CURVE = 0x081e6e0c; // TutorialOtenko_MoveAlongScriptedCurve
const SCRIPT_CALL = 0x0821ad08;
const CURVE_RETURN = 0x081e70fd; // Thumb return from the curve's completion script call.
const EVENTS = [
  ['create', 0x081ea730], // TutorialOtenko_EnsureController
  ['start', 0x081e4fb0], // TutorialOtenko_BeginScriptedCurve
  ['curve', CURVE],
  ['land', 0x081e46a0], // TutorialOtenko_BeginAnimationPhaseThree
  ['destroy', 0x081e9de4], // TutorialOtenko_DestroyController
];

function describeCurve(events, watch) {
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through);
  const steps = active.filter(event => event.name === 'curve');
  const lifecycle = active.filter(event => event.name !== 'curve');
  assert.deepEqual(lifecycle.map(event => event.name), ['create', 'start', 'call', 'land', 'destroy'],
    'Wrong tutorial controller lifecycle');
  assert(steps.length, 'Missing scripted curve');
  const [create, start, completion, land, destroy] = lifecycle;
  assert.equal(create.args[0], 0x8aab, 'Unexpected controller creation key');
  const [actor] = steps[0].args;
  assert(actor && destroy.args[0] === actor, 'The lesson destroyed a different controller');
  assert(steps.every((step, index) => step.tick === start.tick + index && step.args[0] === actor),
    'Missing update or different actor during the curve');
  assert.equal(steps.at(-1).tick, completion.tick, 'Curve completion missed the final motion poll');
  assert.equal(land.tick, completion.tick, 'Completion script missed the landing transition');
  return {
    created: create.tick, started: start.tick, landed: land.tick, destroyed: destroy.tick,
    frames: steps.length, script: completion.args[0],
  };
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/tutorial-otenko.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.tutorialOtenkoCurveV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, FIELDS, (g, tick) => {
    const record = (name, args) => { port.push({ tick: tick(), name, args }); };
    let moving = false;
    for (const [name, address] of EVENTS) {
      g.on(address, args => { if (name === 'curve') moving = true; record(name, args); });
    }
    g.on(CURVE, () => { moving = false; }, { exit: true });
    g.on(SCRIPT_CALL, args => { if (moving) record('call', args); });
  });
  const rom = playRom(replay, out, FIELDS, [...EVENTS, ['call', SCRIPT_CALL]]);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const romEvents = rom.events.filter(event => event.name !== 'call' || event.args[14] === CURVE_RETURN);
  const portCurve = describeCurve(port, watch), romCurve = describeCurve(romEvents, watch);
  compare([portCurve], [romCurve], 'Port and ROM tutorial curve differs');
  assert.deepEqual(portCurve, watch.event, 'Wrong motion or callback timing');
  const position = watch.position.map(([tick]) => [tick, ...samples[tick].slice(2)]);
  assert.deepEqual(position, watch.position, 'Wrong sprite position, phase or pending callback');
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify({ portCurve, position }) + '\n');
  console.log(`${file}: matched lesson Otenko's scripted curve through poll ${watch.through}`);
}

await main();
