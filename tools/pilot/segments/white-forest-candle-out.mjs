import { waitForField } from '../tactics/white-forest-merchant.mjs';
import { lightBreakable } from '../story.mjs';

// Bank 0032 (story 110, scene 4217) on the unchanged battery. 4217 CD22 -> 4192 CD24 -> 4205
// CD23 -> 4212. From story 110 the room's candlestick (proc 4210 -> 1172, id 0x125a) stands
// unlit (state 1, do-nothing script 0x35c, timeout -1). A Flame shot lights it
// (LightFixture_OnHit state 1 + reaction flag 4 -> LightFixture_React, then idle state 2); a
// Frost shot (reaction flag 8) in state 2 puts it out: LightFixture_Activate (state 4) runs
// the script, bursts, and after 10 frames returns it to state 1.
// Reviewed: observer light-fixture-state-v1 (the first slot's state, entered flag, flash
// and counter) unlit on arrival, lit, back to unlit after the Frost shot and 60 frames later.
const OBSERVER = 'light-fixture-state-v1';
const MANAGER = 0x02000034;

function* cross(p, door, scene) {
  yield* p.navigate(door, { frames: 1500, eventWait: 40 });
  yield* waitForField(p, 25);
  return p.scene === scene;
}

export default {
  id: 'white-forest-candle-out',
  title: 'White Forest 4212 - light the candlestick with Flame, put it out with Frost',
  save: 'build/saves/0032.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    if (!(yield* waitForField(p, 60)) || p.scene !== 4217 || p.story !== 110) return false;
    p.beginSegment();
    for (const [door, scene] of [['CD22', 4192], ['CD24', 4205], ['CD23', 4212]])
      if (!(yield* cross(p, door, scene))) return false;
    const slot = () => p.u32(p.u32(MANAGER) + 0x1c);
    const fields = () => {
      const s = slot();
      return { observer: OBSERVER, scene: p.scene, active: p.u16(s) & 0xff, state: p.u16(s + 2) & 0xff,
        entered: p.u16(s + 4) & 0xff, flash: p.u16(s + 4) >> 8, counter: p.u32(s + 0xc) };
    };
    function* sample() {
      const f = fields();
      const tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.hold(0, 1);
      p.review('observer', f);
      return f;
    }
    const candle = () => p.lib.breakables()[0];
    const c = candle();
    if (!c || c.id !== 0x125a || c.state !== 1) return false;
    yield* sample();
    const lenses = p.lib.bags().lenses;
    if (!lenses.includes(2) || !lenses.includes(3)) return false;
    p.caption('Light the candlestick with the Flame lens');
    const log = x => console.error(JSON.stringify(x));
    if (!(yield* lightBreakable(p, candle(), { id: 2, name: 'FLAME' }, { log })).lit) return false;
    if (!(yield* p.until(() => candle().state === 2, 120))) return false;
    yield* p.wait(20);
    yield* sample();
    p.caption('Put it out with the Frost lens');
    if (!(yield* lightBreakable(p, candle(), { id: 3, name: 'FROST' }, { log })).lit) return false;
    if (!(yield* p.until(() => candle().state === 1, 120))) return false;
    const out = yield* sample();
    yield* p.wait(60);
    yield* sample();
    return out.state === 1;
  },
};
