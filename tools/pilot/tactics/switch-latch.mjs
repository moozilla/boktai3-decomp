import { toward } from '../pilot.mjs';

// A shutter that latches open when its weight switch is tapped.
//
// Mechanism (read from the game, room 3141; tools/pilot/room.mjs reports it as
// `latch: tap`): the switch's press handler (proc 3145) does not raise the
// shutter itself on the first press. It schedules a camera event
// (Script_ScheduleOnce, delay 2: begin_event, pan, then
// SlidingDoors_ScriptActivate about 92 frames later). The release handler
// (proc 3146) calls SlidingDoors_ScriptDeactivate, which starts lowering only a
// slot whose variant is 0 (raised idle) or 2 (raising). A lift shutter that has
// not started rising is variant 1 (lowered idle), so a release that lands
// before the event's activate step is ignored, and the event then raises the
// shutter with nothing left to lower it (src/objects/sliding_doors/
// SlidingDoors_ScriptDeactivate.c, SlidingDoors_InitLiftPlacement.c).
// begin_event freezes Django two frames after the press, so the release has to
// come within those two frames: run onto the edge of the switch square and
// reverse at once. Holding the switch through the event instead raises the
// shutter and the later release lowers it again (the previous worker's probe
// `shut`). Later presses (area flag 1 bit 6, r700[0xf0] = 5) activate at once and
// do not latch.
//
// The Autopilot's t77 movie crossed 3141 this way (frame 206,239: one frame on
// the switch, shutter open at 206,358, through the door 1,200 frames later).
//
// Search over the real game: from a checkpoint, walk to each open neighbor of
// the switch cell, step toward the switch until it reports pressed, reverse at
// once, wait for the event to end, and keep the trial whose door cell is open
// (terrain flags bit 0 clear) and stays open. Returns { done, approach, frames }.
const cellOf = v => [Math.floor(v.x / 256), Math.floor(v.z / 256)];
const opposite = { up: 'down', down: 'up', left: 'right', right: 'left' };
const reverse = dir => dir.split('+').map(d => opposite[d]).join('+');

export function doorCellOpen(p, door) {
  const grid = p.grid();
  if (!grid || !door?.rect) return null;
  const [cx, cz] = cellOf({ x: (door.rect[0] + door.rect[2]) / 2, z: (door.rect[1] + door.rect[3]) / 2 });
  const cell = grid.cells[cz * grid.w + cx];
  return cell ? !(cell.flags & 1) : null;
}

export function* latchShutter(p, sw, door, { untilControl, log = () => {}, settle = 120 } = {}) {
  const pressed = () => p.lib.floorSwitches().some(s => s.addr === sw.addr && s.pressed);
  const grid = p.grid();
  if (!grid) return { done: false, reason: 'no grid' };
  const [sx, sz] = cellOf(sw);
  const here = grid.cells[sz * grid.w + sx];
  const approaches = [[0, 1], [0, -1], [1, 0], [-1, 0]].filter(([dx, dz]) => {
    const c = grid.cells[(sz + dz) * grid.w + sx + dx];
    return c && !(c.flags & 1) && c.level === here?.level;
  });
  const scene = p.scene;
  const trial = function* ([dx, dz], lead) {
    // Stand one cell out, then step in until the switch takes the weight.
    const start = { x: sw.x + dx * 256, z: sw.z + dz * 256 };
    const walk = yield* p.navigate([start.x, start.z], { frames: 1200, stopIf: pressed });
    if (pressed() || p.scene !== scene || Math.hypot(p.position.x - start.x, p.position.z - start.z) > 96)
      return { ok: false, why: 'approach', reason: walk.reason };
    const dir = toward(p.position, sw);
    let n = 0;
    while (!pressed() && n++ < 60) yield* p.hold(dir, 1);
    if (!pressed()) return { ok: false, why: 'never pressed' };
    for (let i = 0; i < lead; i++) yield* p.hold(dir, 1);
    let on = 1;
    yield* p.hold(reverse(dir), 1);
    while (pressed() && on < 30) { on++; yield* p.hold(reverse(dir), 1); }
    yield* p.hold(reverse(dir), 8);
    if (untilControl) yield* untilControl(p, { log });
    yield* p.wait(settle);
    return { ok: doorCellOpen(p, door) === true && !pressed(), on };
  };
  const tried = [];
  for (const a of approaches) for (const lead of [0, 1]) {
    p.checkpoint('switch-latch');
    const f0 = p.frame;
    const r = yield* trial(a, lead);
    tried.push({ approach: a, lead, ...r, frames: p.frame - f0 });
    p.rewind('switch-latch');
    log({ latch: tried.at(-1) });
    if (r.ok) {
      yield* trial(a, lead);
      return { done: doorCellOpen(p, door) === true, approach: a, lead, frames: p.frame - f0, on: r.on };
    }
  }
  return { done: false, tried };
}
