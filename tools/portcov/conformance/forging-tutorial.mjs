// Check the timing grades and displayed press markers in the native forging lesson.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const SCORE = 0x0801caf0; // ResultGame_ScorePress
const SHOW = 0x0801c154; // ResultGame_ShowPressMarker
const DEMOS = [['late', 0x0801d890], ['early', 0x0801d7d4], ['accurate', 0x0801d950]];
const TOTAL_STORES = [0x0801cb38, 0x0801cb6a, 0x0801cb94];
const GRADE_STORES = [0x0801cb48, 0x0801cb7a, 0x0801cba4];

function describeScores(events, watch) {
  const active = events.filter(event => event.tick >= watch.from && event.tick < watch.through);
  const scores = active.filter(event => event.name === 'delta');
  const owner = scores[0]?.actor;
  assert(owner && active.every(event => event.actor === owner), 'Scoring used different tutorial tasks');
  for (const name of ['total', 'grade', 'show'])
    assert.equal(active.filter(event => event.name === name).length, scores.length, `Missing or extra ${name}`);
  return scores.map(({ tick, value }) => {
    const frame = active.filter(event => event.tick === tick);
    const demo = frame.find(event => DEMOS.some(([name]) => event.name === name));
    const grade = frame.find(event => event.name === 'grade');
    const total = frame.find(event => event.name === 'total');
    assert(demo && grade && total && frame.some(event => event.name === 'show'), 'Missing tutorial press outcome');
    return [tick, demo.name, value, grade.value, total.value];
  });
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/forging-tutorial.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.forgingTutorialV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, [], (g, tick) => {
    const record = (name, actor, value) => { port.push({ tick: tick(), name, actor, value }); };
    for (const [name, address] of [...DEMOS, ['show', SHOW]])
      g.on(address, ([actor]) => { record(name, actor); });
    let owner;
    g.on(SCORE, ([actor]) => {
      owner = actor;
      record('delta', actor, (g.u32(actor + 0x8c) | 0) - (g.u32(actor + 0x9c) | 0));
    });
    g.on(SCORE, () => {
      record('grade', owner, g.u8(owner + 0xbf));
      record('total', owner, g.u16(owner + 0xa4));
    }, { exit: true });
  });
  const rom = playRom(replay, out, [], [
    ...DEMOS, ['show', SHOW],
    ['delta', 0x0801cb00], // r2 is the signed offset before its absolute value.
    ...TOTAL_STORES.map(address => ['total', address]),
    ...GRADE_STORES.map((address, index) => [`grade${index}`, address]),
  ]);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const romEvents = rom.events.map(({ tick, name, args }) => {
    if (name === 'delta') return { tick, name, actor: args[4], value: args[2] | 0 };
    if (name === 'total') return { tick, name, actor: args[4], value: args[1] & 0xffff };
    if (name.startsWith('grade')) return { tick, name: 'grade', actor: args[4], value: args[name === 'grade0' ? 2 : 0] };
    return { tick, name, actor: args[0] };
  });
  const portScores = describeScores(port, watch), romScores = describeScores(romEvents, watch);
  compare(portScores, romScores, 'Port and ROM forging tutorial grades differ');
  assert.deepEqual(portScores, watch.scores, 'Wrong forging tutorial press sequence');
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify(portScores) + '\n');
  console.log(`${file}: matched early, late and accurate forging grades through poll ${watch.through}`);
}

await main();
