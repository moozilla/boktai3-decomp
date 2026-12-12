// Bank 0066 (story 175) on the unchanged battery: Continue opens the San Miguel
// town map; pick the storage house, talk to the keeper and open the storage
// screen (scene 2538). L/R in the mode column turn the category (0 and 1 items,
// 2 equipment, the last one the GameState +0x160 table). With the discard icon
// (the bottom of the mode column) throw away one entry of the last category,
// swap two of its entries with the top icon, then discard an item and a sword.
// Each discard asks for confirmation (left, A = yes) and runs the category's
// removal animation (Storage_Begin*SpecialMove, Storage_CompleteCategoryRemoval).
// Reviewed: the sword slots (observer san-miguel-storage-equipment-v1, GameState
// +0x1C0/+0x1D0/+0x2C0/+0x68) at the start in the field and at the close back
// in the house after B leaves the storage screen.
const g = p => p.lib.session.g;
function equipment(p) {
  const gs = g(p).u32(g(p).types.globals.gGameState.addr);
  return { scene: p.scene, carriedSlot0: g(p).u8(gs + 0x1c0), carriedSlot1: g(p).u8(gs + 0x1d0),
    storedSlot0: g(p).u8(gs + 0x2c0), equippedSlot: g(p).s16(gs + 0x68) };
}
const running = (p, update) => p.tasks().some(t => t.update === update && !t.dead);
const bags = p => p.lib.bags();
// The last storage category's table (GameState +0x160 accessoryIds, 48 s16, -1 empty).
function accessoryIds(p) {
  const gs = g(p).u32(g(p).types.globals.gGameState.addr);
  return Array.from({ length: 48 }, (_, i) => g(p).s16(gs + 0x160 + 2 * i));
}
const count = list => list.filter(v => v >= 0).length;

// One key, then the screen's rest.
function* key(p, k, rest = 30) {
  yield* p.hold(k, 2);
  yield* p.wait(rest);
}
function* keys(p, list) {
  for (const k of list.split(' ')) yield* key(p, k);
}

export default {
  id: 'san-miguel-storage-discard',
  title: 'San Miguel storage - discard an item, a sword and a card, then swap two cards',
  save: 'build/saves/0066.sav',
  rawBattery: true,
  *play(p) {
    try {
      yield* p.continueSave(1500);
    } catch {
      // The bank save continues on the town map, not in a field scene.
    }
    if (!(yield* p.until(() => running(p, 'TownMap_OnUpdate'), 600))) return false;
    yield* p.wait(60);
    p.caption('Town map: the storage house');
    yield* key(p, 'l', 16);
    yield* key(p, 'a', 30);
    if (!(yield* p.until(() => p.scene === 2537 && p.position, 900))) return false;
    yield* p.wait(60);
    p.beginSegment();
    if (bags(p).swords.join(',') !== '3,26,11,9,14,6' || bags(p).items.join(',') !== '4,4') return false;
    p.review('observer', { observer: 'san-miguel-storage-equipment-v1', ...equipment(p) });

    p.caption('Talk to the storage keeper');
    yield* p.walkTo(1664, 768, { frames: 240 });
    yield* p.face('right');
    yield* key(p, 'a', 60);
    yield* key(p, 'a', 30);
    if (!(yield* p.until(() => p.scene === 2538 && running(p, 'Storage_Update'), 300))) return false;
    yield* p.wait(90);

    p.caption('The last category (L): discard its second entry');
    const before = accessoryIds(p);
    yield* keys(p, 'l down down a a');
    yield* p.wait(30);
    yield* keys(p, 'left a left a');
    yield* p.wait(90);
    const discarded = accessoryIds(p);
    if (count(discarded) !== count(before) - 1) return false;

    p.caption('Swap its first two entries');
    yield* keys(p, 'b up up a a right a');
    yield* p.wait(60);
    if (accessoryIds(p).join(',') === discarded.join(',')) return false;

    p.caption('Item category (R): discard an item');
    yield* keys(p, 'b r down down a a left a');
    yield* p.wait(90);
    if (bags(p).items.join(',') !== '4') return false;

    p.caption('Equipment category (R twice): discard the first sword');
    yield* keys(p, 'b r r a a left a');
    yield* p.wait(90);
    if (bags(p).swords.join(',') !== '26,11,9,14,6') return false;

    p.caption('Leave the storage screen');
    yield* keys(p, 'b b');
    if (!(yield* p.until(() => p.scene === 2537 && p.position, 600))) return false;
    yield* p.wait(60);
    p.review('observer', { observer: 'san-miguel-storage-equipment-v1', ...equipment(p) });
    return equipment(p).carriedSlot0 === 255 && equipment(p).carriedSlot1 === 26;
  },
};
