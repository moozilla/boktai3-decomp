import first from './vanargand-first-break.mjs';
import { disableLeftClaw } from '../tactics/vanargand.mjs';

export default {
  id: 'vanargand-left-claw',
  title: 'Vanargand - step around the grab',
  save: first.save,
  witnesses: first.witnesses.concat([
    { name: 'Vanargand left claw life', address: 0x02000254, offset: 0x20c, size: 2 },
    { name: 'Vanargand right claw life', address: 0x02000254, offset: 0x428, size: 2 },
    { name: 'Vanargand right claw action', address: 0x02000254, offset: 0x421, size: 1 },
    { name: 'Vanargand right claw phase', address: 0x02000254, offset: 0x418, size: 4 },
  ]),
  *play(p) {
    if (!(yield* first.play(p))) return false;
    p.beginSegment();
    p.beginFight('Vanargand left claw');
    const clear = yield* disableLeftClaw(p);
    p.endFight(clear);
    if (!clear) return false;
    yield* p.wait(20);
    const boss = p.observe().enemies.find(enemy => enemy.kind === 'Vanargand');
    const score = p.summary();
    return p.scene === 6165 && p.story === 187 && p.life === 460 && p.frame - score.start <= 335 &&
      boss?.life === 7316 && boss.mode === 1 && boss.targets.length === 1 &&
      boss.targets[0].side === 1 && boss.targets[0].life === 598 &&
      score.strikes === 7 && score.connected === 7 &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames) && !score.healingItems;
  },
};
