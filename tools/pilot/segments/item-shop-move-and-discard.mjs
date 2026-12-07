// Bank 0017 (story 64) on the unchanged battery: Continue opens the San Miguel town
// map; pick the item shop (R twice), walk to the counter and talk to Lita. In the
// shop, the move icon (second in the mode column) swaps the first and fourth bag items
// (Shop_ClassifyItemMove, Shop_BeginItemSwapPair), B backs out of a picked slot
// (Shop_BeginAlternateItemSelection), and the discard icon (fourth) throws the
// first item away (Shop_BeginItemRemoveMove). Then B leaves the shop.
// Reviewed: the first bag slot (observer san-miguel-storage-v1, GameState +0xA0 and
// +0xCE) in the shop's entry room before and after.
const g = p => p.lib.session.g;
const running = (p, update) => p.tasks().some(t => t.update === update && !t.dead);
function bag(p) {
  const gs = g(p).u32(g(p).types.globals.gGameState.addr);
  return { scene: p.scene, carriedSlot0: g(p).s16(gs + 0xa0), storedSlot23: g(p).s16(gs + 0xce) };
}
const slot = (p, i) => g(p).s16(g(p).u32(g(p).types.globals.gGameState.addr) + 0xa0 + 2 * i);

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
  id: 'item-shop-move-and-discard',
  title: 'Item shop - swap two bag items, back out of a move, discard an item',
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
    p.review('observer', { observer: 'san-miguel-storage-v1', ...bag(p) });
    const [first, second] = [slot(p, 0), slot(p, 3)];
    if (first < 0 || second < 0 || first === second) return false;

    p.caption('Talk to Lita at the counter');
    yield* keys(p, 'up+right:25 w:8 a w:60 a w:120 a w:60');
    if (p.scene !== 1996) return false;

    p.caption('Move: swap the first item with the fourth');
    yield* keys(p, 'b down a a right right right a w:60');
    if (slot(p, 0) !== second || slot(p, 3) !== first) return false;

    p.caption('Pick an item, then back out');
    yield* keys(p, 'a b b');

    p.caption('Discard the first item');
    yield* keys(p, 'down down a a left a w:60');
    if (slot(p, 0) >= 0) return false;

    p.caption('Leave the shop');
    yield* keys(p, 'b b');
    if (!(yield* p.until(() => p.scene === 1995 && p.position, 600))) return false;
    yield* p.wait(60);
    p.review('observer', { observer: 'san-miguel-storage-v1', ...bag(p) });
    return bag(p).carriedSlot0 === -1;
  },
};
