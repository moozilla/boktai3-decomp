#!/usr/bin/env node
// Replay movie recipes on the port and report every script operand decoded from a NULL
// cursor: Script_GetPc returns 0 when a command reads a positional operand its caller did
// not supply, and Script_DecodeOperand(0, ...) then reads address 0. The ROM decodes BIOS
// open bus there; the port reads its own page 0 and leaves the value unwritten (the
// caller keeps a stale local). Any hit in ordinary play is a port-versus-ROM hazard.
// Also counts reads of gScriptVm.result after a registry command (Script_DecodeOperand
// type 0x80 operands) per command key, for the void and fall-off command checks.
//
//   node tools/portcov/diagnostics/null_operand_scan.mjs RECIPE.json... [--wasm W]
// Batteries come from build/portcov (run tools/portcov/rebuild.py once first).
import fs from 'node:fs';
import path from 'node:path';
import { openSession } from '../../../port/agent/session.mjs';

const argv = process.argv.slice(2);
const wasmAt = argv.indexOf('--wasm');
const wasm = wasmAt >= 0 ? argv.splice(wasmAt, 2)[1] : undefined;

function battery(spec) {
  if (!spec) return null;
  if (spec.erased) {
    const file = 'build/portcov/erased-8k.sav';
    if (!fs.existsSync(file)) fs.writeFileSync(file, Buffer.alloc(8192, 0xff));
    return file;
  }
  for (const file of [`build/portcov/batteries/${spec.sha256}.sav`, `build/portcov/bank/${spec.checkpoint}.sav`])
    if (fs.existsSync(file) && !spec.solarBaseline && !spec.derivation) return file;
  const staged = `build/portcov/batteries/${spec.sha256}.sav`;
  if (fs.existsSync(staged)) return staged;
  throw new Error(`no battery for ${JSON.stringify(spec)}`);
}

for (const file of argv) {
  const recipe = JSON.parse(fs.readFileSync(file, 'utf8'));
  if (recipe.commands?.length) { console.log(JSON.stringify({ recipe: file, skipped: 'staged commands' })); continue; }
  const movie = recipe.keyRuns.flatMap(([key, count]) => Array(count).fill(key));
  let polls = 0, key = null, nulls = [], decodes = 0;
  const started = Date.now();
  const session = await openSession({
    wasm, save: battery(recipe.save), time: recipe.time, solar: recipe.initialSolar ?? 232,
    solarLog: recipe.solar ?? [], movie,
    onBoot(g) {
      g.on('Input_UpdatePadStates', () => { polls++; });
      g.on('Script_GetActorFactory', ([k]) => { key = k & 0xffff; });
      g.on('Script_DecodeOperand', ([p]) => {
        decodes++;
        if (p === 0 && nulls.length < 50) nulls.push({ poll: polls, lastCommand: key?.toString(16).toUpperCase().padStart(4, '0') });
      });
    },
  });
  session.run(function* () { yield 1; });
  console.log(JSON.stringify({ recipe: path.basename(file), frames: movie.length, polls, decodes, nullOperands: nulls,
    seconds: Math.round((Date.now() - started) / 1000) }));
}
