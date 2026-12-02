import { clearPirateSlimes } from '../tactics/pirate-slimes.mjs';

export default {
  id: 'pirate-island-coffin',
  title: 'Pirate Island - clear the coffin route',
  save: 'build/saves/0047.sav',
  witnesses: [
    { name: 'north Slime life', address: 0x0200e854 + 0x9c, size: 2 },
    { name: 'middle Slime life', address: 0x0200fc74 + 0x9c, size: 2 },
    { name: 'south Slime life', address: 0x0200f7c4 + 0x9c, size: 2 },
    { name: 'split Slime life', address: 0x020110e4 + 0x9c, size: 2 },
    { name: 'coffin position', address: 0x02000488, offset: 0x50, size: 6 },
    { name: 'coffin life', address: 0x02000488, offset: 0x40c, size: 2 },
    { name: 'coffin grip', address: 0x02000488, offset: 0x3f8, size: 2 },
  ],
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(20);
    const start = p.observe();
    if (p.scene !== 4587 || p.story !== 146 || p.life !== 340 || start.player?.weapon.sword !== 19 ||
        start.enemies.filter(e => e.kind === 'Slime' && e.life === 133).length !== 3) return false;
    p.beginSegment();
    p.beginFight('Pirate Island coffin guards');
    const clear = yield* clearPirateSlimes(p);
    p.endFight(clear);
    if (!clear || !(yield* p.walkTo(1290, 1920, { frames: 100, tolerance: 18 }))) return false;
    const intact = coffin => coffin?.life === 1200 && coffin.life === coffin.maxLife;
    const coffin = p.observe().coffin;
    if (!intact(coffin)) return false;
    yield* p.face(coffin);
    yield* p.drag(0, 3);
    p.caption('Grip from the east to clear the corner');
    for (const target of [[1440, 2100], [1450, 2615], [1150, 2720]]) {
      if (!p.observe().coffin?.attached) return false;
      const step = yield* p.dragTo(target, { tolerance: 26, frames: 210 });
      if (!step.reached || p.scene !== 4587 || !intact(p.observe().coffin)) return false;
    }
    p.caption('Turn onto the narrow ramp and take CD22');
    const exit = yield* p.dragTo('CD22', { tolerance: 26, frames: 160 });
    if (!exit.reached || p.scene !== 4579) return false;
    yield* p.wait(35);
    const arrived = p.observe().coffin;
    if (p.life !== 340 || !arrived?.attached || !intact(arrived)) return false;
    p.caption('Across with all 1,200 coffin HP and all 340 life');
    yield* p.wait(36);
    const end = p.observe().coffin, score = p.summary();
    return p.scene === 4579 && p.story === 146 && p.life === 340 && end?.attached && intact(end) &&
      p.frame - score.start <= 600 && score.strikes === 7 && score.connected === 7 &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames) && !score.healingItems;
  },
};
