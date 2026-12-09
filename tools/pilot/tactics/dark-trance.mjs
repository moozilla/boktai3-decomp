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

// transformWhenSafe with a move first: Django cannot move for the whole
// transformation, so against an enemy whose attack reaches far (3466's Earth
// Armor: a ground wave about 340 units out, 90 frames long) "transform here"
// is rarely clean, and the 8-frame lookahead between tries can drift into the
// wave. Trial walking each of the eight directions for 0..96 frames, then the
// transformation; play the shortest move after which it takes no damage and
// touches no attack volume. Returns true in Dark Trance.
const MOVES = ['down+right', 'down', 'down+left', 'left', 'up+left', 'up', 'up+right', 'right'];
export function* transformAfterMove(p, { frames = 1200, horizon = 60, settle = 110, lengths = [0, 16, 32, 48, 72, 96] } = {}) {
  const player = () => p.observe().player;
  if (player()?.actionMode === 1) return true;
  if (!(yield* p.selectAbility(2))) return false;
  const end = p.frame + frames;
  while (p.frame < end) {
    if (player()?.tranceGauge >= 1000) {
      let pick = null;
      for (const n of lengths) {
        for (const key of n ? MOVES : [0]) {
          p.checkpoint('transform');
          const before = measure(p);
          if (n) yield* p.hold(key, n);
          yield* p.hold('l', 2);
          yield* p.wait(settle);
          const safe = measure(p) === before && player()?.actionMode === 1;
          p.rewind('transform');
          if (safe) { pick = { key, n }; break; }
        }
        if (pick) break;
      }
      if (pick) {
        if (pick.n) yield* p.hold(pick.key, pick.n);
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
