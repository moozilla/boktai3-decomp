import { untilControl } from '../story.mjs';
import { ride } from '../segments/vanargand-head-chase.mjs';

// The coffin bike out of the Ancient Tree: story 64 -> 65 (scene 6278).
//
// Read from the game and probed (notes/pilot-continuous_2026-12-07.md "The
// coffin bike, 6278"):
// * From the world map (2569) hub entry 3 goes to 6278 while progress < 65.
//   Proc 6278/6279 runs a CoffinBike (proc 1277) on an auto-scrolling course;
//   shared_6269 sets story 65 at its end.
// * The bike moves on its own (x about 200 per 60 frames); down/up steer
//   across the lanes (z), left/right and L/R change the speed. Obstacles take
//   35-70 of the bike's 360 HP (bike + 0x74); at 0 it is a game over (the
//   first beat.mjs run, which only pressed buttons to get unstuck, lost three
//   times).
// * Played with the head chase's lookahead `ride` (each lane input for 8
//   frames, then the best of six continuations over 60: least HP lost, then
//   the most ground). The segment has no field player: unscored, the bike's
//   HP lost is logged and reported.
//
//   node tools/pilot/continuous.mjs play tools/pilot/continuous/bike.mjs
const HUB_ENTRY = 3;
const bikeTask = p => { const t = p.tasks().find(t => !t.dead && t.update === 'CoffinBike_UpdateTask'); return t ? Number(t.task) : 0; };

export default {
  id: 'coffin-bike-65',
  title: 'The coffin bike out of the Ancient Tree (story 65)',
  unscored: true,
  *play(p) {
    const log = e => process.stderr.write(JSON.stringify({ f: p.frame, ...e }) + '\n');
    if (!(yield* untilControl(p, { log }))) return false;
    if (p.scene !== 2569 || p.story !== 64 || !p.lib.hub()?.ready) return false;
    p.caption('To the Ancient Tree road: the coffin bike');
    if (!(yield* p.lib.chooseHub(HUB_ENTRY)).done) return false;
    for (let i = 0; i < 400 && !bikeTask(p); i++) { if (p.observe().dialogue.open) yield* p.tap('a', 6); else yield* p.wait(4); }
    const bike = bikeTask(p);
    if (!bike || p.scene !== 6278) return false;
    const hp = () => p.u16(bike + 0x74);
    const hp0 = hp();
    log({ bike: bike.toString(16), hp: hp0 });
    p.caption('Ride: steer around what is on the road');
    const done = q => q.story >= 65 || q.scene !== 6278 || !bikeTask(q) || q.observe().dialogue.open;
    let low = hp0, last = hp0;
    const watch = q => { const h = bikeTask(q) ? hp() : last; if (h < last) log({ bikeHit: last - h, hp: h, x: (q.u32(bike + 0x28) | 0) >> 12 }); last = h; low = Math.min(low, h); return done(q); };
    yield* ride(p, { frames: 20000, done: watch });
    log({ rode: p.frame, scene: p.scene, story: p.story, lowestHp: low, bikeTask: Boolean(bikeTask(p)) });
    if (!(yield* untilControl(p, { log }))) return false;
    log({ end: p.scene, story: p.story, life: p.life });
    return p.story >= 65;
  },
};
