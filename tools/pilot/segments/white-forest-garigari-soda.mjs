import { bag, openShop, stall, toMerchantRoom, useSlot, waitForField } from '../tactics/white-forest-merchant.mjs';

// Bank 0032 (story 110) on the unchanged battery, at the fixed daytime clock (12:00): the
// White Forest merchant room 4142 has GariGari-kun's stall (tactics/white-forest-merchant.mjs).
// The bag is full (16 items), so first drink an energy item (12, usable while energy is
// below its maximum; life is left below its maximum on purpose, since the ice pop is a
// life item, use condition 2). Buy a GariGari Soda (item 10) in the stall (scene 1811,
// Shop_CreateGariGariKunStall), then eat it from the pause item page (action kind 16:
// SceneHud_BeginSelectedActionTransfer, InventoryGrid_BeginNumberPhase,
// SceneHud_BeginRandomActionReturn), which turns its slot into a stick:
// Inventory_RollIcePopStick gives the Winner Stick (31) on 2 in 100 draws, else 30.
// Reviewed: the consumable bag (observer consumable-bag-v1, GameState +0xA0..+0xBF) on
// arrival, after the purchase and after eating.
export default {
  id: 'white-forest-garigari-soda',
  title: 'White Forest - buy and eat a GariGari Soda at the merchant room',
  save: 'build/saves/0032.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    if (!(yield* waitForField(p, 60)) || p.scene !== 4217 || p.story !== 110) return false;
    p.beginSegment();
    p.review('observer', { observer: 'consumable-bag-v1', ...bag(p) });
    const L = p.lib;
    p.caption('Full bag: drink an energy item');
    if (!(yield* p.useItem(12)) || L.bags().items.length !== 15) return false;
    yield* waitForField(p, 20);
    if (p.life >= p.status().player.maxLife) return false;
    if (!(yield* toMerchantRoom(p)) || stall(p) !== 14) return false;
    p.caption('GariGari-kun: buy a GariGari Soda');
    if (!(yield* openShop(p)) || p.scene !== 1811) return false;
    yield* p.wait(20);
    for (let i = 0; i < 4 && !L.bags().items.includes(10); i++) {
      yield* p.hold('a', 2);
      yield* p.wait(50);
    }
    if (!L.bags().items.includes(10)) return false;
    yield* L.leaveShop();
    if (!(yield* waitForField(p, 40)) || p.scene !== 4142) return false;
    yield* p.wait(30);
    p.review('observer', { observer: 'consumable-bag-v1', ...bag(p) });
    p.caption('Eat it');
    const slot = L.bags().items.indexOf(10);
    if (!(yield* useSlot(p, slot))) return false;
    yield* waitForField(p, 20);
    yield* p.wait(30);
    const stick = L.bags().items[slot];
    p.caption(`The stick: item ${stick}`);
    p.review('observer', { observer: 'consumable-bag-v1', ...bag(p) });
    return stick === 30 || stick === 31;
  },
};
