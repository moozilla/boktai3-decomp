import { waitForField } from '../tactics/white-forest-merchant.mjs';

// Bank 0044 (story 139, scene 4855) on the unchanged battery. The bag holds 16 consumables,
// and the room's chest of item 12 (flag 45, at 1408,3712 on the upper floor) is still closed.
// Walk to it, face it and press A: Trigger_TryOpenNearby starts the lid
// (Trigger_UpdateOpeningAnimation), which finds Inventory_CanReceiveItem == 0, shows the item
// over the chest and hands over to Trigger_UpdateLockedPause. That counts its timer past 31
// and starts Trigger_UpdateLockedRecovery, which plays the lid back and releases the chest
// (actor -1, Trigger_UpdateIdleAnimation). The bag is unchanged.
// Reviewed: observer chest-open-refused-v1 (the chest is the first trigger of the room) before
// A, during the pause, during the recovery and after the release.
const OBSERVER = 'chest-open-refused-v1';
const TRIGGER_MANAGER = 0x02000030;

export default {
  id: 'full-bag-chest-refused',
  title: 'Full bag - a chest that cannot be taken closes again',
  save: 'build/saves/0044.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    if (!(yield* waitForField(p, 60)) || p.scene !== 4855) return false;
    p.beginSegment();
    const chest = p.observe().chests.find(c => c.kind === 12);
    const head = () => p.u32(p.u32(TRIGGER_MANAGER) + 0x28);
    if (!chest || p.u16(head() + 2) !== 12 || (p.u16(head() + 4) >> 8) !== 1) return false;
    if (p.lib.bags().items.length !== 16) return false;
    const fields = () => {
      const t = head();
      return { observer: OBSERVER, scene: p.scene, bagSlot15: p.u16(p.u32(0x02000710) + 0xbe) << 16 >> 16,
        actor: p.u16(t + 4) & 0xff, flags: p.u16(t + 6) & 0xff, started: p.u16(t + 8) >> 8, timer: p.u32(t + 0x18) };
    };
    function* sample() {
      const f = fields();
      const tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.hold(0, 1);
      p.review('observer', f);
      return f;
    }
    const state = () => p.observe().chests.find(c => c.kind === 12)?.state;
    yield* sample();
    p.caption('Full bag: walk to the chest and open it anyway');
    const r = yield* p.navigate([chest.x + 256, chest.z], { frames: 1500 });
    if (!r.reached) return false;
    yield* p.walkTo(chest.x + 90, chest.z, { tolerance: 8 });
    yield* p.hold('left', 2);
    yield* p.hold(0, 4);
    yield* p.hold('a', 2);
    if (!(yield* p.until(() => state() === 'Trigger_UpdateLockedPause', 120))) return false;
    p.caption('No room: the lid pauses, then closes again');
    yield* p.wait(12);
    const pause = yield* sample();
    if (pause.actor === 0xff || pause.timer < 5) return false;
    if (!(yield* p.until(() => state() === 'Trigger_UpdateLockedRecovery', 60))) return false;
    yield* p.wait(2);
    const recovery = yield* sample();
    if (recovery.timer > 10) return false;
    if (!(yield* p.until(() => state() === 'Trigger_UpdateIdleAnimation', 120))) return false;
    yield* p.wait(30);
    const after = yield* sample();
    return after.actor === 0xff && p.lib.bags().items.length === 16;
  },
};
