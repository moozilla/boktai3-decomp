import { toward } from '../pilot.mjs';
import { lookaheadFight } from './lookahead.mjs';

export const ivies = p => p.observe().enemies.filter(e => e.kind === 'Ivy');
export const nearestIvy = p => {
  const q = p.position;
  return ivies(p).sort((a, b) => Math.hypot(a.x - q.x, a.z - q.z) - Math.hypot(b.x - q.x, b.z - q.z))[0];
};

const locked = p => {
  const room = p.observe();
  return room.dialogue.open || Boolean(room.player?.flags & 0x40000);
};

export function* takeControl(p, ready = () => true, limit = 300) {
  for (let i = 0; i < limit; i++) {
    const room = p.observe();
    if (room.dialogue.open) { yield* p.tap('a', 12); continue; }
    if (ready(p) && room.player?.x && !(room.player.flags & 0x40000)) return true;
    yield* p.wait(8);
  }
  return false;
}

// An Ivy brought to zero by an attack without the reaction flag 0x10
// revives after 20 frames at full health (Ivy defeat state in
// src/monsters/ivy/ivy.c). Sword cuts never set it; Gun Del Sol shots
// with the Sol or Flame lens do. The room is indoors, so the gun's solar
// energy (180, 6 a shot) does not refill: cut each Ivy down with the
// sword while a cut cannot finish it, then finish it with the gun. Every
// attack is taken only when a trial shows it landing with no reply.
const CUT = 45;

export function* clearIvy(p, frames = 3600) {
  const end = p.frame + frames;
  while (p.frame < end && ivies(p).length) {
    if (locked(p)) { yield* takeControl(p, () => true, 40); continue; }
    const id = nearestIvy(p).id;
    const ivy = q => ivies(q).find(e => e.id === id);
    const finish = ivy(p).life <= CUT;
    const gun = p.observe().player.weapon.kind === 'gun';
    if (finish !== gun && !(yield* p.quickChange({ gun: finish })).done) return false;
    yield* lookaheadFight(p, {
      target: ivy, done: q => !ivy(q) || locked(q) || (!finish && ivy(q).life <= CUT),
      frames: Math.min(400, end - p.frame), horizon: 60, commit: true, shotWait: 30,
      seek: { after: 30, frames: [16, 48, 96] },
      gunReady: q => !finish || q.observe().player.energy >= 12,
      approach: q => {
        const a = ivy(q);
        return a && Math.hypot(a.x - q.position.x, a.z - q.position.z) > (finish ? 400 : 120) ? toward(q.position, a) : null;
      },
    });
  }
  return !ivies(p).length;
}
