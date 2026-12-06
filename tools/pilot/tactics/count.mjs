import { toward } from '../pilot.mjs';
import { lookaheadFight } from './lookahead.mjs';

export const theCount = p => p.observe().enemies.find(e => e.kind === 'Vampire');

const locked = p => {
  const room = p.observe();
  return room.dialogue.open || Boolean(room.player?.flags & 0x40000);
};

export function* takeControl(p, ready, limit = 400) {
  for (let i = 0; i < limit; i++) {
    const room = p.observe();
    if (room.dialogue.open) { yield* p.tap('a', 12); continue; }
    if (ready(p) && room.player?.x && !(room.player.flags & 0x40000)) return true;
    yield* p.wait(8);
  }
  return false;
}

// Bank 0013 waits in 3238; CD23 leads through the Count's introduction
// in 3243 to the arena, 3247.
export function* enterCountArena(p) {
  for (let i = 0; i < 100 && p.scene === 3238; i++) {
    if (p.observe().dialogue.open) { yield* p.tap('a', 12); continue; }
    yield* p.walkTo(896, 300, { frames: 10 });
  }
  return (yield* takeControl(p, q => q.scene === 3247 && theCount(q))) && p.scene === 3247;
}

// The Count's script loops: follow a motion path, fire projectiles or an
// impact hazard, recoil, then a homing lunge (40 units a frame) into a
// grab (SceneActorAnimation_UpdatePlayerGrab) that pins Django and bites
// every animation loop. Once the lunge has started no step escapes it;
// it misses only when Django is far away as it begins. The first bite
// comes about 100 frames after the recoil starts, so the lookahead checks
// every step and swing over 100 frames.
export function* defeatCount(p, frames = 2400) {
  const end = p.frame + frames;
  while (p.frame < end && theCount(p)) {
    if (locked(p)) {
      if (p.observe().dialogue.open) yield* p.tap('a', 12);
      else yield* p.wait(8);
      continue;
    }
    yield* lookaheadFight(p, {
      target: theCount, done: q => !theCount(q) || locked(q), frames: 200, horizon: 100, commit: true,
      seek: { after: 60, frames: 12 },
      approach: q => {
        const c = theCount(q);
        return c && Math.hypot(c.x - q.position.x, c.z - q.position.z) > 200 ? toward(q.position, c) : null;
      },
    });
  }
  return !theCount(p);
}
