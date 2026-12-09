// Stub experiment (notes/diff9_2026-12-09.md): replay a movie recipe on a port build and print a
// scene observer's fields at the outcome's sample polls (or every poll of FROM-TO), read at each
// input poll on the port only, to compare a build with one function stubbed
// (tools/portcov/stub_patch.py) against the stock build. No ROM run and no command staging.
//   node tools/portcov/stub_check.mjs RECIPE.json WASM [OBSERVER|player] [FROM-TO]
import fs from 'node:fs';
import { openSession } from '../../port/agent/session.mjs';
import { clock, lux } from '../autopilot/lib/rom.mjs';
import { GAME_STATE, isCustomField, readCustomField, sceneObservers } from './scene_observers.mjs';

const [recipePath, wasm, observerName, range] = process.argv.slice(2);
const r = JSON.parse(fs.readFileSync(recipePath, 'utf8'));
const movie = r.keyRuns.flatMap(([k, n]) => Array(n).fill(k));
const battery = [`build/portcov/batteries/${r.save.sha256}.sav`, `build/portcov/bank/${r.save.checkpoint}.sav`]
  .find((f) => fs.existsSync(f));
// A portcov-v3 recipe has no scene observer: `player` samples the scene and player 0's life and position.
const PLAYER = [{ name: 'scene', offset: 0x5a4, bytes: 4, read: 'readUInt32LE' },
  { name: 'playerLife', base: 0x02000580, offset: 0x424, bytes: 2, read: 'readUInt16LE' },
  { name: 'playerX', base: 0x02000580, offset: 0x30, bytes: 2, read: 'readInt16LE' },
  { name: 'playerZ', base: 0x02000580, offset: 0x34, bytes: 2, read: 'readInt16LE' }];
const layout = observerName === 'player' ? PLAYER : sceneObservers[observerName || r.outcome.observer];
if (!layout) throw new Error('Name a scene observer (or player) for this recipe');
let ticks = new Set((r.outcome?.samples ?? []).map((s) => s.tick));
if (range) {
  // Every poll of the range instead of the outcome's.
  const [a, b] = range.split('-').map(Number); ticks = new Set(Array.from({ length: b - a + 1 }, (_, i) => a + i)); }
const out = [];
let session, poll = 0;
session = await openSession({
  wasm, save: battery, time: r.time ?? clock, solar: r.initialSolar ?? lux, solarLog: r.solar ?? [],
  vblanks: r.vblanks?.waits, solarIrqs: r.solarIrqs, movie, print: () => {},
  onBoot: (g) => {
    g.on(g.addr('Input_UpdatePadStates') & ~1, () => {
      const t = poll++;
      if (!ticks.has(t)) return;
      const m = new DataView(session.memory.buffer);
      const row = { tick: t };
      for (const f of layout) {
        if (isCustomField(f)) { row[f.name] = readCustomField(m, f); continue; }
        const base = f.base ?? GAME_STATE;
        const ptr = m.getUint32(base, true);
        const a = ptr + f.offset;
        const get = { readUInt32LE: () => m.getUint32(a, true), readInt32LE: () => m.getInt32(a, true),
          readUInt16LE: () => m.getUint16(a, true), readInt16LE: () => m.getInt16(a, true),
          readUInt8: () => m.getUint8(a), readInt8: () => m.getInt8(a) }[f.read];
        row[f.name] = ptr ? get() : null;
      }
      out.push(row);
    });
  },
});
try { session.run(function* () {}); } catch (e) { console.error('fault', e.message); }
for (const row of out) console.log(JSON.stringify(row));
console.log("expected", JSON.stringify(r.outcome?.samples));
