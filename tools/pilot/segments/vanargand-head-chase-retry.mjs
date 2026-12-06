// Bank 0071: let the head destroy the coffin bike once, pay the dark loan's
// 100 sol on the game over screen (Yes), then outrun the head on the rerun.
import { bankContinue, chaseStart, ride } from './vanargand-head-chase.mjs';

const course = 29440;
const live = (p, name) => p.tasks().some(t => !t.dead && t.update === name);
const bikeTask = p => Number(p.tasks().find(t => !t.dead && t.update === 'CoffinBike_UpdateTask')?.task ?? 0);

export default {
  id: 'vanargand-head-chase-retry',
  title: 'Worst ending - lose the bike once, continue on the dark loan, outrun the head',
  save: 'build/saves/0071.sav',
  rawBattery: true,
  *play(p) {
    yield* bankContinue(p);
    if (p.scene !== 6322 || p.story !== 189) return false;
    p.review('expected', { scene: 6322, story: 189 });
    if (!(yield* chaseStart(p))) return false;
    p.caption('Ride straight on and let the head catch the bike');
    const first = bikeTask(p);
    if (!(yield* p.until(q => q.u16(first + 0x74) === 0, 3000))) return false;
    console.log('destroyed', p.frame);
    yield* p.wait(300);
    yield* p.screenshot('prompt.png');
    p.caption('Pay the dark loan and continue');
    yield* p.hold('a', 4);
    yield* p.wait(120);
    yield* p.screenshot('after.png');
    if (!(yield* chaseStart(p))) return false;
    console.log('rerun', p.frame);
    const bike = bikeTask(p);
    const won = yield* ride(p, { done: q => q.scene !== 6322 || ((q.u32(bike + 0x28) | 0) >> 12) > course + 64 });
    console.log('ride', won, p.frame, p.scene, (p.u32(bike + 0x28) | 0) >> 12, p.u16(bike + 0x74));
    if (!won) return false;
    if (!(yield* p.until(q => q.scene !== 6322, 900))) return false;
    yield* p.wait(60);
    p.review('expected', { scene: p.scene, story: p.story });
    return true;
  },
};
