// The soft reset after the game over's No must complete however the port answers reads
// through NULL. With no wireless session gSTWIStatus is NULL, and AgbRFU_SoftReset waits
// on REG_TMCNT_L(gSTWIStatus->timerSelect). With page 0 filled like mGBA's BIOS open bus
// (E55EC002: timerSelect 0x5E, unused I/O) the port without the UBFIX spun there forever:
// no input poll and AgbMain never ran again (notes/port-differences-2_2026-12-06.md).
//
//   node tools/portcov/tests/soft_reset_null_page.mjs [build/port/game/game.wasm]
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { openSession } from '../../../port/agent/session.mjs';

const recipe = JSON.parse(fs.readFileSync('tools/portcov/recipes/soft-reset-after-game-over.json', 'utf8'));
const save = `build/portcov/bank/${recipe.save.checkpoint}.sav`;
if (!fs.existsSync(save)) throw new Error(`${save} is missing: run tools/portcov/rebuild.py once (it writes the bank)`);
const movie = recipe.keyRuns.flatMap(([key, count]) => Array(count).fill(key)).slice(0, 9200);
const fill = (memory) => {
  const view = new DataView(memory.buffer);
  for (let a = 0; a < 0x400; a += 4) view.setUint32(a, 0xE55EC002, true);
};
let session = null, mains = 0, resets = 0, pollsAfterReset = 0;
session = await openSession({
  wasm: process.argv[2], save, time: recipe.time, solar: recipe.initialSolar, movie,
  onBoot(g, s) {
    fill(s.memory);
    g.on('AgbMain', () => { mains++; });
    g.on('System_ShutdownAndSoftReset', () => { resets++; });
    g.on('Input_UpdatePadStates', () => { if (resets) pollsAfterReset++; });
  },
  onFrame() { if (session) fill(session.memory); },
});
session.run(function* () { yield 1; });
assert.equal(resets, 1, 'the game over No runs System_ShutdownAndSoftReset once');
assert.equal(mains, 2, 'AgbMain runs again after the reset');
assert.ok(pollsAfterReset > 300, `the game polls input after the reset (${pollsAfterReset})`);
console.log(`ok: AgbMain entered ${mains} times, ${pollsAfterReset} polls after the reset`);
