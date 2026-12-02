import frost from './white-forest-frost-lens.mjs';
import { returnAcrossLava } from '../tactics/centipede.mjs';
import { crossFrostCorridor } from '../tactics/frost-corridor.mjs';
import { clearSwitchFireball } from '../tactics/fireball.mjs';
import { holdIcePlate } from '../tactics/ice-blocks.mjs';
import { waitForControl } from '../tactics/muspell-lun.mjs';

export default {
  id: 'white-forest-fireball',
  title: 'White Forest - clear the fireball',
  save: frost.save,
  witnesses: [
    { name: 'owned lenses', address: 0x02000710, offset: 0x828, size: 16 },
    { name: 'room 3955 fireball life', address: 0x0200e3a4 + 0xfc, size: 2 },
  ],
  *play(p) {
    if (!(yield* frost.play(p)) || !(yield* waitForControl(p))) return false;
    p.beginSegment();
    if (!(yield* p.equipFrame(0)).done || !(yield* p.equipLens(3)).done) return false;
    yield* p.navigate('CD22', { frames: 850, eventWait: 50 });
    if (p.scene !== 3979) return false;
    yield* p.wait(22);
    if (!(yield* waitForControl(p)) || !(yield* crossFrostCorridor(p, false))) return false;
    yield* p.wait(22);
    for (const to of [3967, 3960, 3938]) {
      if (!(yield* waitForControl(p))) return false;
      yield* p.navigate('CD22', { frames: 1100, depth: 4, beam: 3, eventWait: 55 });
      if (p.scene !== to) return false;
      yield* p.wait(22);
    }
    if (!(yield* waitForControl(p)) || !(yield* returnAcrossLava(p))) return false;
    yield* p.wait(22);
    if (!(yield* waitForControl(p)) || !(yield* holdIcePlate(p))) return false;
    yield* p.navigate('CD23', { frames: 700, eventWait: 55 });
    if (p.scene !== 3955 || p.story !== 99) return false;
    yield* p.wait(36);
    p.beginFight('Switch fireball');
    const clear = yield* clearSwitchFireball(p);
    p.endFight(clear);
    return clear;
  },
};
