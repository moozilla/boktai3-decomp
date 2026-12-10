import { observed } from '../observed.mjs';
import { counterFlameArmor, enterFlameArmorRoom, evadeFlameArmorBurst } from '../tactics/flame-armor.mjs';

// pirate-flame-armor's opening (three counters, no damage), then Django stands south-west of the
// Flame Armor and only steps away from its fire bursts. Once its timer runs out the Armor walks
// at him with the scatter effect (behavior 28, actions 35 and 31:
// Armor_UpdateStrafeNormalWithScatterEffect, Armor_UpdateWalkNormalWithScatterEffect), which
// calls Armor_SpawnScatterEffect every 32 ticks: a slot of gSpriteEffectControllerPool with a
// random lifetime of 20-83 frames. The take ends after the effect has expired, before the next
// charge. Reviewed: observer sprite-effect-pool-v1 from Django's first poll in 4572 at every
// change of the pool's used mask, a slot's flags, state or lifetime, the Armor's behavior or
// Django's life (and every 60 polls), and at the close.
const segment = {
  save: 'build/saves/0039.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(16);
    if (p.scene !== 4572 || p.story !== 127 || p.life !== 280 || p.status().player?.weapon.sword !== 19) return false;
    p.beginSegment();
    p.caption('Cross under the Lun to the Flame Armor door');
    if (!(yield* enterFlameArmorRoom(p)) || p.life !== 280) return false;
    p.beginFight('Flame Armor: three counters, then its scatter walk');
    if (!(yield* counterFlameArmor(p))) {
      p.endFight(false);
      return false;
    }
    p.caption('Stand south-west of it and step away from each fire burst');
    yield* p.hold('down+left', 60);
    const evaded = yield* evadeFlameArmorBurst(p, 420);
    p.endFight(evaded);
    const score = p.summary();
    return evaded && p.scene === 4579 && p.story === 127 && p.life === 280 && !score.healingItems;
  },
};

export default observed(segment, {
  id: 'pirate-flame-armor-scatter',
  title: 'Pirate ship - Flame Armor: its scatter walk observed',
  observer: 'sprite-effect-pool-v1',
});
