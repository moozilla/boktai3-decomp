// Dark Trance (ability 2): L turns Django into Black Django when the trance
// gauge is full, a 90-frame transformation in which he cannot move. B is then
// Dark Fang, which homes on the nearest registered target and bites through
// `PlayerGrab_Hit`; a scene actor's bite runs its damage callback
// (`SceneActors_ApplyDamage`), which plain sword hits never reach.
import { lookaheadFight } from './lookahead.mjs';

function measure(p) {
  const s = p.summary();
  return s.rooms.reduce((t, r) => t + r.damage, 0) * 1000 + s.attackAreaFrames;
}

// Transform only when a trial of the whole transformation (and 20 frames
// after it) takes no damage and touches no attack volume; otherwise keep
// clear with the lookahead for a few frames and try again.
export function* transformWhenSafe(p, { frames = 1200, horizon = 60, settle = 110 } = {}) {
  const player = () => p.observe().player;
  if (player()?.actionMode === 1) return true;
  if (!(yield* p.selectAbility(2))) return false;
  const end = p.frame + frames;
  while (p.frame < end) {
    if (player()?.tranceGauge >= 1000) {
      p.checkpoint('transform');
      const before = measure(p);
      yield* p.hold('l', 2);
      yield* p.wait(settle);
      const safe = measure(p) === before && player()?.actionMode === 1;
      p.rewind('transform');
      if (safe) {
        yield* p.hold('l', 2);
        yield* p.wait(settle);
        return player()?.actionMode === 1;
      }
    }
    yield* lookaheadFight(p, { target: () => null, done: () => false, frames: 8, horizon });
  }
  return false;
}

// One Dark Fang: face, press B, and tap B again on each bite (phase 2).
export function* fang(p, key) {
  yield* p.hold(key, 1);
  yield* p.hold('b', 2);
  for (let i = 0; i < 30; i++) {
    const q = p.observe().player;
    if (q?.mode !== 12) break;
    yield* p.hold(q.phase === 2 ? 'b' : 0, 2);
    yield* p.wait(4);
  }
}

export const fangOptions = { attack: fang, shotWait: 20, tolerance: Infinity, commit: true };
