import wall from './white-forest-trinity-wall.mjs';
import { lavaCells } from '../tactics/centipede.mjs';
import { crossFrostCorridor } from '../tactics/frost-corridor.mjs';
import { defeatHotDog, defeatVorn } from '../tactics/frost-guardians.mjs';
import { waitForControl } from '../tactics/muspell-lun.mjs';

export default {
  id: 'white-forest-frost-lens',
  title: 'White Forest - Frost Lens guardians',
  save: wall.save,
  witnesses: [
    { name: 'owned lenses', address: 0x02000710, offset: 0x828, size: 16 },
    { name: 'Hot Dog life', address: 0x0200f424 + 0x9c, size: 2 },
    { name: 'Vorn life', address: 0x0200e184 + 0x9c, size: 2 },
  ],
  *play(p) {
    if (!(yield* wall.play(p)) || !(yield* waitForControl(p))) return false;
    yield* p.navigate('CD23', { avoidCells: lavaCells(p), frames: 1800, depth: 4, beam: 3, eventWait: 50 });
    if (p.scene !== 3960) return false;
    yield* p.wait(22);
    for (const to of [3967, 3972, 3979]) {
      if (!(yield* waitForControl(p))) return false;
      yield* p.navigate('CD23', { frames: 1000, depth: 4, beam: 3, eventWait: 50 });
      if (p.scene !== to) return false;
      yield* p.wait(22);
    }
    if (!(yield* waitForControl(p)) || !(yield* crossFrostCorridor(p, true)) ||
        !(yield* waitForControl(p))) return false;
    p.beginSegment();
    p.beginFight('Hot Dog and Vorn');
    const defeated = (yield* defeatHotDog(p)) && (yield* defeatVorn(p));
    p.endFight(defeated);
    if (!defeated) return false;
    yield* p.wait(85);
    for (let i = 0; i < 35 && p.observe().dialogue.open; i++) yield* p.tap('a', 12);
    p.caption('The guardians are down. Collect the Frost Lens');
    const ready = yield* p.navigate([1408, 1408], { frames: 450, eventWait: 55 });
    if (!ready.reached) return false;
    yield* p.interact({ x: 1408, z: 1408 });
    for (let i = 0; i < 40 && p.observe().dialogue.open; i++) yield* p.tap('a', 12);
    yield* p.wait(50);
    return p.observe().bags.lenses.includes(3);
  },
};
