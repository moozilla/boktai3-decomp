import { bag, waitForField } from '../tactics/white-forest-merchant.mjs';

// Bank 0032 (story 110) on the unchanged battery. The White Forest chest table (text#9942,
// u16 triples type, item, flag) gives tarot card 32 at entry 0 with item flag 92; rooms place
// the first untaken entry of their pair (place_random_items, proc 1131; item_flag_state,
// proc 1126). In this bank flag 92 is still clear, so room 4076 (pair 0-1) holds card 32 at
// (2112,1344), hidden until the room's enemy count clears; 4121's pair (4-5) is already
// taken, which is why the earlier slime attempt found no chest there.
// Route: 4217 CD22 -> 4192 CD22 -> 4158 CD22 -> 4136 CD23 -> 4095 CD22 -> 4066 CD23 -> 4071
// CD22 -> 4076. Defeat the tentacle, drink an energy item (the bag is full), open the chest, then use the card from the pause item
// page. Reviewed: the consumable bag (observer consumable-bag-v1) on arrival, with the card,
// and after using it.
function* cross(p, door, scene) {
  yield* p.navigate(door, { frames: 1500, eventWait: 40, allowPush: true, allowBreak: true });
  yield* waitForField(p, 25);
  return p.scene === scene;
}

export default {
  id: 'white-forest-tarot-card',
  title: 'White Forest - take tarot card 32 from the chest in 4076 and use it',
  save: 'build/saves/0032.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    if (!(yield* waitForField(p, 60)) || p.scene !== 4217 || p.story !== 110) return false;
    p.beginSegment();
    p.review('observer', { observer: 'consumable-bag-v1', ...bag(p) });
    const L = p.lib;
    for (const [door, scene] of [['CD22', 4192], ['CD22', 4158], ['CD22', 4136], ['CD23', 4095],
      ['CD22', 4066], ['CD23', 4071], ['CD22', 4076]])
      if (!(yield* cross(p, door, scene))) return false;
    p.caption('4076: defeat the tentacle; the chest appears');
    yield* L.fight({ frames: 3000 });
    if (L.enemies().some(e => e.alive)) return false;
    // The bag is full (16 items): drink an energy item (12) to free a slot.
    p.caption('Full bag: drink an energy item');
    if (!(yield* p.useItem(12)) || L.bags().items.length !== 15) return false;
    yield* waitForField(p, 20);
    const chest = p.observe().chests.find(c => c.kind === 32);
    if (!chest) return false;
    p.caption('Open the chest: tarot card 32');
    yield* L.collect(chest.x, chest.z, {});
    yield* waitForField(p, 40);
    if (!L.bags().items.includes(32)) return false;
    yield* p.wait(30);
    p.review('observer', { observer: 'consumable-bag-v1', ...bag(p) });
    p.caption('Use the card from the pause item page');
    if (!(yield* p.useItem(32))) return false;
    yield* waitForField(p, 40);
    yield* p.wait(60);
    p.review('observer', { observer: 'consumable-bag-v1', ...bag(p) });
    return !L.bags().items.includes(32);
  },
};
