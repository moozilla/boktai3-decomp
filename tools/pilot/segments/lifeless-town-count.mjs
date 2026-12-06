import { defeatCount, enterCountArena, takeControl, theCount } from '../tactics/count.mjs';

const COUNT = 0x0200d9a4;

export default {
  id: 'lifeless-town-count',
  title: 'Lifeless Town - the Count without a bite',
  save: 'build/saves/0013.sav',
  clipRanges: [[6200, 7900]],
  witnesses: [
    { name: 'Count life', address: COUNT + 0x94, size: 2 },
    { name: 'Count position', address: COUNT + 0x54, size: 4 },
    { name: 'Count action state', address: COUNT + 0xab, size: 1 },
  ],
  *play(p) {
    yield* p.continueSave();
    if (!(yield* takeControl(p, q => q.scene === 3238))) return false;
    if (p.story !== 53 || p.life !== 149) return false;
    p.beginSegment();
    p.review('expected', { scene: 3238, story: 53, playerLife: 149 });
    p.caption('North to the Count');
    if (!(yield* enterCountArena(p))) return false;
    const boss = theCount(p);
    if (!boss || boss.id !== COUNT || boss.life !== 503 || p.life !== 149) return false;
    p.beginFight('Count');
    p.caption('Stay out of reach when he recoils: his lunge ends in a bite');
    const done = yield* defeatCount(p);
    p.endFight(done);
    if (!done) return false;
    p.caption('The Count is beaten');
    if (!(yield* takeControl(p, q => q.story === 55, 900))) return false;
    yield* p.wait(40);
    p.review('expected', { scene: p.scene, story: 55, playerLife: p.life });
    const score = p.summary();
    return score.strikes > 0 && score.connected === score.strikes && !score.healingItems &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames);
  },
};
