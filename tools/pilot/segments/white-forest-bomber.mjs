import { collectBomber, waitForControl } from '../tactics/muspell-lun.mjs';

export default {
  id: 'white-forest-bomber',
  title: 'White Forest - Bomber pickup',
  save: 'build/saves/0029.sav',
  witnesses: [
    { name: 'fire indicator toggle', address: 0x02000708, offset: 0x2b8, size: 2 },
    { name: 'owned gun frames', address: 0x02000710, offset: 0x4c0, size: 24 },
  ],
  *play(p) {
    yield* p.continueSave();
    if (p.scene !== 3865 || p.story !== 95) return false;
    p.beginSegment();
    for (const [door, destination] of [
      ['CD23', 3874], ['CD25', 3905], ['CD23', 3911], ['CD23', 3917], ['CD23', 3923],
    ]) {
      if (!(yield* waitForControl(p))) return false;
      yield* p.navigate(door, { frames: 1050, depth: 4, beam: 3, eventWait: 50 });
      if (p.scene !== destination) return false;
      yield* p.wait(22);
    }
    if (!(yield* waitForControl(p))) return false;
    yield* p.wait(1);
    p.beginFight('White Forest fire corridor');
    const escaped = yield* collectBomber(p);
    p.endFight(escaped);
    return escaped;
  },
};
