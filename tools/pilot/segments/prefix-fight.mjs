import fs from 'node:fs';
import { toward } from '../pilot.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';

// A fight segment that reaches its room by replaying a committed ordinary ledger recipe's
// controller movie as recorded (on the unchanged bank battery, so the replay is the
// recipe's own play), then fights one room-registry enemy with the sword under the
// short lookahead (a swing only when a trial shows it connecting and no reply landing).
// The reviewed outcome is that enemy's room-actor row (monster category at +0x98, actor ID
// at +0x50, health) before the fight and at the close: its health lowered, or gone. The close
// reads the scene-actor registry itself (the projection's room family), not the pilot's
// living-enemy list: a defeated actor keeps its row, with health at or below zero, for a while.
//
//   export default prefixFight({ id, title, recipe: 'skeleton-3232-revival', save: '0013',
//     room: 3232, kind: 'Skeleton' });
// The registered actor's health, or null once its row has left gSceneActorRegistryNode.
function registeredLife(p, address) {
  let node = p.u32('gSceneActorRegistryNode');
  for (let n = 0; node && n < 64; n++) {
    const actor = p.u32(node + 4);
    if (!actor) break;
    if (actor === address) return p.read(address, 'struct RoomActor').health;
    node = p.u32(node);
  }
  return null;
}

export function prefixFight({ id, title, recipe, save, room, kind, frames = 3600, legs = [], pick = null,
  hits = Infinity, horizon = 40, reach = 90 }) {
  const movie = JSON.parse(fs.readFileSync(new URL(`../../portcov/recipes/${recipe}.json`, import.meta.url)));
  return {
    id, title, save: `build/saves/${save}.sav`, rawBattery: true,
    *play(p) {
      for (const [mask, count] of movie.keyRuns) {
        yield* p.hold(mask, count);
        if (p.scene === room && p.position) break;
      }
      yield* p.wait(30);
      if (p.scene !== room) return false;
      const all = () => p.observe().enemies.filter(enemy => enemy.kind === kind);
      const first = pick ? pick(all(), p) : all()[0];
      if (!first) return false;
      const address = first.id;
      const enemy = () => all().find(e => e.id === address) ?? null;
      const row = { type: p.u16(address + 0x98) & 0xff, id: p.u32(address + 0x50) };
      const review = life => p.review('actor', { scene: room, playerLife: p.life,
        roomActor: life === null ? { ...row, absent: true } : { ...row, hp: life } });
      const start = first.life;
      review(start);
      p.beginSegment();
      p.beginFight(`${kind} in ${room}`);
      p.caption(`${kind}: close in`);
      for (const [x, z] of legs) yield* p.walkTo(x, z, { frames: 240, tolerance: 30 });
      p.caption('Swing only when the swing lands and nothing lands back');
      const fight = yield* lookaheadFight(p, {
        target: () => enemy(), frames, horizon, shotWait: 24, tolerance: Infinity, commit: true,
        done: () => !enemy() || enemy().life <= 0 || p.summary().connected >= hits && hits < Infinity,
        attack: function* (q, key) { yield* q.hold(key, 1); yield* q.hold('b', 2); yield* q.wait(1); },
        approach: q => { const t = enemy(); return t && Math.hypot(t.x - q.position.x, t.z - q.position.z) > reach ? toward(q.position, t) : null; },
      });
      yield* p.wait(60);
      const end = enemy();
      p.endFight(Boolean(fight.done));
      if (!fight.done || (end && end.life >= start) || p.life <= 0) return false;
      review(registeredLife(p, address));
      return true;
    },
  };
}
