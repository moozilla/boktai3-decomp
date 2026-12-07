import { bag, openShop, stall, toMerchantRoom, waitForField } from '../tactics/white-forest-merchant.mjs';

// Bank 0032 (story 110) on the unchanged battery with the cartridge clock at 21:00: after
// dark the White Forest merchant room 4142 has the traveling merchant instead of
// GariGari-kun (tactics/white-forest-merchant.mjs). Make room in the full bag with an
// energy item (12), talk to him ("What do you want? Buy / Talk"), Buy opens scene 1811 with
// Shop_CreateTravelingMerchant, buy the first item on his list, and leave.
// Reviewed: the consumable bag (observer consumable-bag-v1) on arrival, after the energy
// item and after the purchase.
export default {
  id: 'white-forest-traveling-merchant',
  title: 'White Forest - the traveling merchant after dark',
  save: 'build/saves/0032.sav',
  rawBattery: true,
  time: '2025-11-13T21:00:00Z',
  *play(p) {
    yield* p.continueSave();
    if (!(yield* waitForField(p, 60)) || p.scene !== 4217 || p.story !== 110) return false;
    p.beginSegment();
    p.review('observer', { observer: 'consumable-bag-v1', ...bag(p) });
    const L = p.lib;
    p.caption('Full bag: drink an energy item');
    if (!(yield* p.useItem(12)) || L.bags().items.length !== 15) return false;
    yield* waitForField(p, 20);
    if (!(yield* toMerchantRoom(p)) || stall(p) !== 23) return false;
    p.review('observer', { observer: 'consumable-bag-v1', ...bag(p) });
    p.caption('The traveling merchant: Buy');
    if (!(yield* openShop(p)) || p.scene !== 1811) return false;
    yield* p.wait(20);
    for (let i = 0; i < 4 && L.bags().items.length === 15; i++) {
      yield* p.hold('a', 2);
      yield* p.wait(50);
    }
    if (L.bags().items.length !== 16) return false;
    yield* L.leaveShop();
    if (!(yield* waitForField(p, 40)) || p.scene !== 4142) return false;
    yield* p.wait(30);
    p.caption(`Bought item ${L.bags().items[8]}`);
    p.review('observer', { observer: 'consumable-bag-v1', ...bag(p) });
    return true;
  },
};
