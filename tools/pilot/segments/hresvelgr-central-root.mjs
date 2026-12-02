import rescue from './hresvelgr-first-gust.mjs';
import { punishFromCentralRoot } from '../tactics/hresvelgr.mjs';

export default {
  id: 'hresvelgr-central-root',
  title: 'Hresvelgr - Solar Root opening',
  save: rescue.save,
  witnesses: [
    ...rescue.witnesses,
    { name: 'central root hits, life and state', address: 0x02000258, offset: 0x384, size: 12 },
  ],
  *play(p) {
    if (!(yield* rescue.play(p))) return false;
    p.beginSegment();
    p.beginFight('Hresvelgr - Solar Root opening');
    const hit = yield* punishFromCentralRoot(p);
    p.endFight(hit);
    return hit;
  },
};
