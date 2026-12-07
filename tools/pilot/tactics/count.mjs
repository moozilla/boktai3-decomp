import { toward } from '../pilot.mjs';
import { lookaheadFight } from './lookahead.mjs';
import { fangOptions, transformWhenSafe } from './dark-trance.mjs';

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

// The flash windup (SceneActorAnimation_UpdateFlashWindup): about 10 frames
// in, a bat layer covers the screen (BackgroundFlash_BeginAppearance) and,
// while it flickers, takes 1 life every 10 frames wherever Django stands
// (BackgroundFlash_UpdateFlickering -> PlayerContact_ApplySyntheticContact),
// until the windup ends (flashWindupFrames) or the Count is staggered. During
// the windup he carries state flag 0x100000, so each damaging hit counts toward
// his hit threshold (Count_ApplyPendingDamage; 5, the spawn's fourth health
// value); the fifth staggers him (Count_UpdateSwayReaction), which ends the
// windup and its flash. Dodging cannot help: while he winds up, the lookahead
// takes the drain as the bar (`unavoidable`) and closes in to strike.
const winding = q => /FlashWindup/.test(theCount(q)?.tell ?? '');

// The Count's script loops: follow a motion path, fire projectiles or an
// impact hazard, recoil, then a homing lunge (40 units a frame) into a
// grab (SceneActorAnimation_UpdatePlayerGrab) that pins Django and bites
// every animation loop. Once the lunge has started no step escapes it;
// it misses only when Django is far away as it begins. The first bite
// comes about 100 frames after the recoil starts, so the lookahead checks
// every step and swing over 100 frames.
//
// options.trance: a Django whose sword is too weak to finish the Count before
// his flash windup (the continuous run's level-6 Django needs 30 strikes)
// turns Black Django when the trance gauge is full and bites with Dark Fang
// (tactics/dark-trance.mjs).
export function* defeatCount(p, frames = 2400, { trance = false } = {}) {
  const end = p.frame + frames;
  const black = () => p.observe().player?.actionMode === 1;
  while (p.frame < end && theCount(p)) {
    if (locked(p)) {
      if (p.observe().dialogue.open) yield* p.tap('a', 12);
      else yield* p.wait(8);
      continue;
    }
    if (trance && !black() && p.observe().player?.tranceGauge >= 1000)
      yield* transformWhenSafe(p, { frames: 60, horizon: 100 });
    yield* lookaheadFight(p, {
      ...(trance && black() ? fangOptions : {}),
      target: theCount, done: q => !theCount(q) || locked(q), frames: 200, unavoidable: winding, horizon: 100, commit: true,
      seek: { after: 60, frames: 12 },
      approach: q => {
        const c = theCount(q);
        return c && Math.hypot(c.x - q.position.x, c.z - q.position.z) > (winding(q) ? 120 : 200) ? toward(q.position, c) : null;
      },
    });
  }
  return !theCount(p);
}
