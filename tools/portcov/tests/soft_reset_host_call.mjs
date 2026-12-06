// A soft reset reached from a call the host makes into the game (a staged GCL block
// running Engine_SoftResetFromScript, 138E) must restart the game as SWI 0 does on
// hardware. Before the fix the hook dispatcher caught the reset's trap, printed
// "unreachable" inside System_ShutdownAndSoftReset, and let the game run on in the
// middle of the reset (notes/port-differences-2_2026-12-06.md).
//
//   node tools/portcov/tests/soft_reset_host_call.mjs [build/port/game/game.wasm]
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { openSession } from '../../../port/agent/session.mjs';
import { clock, lux } from '../../autopilot/lib/rom.mjs';

const save = 'build/portcov/bank/0063.sav';
if (!fs.existsSync(save)) throw new Error(`${save} is missing: run tools/portcov/rebuild.py once (it writes the bank)`);
// Continue from the title (the bank's smoke prefix), then idle in the saved room.
const movie = [];
for (const [key, count] of [[0, 949], [1, 6], [0, 144], [8, 6], [0, 144], [1, 6], [0, 144], [1, 6], [0, 600]])
  movie.push(...Array(count).fill(key));
const STAGE = 1900, BLOCK = 0x0203bc00;
const RESET_BLOCK = Buffer.from('6745b703068e130000', 'hex'); // command 138E (stage_specs.cmd)
let staged = false, mains = 0, pollsAfter = 0, printed = [];
const session = await openSession({
  wasm: process.argv[2], save, time: clock, solar: lux, movie,
  print: (line) => printed.push(line),
  onBoot(g, s) {
    g.on('AgbMain', () => { mains++; });
    g.on('Input_UpdatePadStates', () => { if (staged) pollsAfter++; });
    g.on('TaskSystem_RunFrame', () => {
      if (staged || s.frame < STAGE) return;
      staged = true;
      new Uint8Array(s.memory.buffer, BLOCK, RESET_BLOCK.length).set(RESET_BLOCK);
      g.fn.Script_RunBlock(BLOCK, 0);
      throw new Error('Script_RunBlock returned from a soft reset');
    });
  },
});
session.run(function* () { yield 600; });
assert.ok(staged, 'the block was staged');
assert.deepEqual(printed.filter((line) => /unreachable|returned from a soft reset/.test(line)), []);
assert.equal(mains, 2, 'AgbMain runs again after the reset');
assert.ok(pollsAfter > 400, `the game polls input after the reset (${pollsAfter})`);
console.log(`ok: reset at frame ${STAGE}, AgbMain entered ${mains} times, ${pollsAfter} polls after`);
