import fs from 'node:fs';

// Bank 0037 on the unchanged battery: reachability-coffin-bike-mine's controller movie (Mine
// chosen in the coach's customization menu, then the Pirate Island approach on the Coffin Bike)
// up to the race, then ordinary B and A play.
// 1. Hold B for 80 frames: ChargeMarker_TickHold counts the hold, shows the charge marker after
//    60 frames (ActorMarker_ShowSlot), and on the release fires the shot and hides the marker
//    (ActorMarker_HideSlot).
// 2. Drop Mines with A at pool frames 0, 60, 256 and 316 (the Mine cooldown is 60 frames, and a
//    Mine lives about 320 frames). A Mine's key is the pool frame's low byte << 8 | the rider's
//    direction, so the third Mine has the first one's key and the fourth the second one's.
//    SceneProcParticles_TestCapacity refuses a Mine when three groups of the rider's direction are
//    live; a group is one key, CallbackPool_MarkNextOfKind marking the later entries with the
//    same key. At frame 316 the first three Mines are live in two groups, so the fourth is laid.
// Reviewed: observer coffin-bike-charge-mine-v1 before, during the hold, after the shot, after
// each Mine and at the close.
const movie = JSON.parse(fs.readFileSync(new URL('../../portcov/recipes/reachability-coffin-bike-mine.json', import.meta.url)));
// Through the A after the last R (the customization menu) and the wait after it.
let cut = movie.keyRuns.length - 1;
while (cut > 0 && movie.keyRuns[cut][0] !== 256) cut--;
cut += 4;

const OBSERVER = 'coffin-bike-charge-mine-v1';
export default {
  id: 'coffin-bike-charge-and-mine-keys',
  title: 'Coffin Bike - a charged shot, then four Mines with two shared keys',
  save: 'build/saves/0037.sav',
  rawBattery: true,
  *play(p) {
    for (const [mask, count] of movie.keyRuns.slice(0, cut)) yield* p.hold(mask, count);
    const at = (base, offset, size) => {
      const pool = p.u32(base);
      if (!pool) return 0;
      return size === 1 ? p.u16(pool + offset) & 0xff : size === 2 ? p.u16(pool + offset) : p.u32(pool + offset);
    };
    const value = () => { const v = p.u16(0x0200af74); return v >= 0x8000 ? v - 0x10000 : v; };
    const fields = () => {
      const f = { observer: OBSERVER, scene: p.scene, riderValue: value(), marker0Flags: at(0x020004d8, 0x18 + 0x1c, 4),
        shot0Callback: at(0x020004c8, 0x18, 4), mineFrame: at(0x020004d0, 0x528, 4) };
      for (const n of [0, 1, 2, 3]) {
        f[`mine${n}Active`] = at(0x020004d0, 0x18 + 0xd8 * n + 0xca, 1);
        f[`mine${n}Key`] = at(0x020004d0, 0x18 + 0xd8 * n + 0xcc, 2);
      }
      return f;
    };
    // The observer reads at the input poll, before that frame's update: the state after this
    // frame is what the next poll sees.
    function* sample(keys = 0) {
      const f = fields();
      const tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.hold(keys, 1);
      p.review('observer', f);
    }
    if (!p.u32(0x020004d8) || p.u32(0x020004d0)) return false;
    yield* sample();

    p.caption('Hold B: the charge marker shows after 60 frames');
    yield* p.hold('b', 70);
    if (at(0x020004d8, 0x18 + 0x1c, 4) & 1) return false;
    yield* sample('b');
    yield* p.hold('b', 9);
    p.caption('Release: the shot fires and the marker hides');
    yield* p.wait(1);
    if (!(at(0x020004d8, 0x18 + 0x1c, 4) & 1) || !at(0x020004c8, 0x18, 4)) return false;
    yield* sample();
    yield* p.wait(60);

    p.caption('Mines at pool frames 0, 60, 256 and 316');
    const start = p.frame;
    for (const [n, offset] of [[0, 0], [1, 60], [2, 256], [3, 316]]) {
      yield* p.wait(start + offset - p.frame);
      yield* p.hold('a', 2);
      if (!at(0x020004d0, 0x18 + 0xd8 * n + 0xca, 1)) return false;
      yield* sample();
    }
    const keys = [0, 1, 2, 3].map(n => at(0x020004d0, 0x18 + 0xd8 * n + 0xcc, 2));
    if (keys[0] !== keys[2] || keys[1] !== keys[3] || keys[0] === keys[1]) return false;
    yield* p.wait(30);
    yield* sample();
    return true;
  },
};
