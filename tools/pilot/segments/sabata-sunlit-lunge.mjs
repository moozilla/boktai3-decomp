import { lureSabataThroughSun } from '../tactics/sabata.mjs';

export default {
  id: 'sabata-sunlit-lunge',
  title: 'Sabata - sunlit lunge',
  save: 'build/saves/0033.sav',
  witnesses: [{ name: 'Sabata health', address: 0x0200d824 + 0x94, size: 2 }],
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(20);
    if (p.scene !== 4233 || p.story !== 113) return false;
    p.beginSegment();
    p.beginFight('Sabata - sunlit lunge');
    const cleared = yield* lureSabataThroughSun(p);
    p.endFight(cleared);
    return cleared;
  },
};
