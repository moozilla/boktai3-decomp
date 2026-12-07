import { toward } from '../pilot.mjs';

// Floor switches whose press drops a falling object ("Look out above!").
//
// Mechanism (read from the game, room 3199; tools/pilot/room.py reports it as
// TRAP): each press handler calls proc_1231(n, x, y, z, power) ->
// proc_1232 -> FallingObject(type 4, flags 2, speed 100, health 9999,
// power 30, force 48). The point (x, z) is the switch square's center, the
// object starts at y 1024 and falls 100 units a frame to the floor (y 256): it
// lands about 8 frames after the press, with an attack box (60 x 80 x 60,
// src/objects/hazards/falling_objects.c FallingObject_Create, flags bit 2) on
// the center. The handler runs on every press (only its counter is guarded),
// and the release handler does nothing. Walking straight across puts Django on
// the center just as the object lands (story-53 dry run: 30 damage, 3199).
//
// Tactic: keep off such switches. When one closes the only way on (3199's
// switch at (4, 5) is the corridor to CD23), step onto the edge of its square
// from the side you come from, stand still there while the object falls on the
// center and breaks, then walk on without leaving the square in between: the
// switch stays pressed, so no second object falls.
const key = (x, z) => `${x},${z}`;

// The trap switch that has to be crossed to reach `goals` (cells "x,z"), or
// null when a path exists that keeps off all of them. traps: Map cell -> switch.
export function trapToCross(p, traps, goals) {
  const grid = p.lib.grid();
  const pos = p.position;
  if (!grid || !pos || !traps.size) return null;
  const here = [pos.x >> 8, pos.z >> 8];
  const all = new Set(traps.keys());
  if (p.lib.findPath(grid, here, goals, all)) return null;
  for (const [cell, sw] of traps) {
    const others = new Set([...all].filter(c => c !== cell));
    const path = p.lib.findPath(grid, here, goals, others);
    if (path) {
      const i = path.findIndex(([x, z]) => key(x, z) === cell);
      if (i > 0) return { cell, sw, from: path[i - 1] };
    }
  }
  return null;
}

// drag: pull the coffin across (A held throughout; tactics/carry.mjs). It
// trails about 150-220 units behind, so it enters the square while Django is
// still on it and the switch stays pressed: one object falls, on the center.
export function* crossDropSwitch(p, { sw, from }, { avoidCells, log = () => {}, wait = 90, drag = false } = {}) {
  const pressed = () => p.lib.floorSwitches().some(s => s.addr === sw.addr && s.pressed);
  const scene = p.scene, life = p.life;
  const start = [from[0] * 256 + 128, from[1] * 256 + 128];
  const walk = yield* (drag ? p.dragTo(start, { frames: 1200, avoidCells, stopIf: () => pressed() || !p.observe().coffin?.attached })
    : p.navigate(start, { frames: 1200, avoidCells, stopIf: pressed }));
  if (p.scene !== scene || pressed()) return { done: false, why: 'approach', reason: walk.reason };
  const dir = toward(p.position, sw);
  let n = 0;
  while (!pressed() && n < 60) { yield* (drag ? p.drag(dir, 1) : p.hold(dir, 1)); n++; }
  if (!pressed()) return { done: false, why: 'no press' };
  // Stand on the edge while the object falls on the center and breaks.
  yield* (drag ? p.drag(0, wait) : p.wait(wait));
  const r = { done: pressed() && p.life >= life, on: n, edge: Math.round(Math.hypot(p.position.x - sw.x, p.position.z - sw.z)), hurt: life - p.life };
  log({ dropSwitch: sw.addr, ...r });
  return r;
}
