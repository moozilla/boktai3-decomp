import { toward } from '../pilot.mjs';
import { lookaheadFight } from './lookahead.mjs';

export const ironArmor = p => p.observe().enemies.find(e => e.kind === 'Armor' && e.type === 1);

const locked = p => {
  const room = p.observe();
  return room.dialogue.open || Boolean(room.player?.flags & 0x40000);
};

// Advance any message, then wait for control once `ready` holds.
export function* takeControl(p, ready, limit = 400) {
  for (let i = 0; i < limit; i++) {
    const room = p.observe();
    if (room.dialogue.open) { yield* p.tap('a', 12); continue; }
    if (ready(p) && room.player?.x && !(room.player.flags & 0x40000)) return true;
    yield* p.wait(8);
  }
  return false;
}

// Bank 0010 waits in 3091. The terrain route finder has no path here, but
// the corridor along x 1152 runs straight to CD23 and the Iron Armor hall.
export function* enterIronArmorHall(p) {
  for (let i = 0; i < 200 && p.scene === 3091; i++) {
    if (p.observe().dialogue.open) { yield* p.tap('a', 12); continue; }
    yield* p.walkTo(1152, 300, { frames: 6 });
  }
  return p.scene === 3095 && (yield* takeControl(p, q => ironArmor(q), 100));
}

// Kind 1 (Armor_SelectTimedAttack) walks in, guards while Django stands
// on its axis within a cell, and charges along the axis when it is
// lined up farther away. The sword lookahead swings only when a trial
// connects and keeps the verified neutral follow-through, closes in while
// standing is safe, and steps off the guarded axis when nothing lands.
// At half life the game stops the fight to teach Dark Trance.
export function* swordUntilLesson(p, frames = 3000) {
  const end = p.frame + frames;
  while (p.frame < end && ironArmor(p) && !locked(p)) {
    yield* lookaheadFight(p, {
      target: ironArmor, done: q => !ironArmor(q) || locked(q), frames: 200, horizon: 60, commit: true,
      seek: { after: 60, frames: 12 },
      approach: q => {
        const a = ironArmor(q);
        return a && Math.hypot(a.x - q.position.x, a.z - q.position.z) > 200 ? toward(q.position, a) : null;
      },
    });
  }
  return locked(p);
}

// Dark Fang (B in Dark Trance) homes on the nearest target; tapping B
// while it bites takes another bite.
function* fang(p, key) {
  yield* p.hold(key, 1);
  yield* p.hold('b', 2);
  for (let i = 0; i < 30; i++) {
    const q = p.observe().player;
    if (q?.mode !== 12) break;
    yield* p.hold(q.phase === 2 ? 'b' : 0, 2);
    yield* p.wait(4);
  }
}

// The lesson leaves Django as Black Django (action mode 1) with a full
// TRC gauge, so B is already Dark Fang; no transformation is needed.
export function* darkTranceFinish(p, frames = 1500) {
  if (p.observe().player?.actionMode !== 1) return false;
  const fight = yield* lookaheadFight(p, {
    target: ironArmor, done: q => !ironArmor(q) || locked(q), frames, horizon: 40, shotWait: 20,
    tolerance: Infinity, commit: true, attack: fang,
  });
  return fight.done;
}
