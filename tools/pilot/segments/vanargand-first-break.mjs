import { breakOpening } from '../tactics/vanargand.mjs';

export default {
  id: 'vanargand-first-break',
  title: 'Vanargand - break the opening guard',
  save: 'build/saves/0070.sav',
  witnesses: [
    { name: 'Vanargand life', address: 0x02000250, offset: 0x94, size: 2 },
    { name: 'Vanargand state', address: 0x02000250, offset: 0xab, size: 1 },
    { name: 'Vanargand mode', address: 0x02000250, offset: 0x5c2, size: 2 },
    { name: 'Vanargand central breaks', address: 0x02000250, offset: 0x502, size: 2 },
  ],
  *play(p) {
    yield* p.continueSave();
    const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Vanargand');
    if (p.scene !== 6165 || p.story !== 187 || p.life !== 460 || boss()?.life !== 8004) return false;
    p.beginSegment();
    p.beginFight('Vanargand first break');
    const clear = yield* breakOpening(p);
    p.endFight(clear);
    if (!clear) return false;
    yield* p.wait(16);
    const score = p.summary();
    const enemy = boss();
    return p.scene === 6165 && p.story === 187 && p.life === 460 && p.frame - score.start <= 260 &&
      enemy?.life === 7316 && enemy.mode === 1 && enemy.breaks === 1 &&
      enemy.targets.filter(part => part.active).length === 2 && score.strikes === 4 && score.connected === 4 &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames) && !score.healingItems;
  },
};
