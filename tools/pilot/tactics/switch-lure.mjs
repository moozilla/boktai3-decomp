import { toward } from '../pilot.mjs';
import { lookaheadFight } from './lookahead.mjs';

// A floor switch that releases when left holds a door open only while
// something heavy rests on it (FloorSwitch_UpdateOccupancy: any body in the
// scene-body registry within its 256-unit square). With no block in the room
// (3141, "A weight switch..."), the room's enemy is the weight: lead it to
// the switch and strike it down there (a downed undead lies still until its
// revival delay runs out), then walk out past it to the door.
//
// 3141's switch sits in a one-cell alcove, so the enemy can only reach the
// switch cell while Django stands deeper in it: the standing spots are inside
// the switch square first (far side from the way in), then around it. Its
// mummy is blind and follows footsteps it hears (text 8947-8951), losing the
// track beyond a few cells, so Django walks up to it, then leads it back in
// short legs, waiting whenever it falls behind.
//
// Search over the real game, as the lookahead does: from a checkpoint, for
// each spot, lead, fight with the lookahead until an enemy lies downed on the
// switch, then run `then` (the walk to the door; it returns true on success);
// rewind; play the spot that worked with the least damage.
// Returns { done, spot, frames, damage }.
const inBox = (sw, at) => at && Math.abs(at.x - sw.x) <= 128 && Math.abs(at.z - sw.z) <= 128;
const dist = (a, b) => Math.hypot(a.x - b.x, a.z - b.z);

export function* lureOntoSwitch(p, sw, { foes, then = function* () { return true; }, frames = 1500, horizon = 50,
  draw = 280, gap = 360, log = () => {} } = {}) {
  const pressed = () => p.lib.floorSwitches().some(s => s.addr === sw.addr && s.pressed);
  const damage = () => p.summary().rooms.reduce((t, r) => t + r.damage, 0);
  // A body other than Django's (scene-body kind 0) rests on the switch while
  // no live foe stands there: a downed enemy (a dead one leaves observe()).
  const bodies = () => {
    const out = [], reg = p.u32('gSceneBodyRegistry');
    for (let o = reg && p.u32(reg + 0x18), n = 0; o && n < 64; o = p.u32(o + 0x44), n++)
      if (!(p.u32(o + 4) & 2) && (p.u32(o + 8) & 0xff)) out.push({ x: (p.u32(o + 0xc) << 16) >> 16, z: (p.u32(o + 0x10) << 16) >> 16 });
    return out;
  };
  const downedOn = () => pressed() && bodies().some(b => inBox(sw, b)) && !foes(p).some(e => inBox(sw, e));
  const spots = [];
  for (const [dx, dz] of [[0, 0], [1, 0], [-1, 0], [0, 1], [0, -1]]) spots.push([sw.x + dx * 80, sw.z + dz * 80]);
  for (const r of [256, 384]) for (const [dx, dz] of [[1, 0], [-1, 0], [0, 1], [0, -1], [1, 1], [-1, -1], [1, -1], [-1, 1]])
    spots.push([sw.x + dx * r, sw.z + dz * r]);
  const scene = p.scene;
  const target = () => foes(p).sort((a, b) => dist(a, sw) - dist(b, sw))[0] ?? null;
  const lead = function* (spot) {
    const at = { x: spot[0], z: spot[1] };
    for (let leg = 0; leg < 16 && p.scene === scene; leg++) {
      const t = target();
      if (!t) return false;
      if (dist(t, p.position) > 2 * gap) {
        // Lost (or never had) its attention: walk up to it.
        yield* p.navigate([t.x, t.z], { frames: 600, avoidEnemies: false,
          stopIf: () => !target() || dist(target(), p.position) < draw });
        continue;
      }
      if (dist(p.position, at) <= 64) return true;
      yield* p.navigate(spot, { frames: 600, avoidEnemies: false, stopIf: () => !target() || dist(target(), p.position) > gap });
      if (dist(p.position, at) <= 64) return true;
      yield* p.until(q => !target() || dist(target(), q.position) < draw, 240);
    }
    return dist(p.position, at) <= 96;
  };
  const attempt = function* (spot) {
    if (!(yield* lead(spot)) || p.scene !== scene) return false;
    const r = yield* lookaheadFight(p, { target, done: downedOn, frames, horizon, commit: true, attackHorizon: Math.max(horizon, 90),
      // Hold the spot: step back to it when the fight drew Django away.
      approach: q => Math.hypot(q.position.x - spot[0], q.position.z - spot[1]) > 48 ? toward(q.position, { x: spot[0], z: spot[1] }) : null,
      escape: { legs: [8, 16] } });
    if (!r.done || p.scene !== scene) return false;
    return yield* then();
  };
  let best = null;
  for (const spot of spots) {
    p.checkpoint('switch-lure');
    const d0 = damage(), f0 = p.frame;
    const ok = yield* attempt(spot);
    const result = { spot, ok, damage: damage() - d0, frames: p.frame - f0, life: p.life };
    p.rewind('switch-lure');
    log({ lure: result });
    if (ok && (!best || result.damage < best.damage)) best = result;
    if (best && best.damage === 0) break;
  }
  if (!best) return { done: false };
  const ok = yield* attempt(best.spot);
  return { done: ok, ...best };
}
