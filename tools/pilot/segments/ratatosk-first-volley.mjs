import { clearFirstVolley } from '../tactics/ratatosk.mjs';

export default {
  id: 'ratatosk-first-volley',
  title: 'Ratatosk - punish the first volley',
  save: 'build/saves/0065.sav',
  witnesses: [
    { name: 'Ratatosk life', address: 0x020000c8, offset: 0x94, size: 2 },
    { name: 'Ratatosk phase', address: 0x020000c8, offset: 0xae, size: 1 },
    { name: 'Ratatosk collider position', address: 0x020000c8, offset: 0x194, size: 6 },
  ],
  *play(p) {
    yield* p.continueSave();
    const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Ratatosk');
    if (p.scene !== 5965 || p.story !== 170 || p.life !== 372 || boss()?.life !== 4040) return false;
    p.beginSegment();
    p.beginFight('Ratatosk first volley');
    const clear = yield* clearFirstVolley(p);
    p.endFight(clear);
    if (!clear) return false;
    yield* p.wait(24);
    const score = p.summary();
    return p.scene === 5965 && p.story === 170 && p.life === 372 && p.frame - score.start <= 560 &&
      boss()?.life === 3296 && score.strikes === 6 && score.connected === 6 &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames) && !score.healingItems;
  },
};
