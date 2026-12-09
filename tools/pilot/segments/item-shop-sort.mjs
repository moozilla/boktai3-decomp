// Bank 0017 (story 64) on the unchanged battery: Continue opens the San Miguel town
// map; pick the item shop (R twice), walk to the counter and talk to Lita, as in
// item-shop-move-and-discard. In the shop, the move icon swaps the first and fourth bag
// items, then the sort icon (third in the mode column, Shop_BeginExitConfirmation) asks
// whether to sort and Yes (Shop_TickResetConfirmation) sorts the bag
// (Inventory_SortConsumables): the first item goes back to the front and the sixth slot
// changes (bank 0017: 3 1 1 1 13 13 after the move, 1 1 1 1 1 3 after the sort). Then B leaves the shop.
// Reviewed: the first and sixth bag slots (observer san-miguel-bag-order-v1, GameState
// +0xA0 and +0xAA) in the shop's entry room before, after the swap, after the sort and
// back in the entry room.
const g = p => p.lib.session.g;
const running = (p, update) => p.tasks().some(t => t.update === update && !t.dead);
const slot = (p, i) => g(p).s16(g(p).u32(g(p).types.globals.gGameState.addr) + 0xa0 + 2 * i);
const bag = p => ({ scene: p.scene, carriedSlot0: slot(p, 0), carriedSlot5: slot(p, 5) });

function* keys(p, list) {
  for (const tok of list.split(' ')) {
    const [k, f] = tok.split(':');
    if (k === 'w') yield* p.wait(Number(f));
    else {
      yield* p.hold(k, Number(f ?? 2));
      yield* p.wait(30);
    }
  }
}

export default {
  id: 'item-shop-sort',
  title: 'Item shop - swap two bag items, then sort the bag',
  save: 'build/saves/0017.sav',
  rawBattery: true,
  *play(p) {
    try {
      yield* p.continueSave(1500);
    } catch {
      // The bank save continues on the town map, not in a field scene.
    }
    if (!(yield* p.until(() => running(p, 'TownMap_OnUpdate'), 900))) return false;
    yield* p.wait(60);
    p.caption('Town map: the item shop');
    yield* keys(p, 'r w:20 r w:20 a');
    if (!(yield* p.until(() => p.scene === 1995 && p.position, 600))) return false;
    yield* p.wait(60);
    p.beginSegment();
    p.review('observer', { observer: 'san-miguel-bag-order-v1', ...bag(p) });
    const [first, fourth] = [slot(p, 0), slot(p, 3)];
    if (first < 0 || fourth < 0 || first === fourth) return false;

    p.caption('Talk to Lita at the counter');
    yield* keys(p, 'up+right:25 w:8 a w:60 a w:120 a w:60');
    if (p.scene !== 1996) return false;

    p.caption('Move: swap the first item with the fourth');
    yield* keys(p, 'b down a a right right right a w:60');
    if (slot(p, 0) !== fourth || slot(p, 3) !== first) return false;
    p.review('observer', { observer: 'san-miguel-bag-order-v1', ...bag(p) });
    yield* keys(p, 'b');

    p.caption('Sort the bag: Yes (the prompt opens on Yes)');
    const swapped = bag(p);
    yield* keys(p, 'down a w:30 a w:60');
    if (slot(p, 0) !== first || slot(p, 5) === swapped.carriedSlot5) return false;
    p.review('observer', { observer: 'san-miguel-bag-order-v1', ...bag(p) });

    p.caption('Leave the shop');
    yield* keys(p, 'b b');
    if (!(yield* p.until(() => p.scene === 1995 && p.position, 600))) return false;
    yield* p.wait(60);
    p.review('observer', { observer: 'san-miguel-bag-order-v1', ...bag(p) });
    return true;
  },
};
