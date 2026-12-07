import { clearRoom, close, foes } from '../story.mjs';
import { toward } from '../pilot.mjs';
import { trapCells } from '../room.mjs';
import { grabCoffin, pullFrames, restCoffin, settleCoffin } from './carry.mjs';

// The coffin escort against Otenko's clock, room by room, chosen by trial.
//
// Read from the game (notes/pilot-continuous_2026-12-07.md "The escort clock,
// measured"): a CountdownTimer of r708[0xd4] frames (proc 855, 300 s from proc
// 856) starts when the coffin leaves one of Otenko's tether rings (proc 9892;
// rings in 3192, 3107, 3011) and stops when it enters the next (proc 9891).
// It runs only in field play: room transitions and cutscenes freeze it
// (3124's cutscene 19 held it at 2,824 for 18,800 frames). At 0 proc 857
// sends the coffin back to the ring it last left. So a whole leg, ring to
// ring (3192 -> 3107 is eight rooms), has 18,000 frames of play.
//
// Each room is played by trial: from the room's first frame, every strategy
// (a start delay that shifts Django against the patrols, with or without
// short fights when a foe is close) is played to its end and rewound; the
// one that brings the coffin out with the least damage, then the fewest
// frames, is played for real (the port is deterministic, so it ends the
// same). This is the lookahead search the segment notes declare.

const struggling = c => Boolean(c && (c.locked || c.mode === 2));
const gv = p => p.u32('gGameVariables');
export const clockLeft = p => p.$.gCountdownTimer?.remaining || (gv(p) ? p.u16(gv(p) + 0xd4) : 0);
export const roomDamage = p => p.summary().rooms.reduce((t, r) => t + r.damage, 0);

// Pull the coffin to `target` (a box name), taking hold again whenever it is
// dropped (a hit knocks Django off it) and resting before the grip runs out.
// fight: when the coffin is down and a foe is within `near`, fight it with
// the lookahead for up to `fight` frames first.
// guard: never pull with a standing foe within this radius: let go and fight
// it (the lookahead fights with the coffin down for no damage) until every
// foe that near is down; a struck skeleton lies down about 900 frames, time
// to pull past it. A coffin that starts to crawl home is taken hold of again
// between fights.
export function* haul(p, target, { frames = 6000, near = 320, fight = 0, guard = 0, horizon = 50, log = () => {}, avoidCells, arrived } = {}) {
  const scene = p.scene, end = p.frame + frames;
  const done = arrived ?? (() => p.scene !== scene);
  const crawling = () => [3, 4].includes(p.observe().coffin?.mode);
  while (!done() && p.frame < end) {
    const c = p.observe().coffin;
    if (!c) return false;
    if (guard && close(p, guard).length && !crawling()) {
      yield* p.wait(2);
      yield* clearRoom(p, { frames: Math.max(1, end - p.frame), horizon, name: false,
        done: q => !close(q, guard).length || crawling() || done() });
      continue;
    }
    if (struggling(c)) { yield* settleCoffin(p, { log, avoidCells, near, horizon }); continue; }
    if (!c.attached) {
      if (fight && close(p, near).length) {
        yield* clearRoom(p, { frames: fight, horizon, name: false, done: q => !close(q, near + 120).length });
        if (done()) break;
      }
      const stop = () => p.frame >= end || (guard && close(p, guard).length > 0 && !crawling());
      if (!(yield* grabCoffin(p, { log, avoidCells, stopIf: stop }))) {
        if (p.frame >= end) break;
        yield* p.wait(10);
      }
      continue;
    }
    const need = pullFrames(p, target);
    if (need !== null && c.grip < need + 30 && c.grip < c.gripMax - 60 && !close(p, near).length) {
      yield* restCoffin(p, { log, avoidCells, near, horizon });
      continue;
    }
    yield* p.dragTo(target, { frames: Math.max(1, end - p.frame), ...(avoidCells?.size ? { avoidCells } : {}),
      stopIf: () => !p.observe().coffin?.attached || struggling(p.observe().coffin) || done() || p.frame >= end ||
        (guard && close(p, guard).length > 0) });
    const now = p.observe().coffin;
    if (!done() && now?.attached && !struggling(now)) {
      // At the target with the coffin trailing (a ring box: the coffin has to
      // enter it, not Django), or stopped short: walk on away from the coffin
      // for a moment.
      const key = toward(now, p.position);
      yield* p.drag(key || 0, key ? 16 : 4);
    }
  }
  return done();
}

// Strategies tried in each room: a start delay, with or without fights.
export const STRATEGIES = [0, 60, 120, 200, 300, 450, 600].flatMap(wait => [{ wait, fight: 0 }, { wait, fight: 300 }]);
// Where foes stand on the way (3177's skeletons, 3112's mummies): pull the
// coffin a fraction `stage` of the path, let go, fight until every foe is
// down (a struck skeleton lies down about 900 frames: measured in 3177; the
// lookahead fought both there for no damage with the coffin down), then pull
// on past them.
export const STAGED = [0, 0.2, 0.35, 0.5, 0.65].map(stage => ({ wait: 0, fight: 300, stage }));
export const GUARDED = [500, 700, 900, 1200].map(guard => ({ wait: 0, fight: 0, guard }));

// The cell centre a fraction of the way along the planned path to `target`.
function waypoint(p, target, fraction) {
  const grid = p.lib.grid(), box = p.lib.boxes().find(b => b.name === target), at = p.position;
  if (!grid || !box || !at) return null;
  const goals = new Set();
  for (let cz = box.z0 >> 8; cz <= (box.z1 - 1) >> 8; cz++)
    for (let cx = box.x0 >> 8; cx <= (box.x1 - 1) >> 8; cx++) goals.add(`${cx},${cz}`);
  const path = p.lib.findPath(grid, [at.x >> 8, at.z >> 8], goals, new Set());
  if (!path) return null;
  const c = path[Math.min(path.length - 1, Math.floor(path.length * fraction))];
  return [c[0] * 256 + 128, c[1] * 256 + 128];
}

// Play one room by trial. target: the door box (or ring box) to pull to;
// arrived(p): the room's goal (default: the scene changed); success also
// needs the coffin with Django when it is reached.
export function* escortRoom(p, target, { budget = 20, frames = 6000, strategies = STRATEGIES, arrived, log = () => {}, avoidCells, near = 320 } = {}) {
  const scene = p.scene, label = `escort-${scene}-${p.frame}`;
  // Rock switches and pits (cell flag 0x40: a coffin over one drops in;
  // Django falls) are kept off by every pull, as carryTo does.
  if (!avoidCells) {
    try { avoidCells = trapCells(scene, p.story); } catch { avoidCells = new Set(); }
    for (const c of p.lib.grid()?.cells ?? []) if (c.flags & 0x40) avoidCells.add(`${c.x},${c.z}`);
  }
  const goal = arrived ?? (() => p.scene !== scene);
  const withCoffin = function* () {
    if (p.scene === scene) return Boolean(p.observe().coffin?.attached);
    for (let i = 0; i < 8 && !p.observe().coffin; i++) yield* p.wait(1);
    return Boolean(p.observe().coffin);
  };
  const play = function* (s) {
    const f0 = p.frame, d0 = roomDamage(p), l0 = p.life;
    yield* p.wait(s.wait);
    if (s.stage !== undefined && foes(p).length) {
      const w = s.stage > 0 ? waypoint(p, target, s.stage) : null;
      if (w) {
        if (!p.observe().coffin?.attached) yield* grabCoffin(p, { avoidCells });
        yield* p.dragTo(w, { frames: 1500, tolerance: 40, stopIf: () => !p.observe().coffin?.attached });
      }
      yield* p.wait(2);
      yield* clearRoom(p, { frames: s.fightFrames ?? 2500, horizon: 50, name: false,
        done: q => !foes(q).length || [3, 4].includes(q.observe().coffin?.mode) });
    }
    const ok = (yield* haul(p, target, { frames, near, fight: s.fight, guard: s.guard ?? 0, log: () => {}, avoidCells, arrived: goal })) && (yield* withCoffin());
    return { ok, frames: p.frame - f0, damage: roomDamage(p) - d0, lifeDrop: l0 - (p.life ?? 0), clock: clockLeft(p) };
  };
  p.checkpoint(label);
  const results = [];
  for (const s of strategies) {
    const r = yield* play(s);
    p.rewind(label);
    results.push({ ...s, ...r });
    log({ trial: scene, ...s, ...r });
    // A clean, quick result needs no more trials.
    if (r.ok && r.damage === 0 && s.wait === 0) break;
  }
  const good = results.filter(r => r.ok && r.damage <= budget)
    .sort((a, b) => (a.damage > 0) - (b.damage > 0) || a.frames + a.damage * 60 - (b.frames + b.damage * 60));
  if (!good.length) return { ok: false, results };
  const pick = good[0];
  const real = yield* play(pick);
  log({ escorted: scene, pick: { wait: pick.wait, fight: pick.fight, stage: pick.stage, guard: pick.guard }, ...real, predicted: { frames: pick.frames, damage: pick.damage } });
  return { ...real, pick, trials: results.length };
}
