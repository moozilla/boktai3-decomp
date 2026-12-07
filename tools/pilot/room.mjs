#!/usr/bin/env node
// The room as a puzzle, read from the game's scene script (tools/pilot/room.py):
// doors and their conditions, gates on them and what raises or lowers them,
// floor switches with the mechanism their handlers imply (held while weighted,
// latch by tap, several together), blocks, triggers, enemies with attack kinds,
// the story values here and the next beat with its route.
//
//   node tools/pilot/room.mjs SCENE [STORY]        readable report
//   import { roomInfo } from './room.mjs'          the report as an object (cached per scene and story)
import { spawnSync } from 'node:child_process';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const here = path.dirname(fileURLToPath(import.meta.url));
const cache = new Map();

export function roomInfo(scene, story = null) {
  const key = `${scene}:${story}`;
  if (!cache.has(key)) {
    const args = [path.join(here, 'room.py'), String(scene), '--json', ...(story !== null ? ['--story', String(story)] : [])];
    const r = spawnSync('python3', args, { encoding: 'utf8', maxBuffer: 1 << 24 });
    if (r.status !== 0) throw new Error(`room.py ${scene}: ${r.stderr}`);
    cache.set(key, JSON.parse(r.stdout));
  }
  return cache.get(key);
}

// Switches whose gate latches open on a one-frame tap (tactics/switch-latch.mjs).
export const latchSwitches = (scene, story) => roomInfo(scene, story).switches.filter(s => s.latch === 'tap' && s.active);

// Cells to keep off: floor switches whose press drops a falling object (and the
// cell it lands on). Keys "x,z" for lib.navigate's avoidCells.
export const trapCells = (scene, story) => new Set(roomInfo(scene, story).switches
  .filter(s => s.falls && s.active && s.cell).flatMap(s => [s.cell.join(','), s.falls.cell.join(',')]));

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const [scene, story] = process.argv.slice(2);
  const r = spawnSync('python3', [path.join(here, 'room.py'), scene, ...(story ? ['--story', story] : [])], { stdio: 'inherit' });
  process.exit(r.status ?? 1);
}
