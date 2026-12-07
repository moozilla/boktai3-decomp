import { toward } from '../pilot.mjs';
import { lookaheadFight } from './lookahead.mjs';

// A floor switch that releases when left holds a door open only while
// something heavy rests on it (FloorSwitch_UpdateOccupancy: any body in the
// scene-body registry within its 256-unit square). With no block in the room
// (3141, "A weight switch..."), the room's enemy is the weight: fight it from a
// spot next to the switch so that it ends up on the switch, struck down
// (a downed undead lies still at 1 HP until its revival delay runs out).
//
// Search over the real game, as the lookahead does: from a checkpoint, for
// each standing spot around the switch, walk there and fight with the
// lookahead until the switch is pressed by something other than Django and
// the enemy is down (or the budget runs out); rewind; play the first spot
// that worked with the least damage. Returns { done, spot, frames, damage }.
const inBox = (sw, at) => at && Math.abs(at.x - sw.x) <= 128 && Math.abs(at.z - sw.z) <= 128;

export function* lureOntoSwitch(p, sw, { foes, frames = 1500, horizon = 50, log = () => {} } = {}) {
  const pressed = () => p.lib.floorSwitches().some(s => s.addr === sw.addr && s.pressed);
  const damage = () => p.summary().rooms.reduce((t, r) => t + r.damage, 0);
  const held = () => pressed() && !inBox(sw, p.position) && p.observe().enemies.some(e => e.control === 0x39 &&
    Math.abs(e.x - sw.x) <= 160 && Math.abs(e.z - sw.z) <= 160);
  const spots = [];
  for (const r of [256, 384]) for (const [dx, dz] of [[1, 0], [-1, 0], [0, 1], [0, -1], [1, 1], [-1, -1], [1, -1], [-1, 1]])
    spots.push([sw.x + dx * r, sw.z + dz * r]);
  const scene = p.scene;
  const attempt = function* (spot) {
    const nav = yield* p.navigate(spot, { frames: 600 });
    if (p.scene !== scene) return false;
    if (!nav.reached && Math.hypot(p.position.x - spot[0], p.position.z - spot[1]) > 96) return false;
    const target = () => foes(p).sort((a, b) => Math.hypot(a.x - sw.x, a.z - sw.z) - Math.hypot(b.x - sw.x, b.z - sw.z))[0] ?? null;
    const r = yield* lookaheadFight(p, { target, done: held, frames, horizon, commit: true, attackHorizon: Math.max(horizon, 90),
      // Hold the spot: step back to it when the fight drew Django away.
      approach: q => Math.hypot(q.position.x - spot[0], q.position.z - spot[1]) > 64 ? toward(q.position, { x: spot[0], z: spot[1] }) : null,
      escape: { legs: [8, 16] } });
    return r.done && p.scene === scene;
  };
  let best = null;
  for (const spot of spots) {
    p.checkpoint('switch-lure');
    const d0 = damage(), f0 = p.frame;
    const ok = yield* attempt(spot);
    const result = { spot, ok, damage: damage() - d0, frames: p.frame - f0 };
    p.rewind('switch-lure');
    log({ lure: result });
    if (ok && (!best || result.damage < best.damage)) best = result;
    if (best && best.damage === 0) break;
  }
  if (!best) return { done: false };
  const ok = yield* attempt(best.spot);
  return { done: ok, ...best };
}
