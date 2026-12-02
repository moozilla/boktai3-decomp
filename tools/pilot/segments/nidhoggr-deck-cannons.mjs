const bossAddress = 0x0200e9d4;
const batteryAddress = 0x0200d694;
const cannonAddress = slot => batteryAddress + 0x28 + 0xd4 * slot;

export default {
  id: 'nidhoggr-deck-cannons',
  title: 'Nidhoggr - three deck cannons',
  save: 'build/saves/0045.sav',
  witnesses: [
    { name: 'deck Nidhoggr total life and part HP', address: bossAddress + 0x7276, size: 20 },
    { name: 'deck cannon live projectile slots', address: batteryAddress + 0x1e, size: 2 },
    ...[0, 1, 2].map(slot => ({ name: 'deck cannon timer and phase ' + slot, address: cannonAddress(slot) + 0xd0, size: 4 })),
  ],
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(20);
    const boss = () => p.read(bossAddress, 'struct Nidhoggr');
    const cannon = slot => p.read(cannonAddress(slot), 'struct CallbackSlot');
    if (p.scene !== 4906 || p.story !== 143 || p.life !== 320 || boss().life !== 6609 ||
        p.status().player?.weapon.sword !== 19) return false;
    const start = p.frame;
    const delay = p.read(batteryAddress, 'struct DeckCannonBattery').delay;
    p.beginSegment();
    p.beginFight('Nidhoggr deck cannon opening');
    // Wait out the first sweep on the entry tile. Along the deck, cross a
    // firing row before the moving part reaches it from the west.
    yield* p.wait(214);
    for (const [slot, z, frames, caption] of [
      [1, 2688, 55, 'The middle cannon is armed. Strike it from the rail'],
      [0, 2176, 55, 'Cross north while the sweep is still short of the deck'],
      [2, 3200, 96, 'Go south while the north shell is in flight'],
    ]) {
      p.caption(caption);
      if (!(yield* p.act('walk', { x: 4224, z, frames, tolerance: 17 })).ok) return false;
      const ready = cannon(slot);
      if (ready.state !== 0 || ready.timer < delay) return false;
      yield* p.strike({ x: 3968, z });
      if (cannon(slot).state !== 3) return false;
      yield* p.wait(22);
    }
    const result = boss();
    const complete = result.life === 5445 && result.hp.slice(0, 4).every(hp => hp === 0) && result.hp[8] === 291;
    if (complete) p.caption('Four attacking parts are down. Leave the remaining sweep clear');
    yield* p.wait(12);
    p.endFight(complete);
    const score = p.summary();
    return complete && p.life === 320 && p.frame - start <= 520 && score.strikes === 3 && score.connected === 3;
  },
};
