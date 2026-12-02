import bomber from './white-forest-bomber.mjs';
import { waitForControl } from '../tactics/muspell-lun.mjs';
import { openTrinityWall } from '../tactics/quest-barrier.mjs';

export default {
  id: 'white-forest-trinity-wall',
  title: "White Forest - Trinity's wall",
  save: bomber.save,
  *play(p) {
    if (!(yield* bomber.play(p))) return false;
    for (const [door, destination] of [
      ['CD22', 3911], ['CD22', 3905], ['CD22', 3874], ['CD24', 3931],
    ]) {
      if (!(yield* waitForControl(p))) return false;
      yield* p.navigate(door, { frames: 1000, depth: 4, beam: 3, eventWait: 50 });
      if (p.scene !== destination) return false;
      yield* p.wait(22);
    }
    if (!(yield* waitForControl(p))) return false;
    yield* p.navigate('CD24', { frames: 300, eventWait: 50 });
    if (!(yield* waitForControl(p)) || p.story !== 97) return false;
    p.beginSegment();
    if (!(yield* openTrinityWall(p))) return false;
    if (!(yield* waitForControl(p))) return false;
    yield* p.navigate('CD24', { frames: 500, depth: 4, beam: 3, eventWait: 50 });
    if (p.scene !== 3938) return false;
    yield* p.wait(22);
    return true;
  },
};
