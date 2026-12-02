import secondPhase from './nidhoggr-deck-second-phase.mjs';

const bossAddress = 0x0200e9d4;

export default {
  id: 'nidhoggr-deck-defeat',
  title: 'Nidhoggr - across the bridge and back',
  save: secondPhase.save,
  witnesses: [
    ...secondPhase.witnesses,
    { name: 'deck Nidhoggr bridge and vulnerability', address: bossAddress + 0x71bc, size: 3 },
    { name: 'deck Nidhoggr body group HP', address: bossAddress + 0x728a, size: 4 },
  ],
  *play(p, { continuous = false } = {}) {
    if (!(yield* secondPhase.play(p, { continuous }))) return false;
    const start = p.frame;
    const boss = () => p.read(bossAddress, 'struct Nidhoggr');
    if (boss().mode !== 5 || boss().life !== 2535 || p.status().player?.weapon.sword !== 19) return false;
    const walk = function* (x, z) {
      return (yield* p.act('walk', { x, z, frames: 130, tolerance: 16 })).ok && p.life === 320;
    };
    const waitUntil = function* (elapsed) {
      const remaining = start + elapsed - p.frame;
      if (remaining < 0) return false;
      yield* p.wait(remaining);
      return p.life === 320;
    };

    if (!continuous) p.beginSegment();
    const before = p.summary();
    p.beginFight('Nidhoggr body and bridge');
    if (!(yield* walk(4420, 3070)) || !(yield* waitUntil(562))) return false;
    p.caption('Wait outside the bridge landing area');
    if (!(yield* walk(4400, 2944)) || !(yield* walk(4112, 2944)) ||
        !(yield* waitUntil(804))) return false;
    if (boss().mode !== 6 || boss().state !== 2) return false;

    p.caption('Cross once it lands. Reach the west weak point first');
    if (!(yield* walk(3180, 2944)) || !boss().attackActive) return false;
    for (const [slot, x, targetX] of [[0, 3104, 2880], [1, 3190, 3200]]) {
      if (!(yield* walk(x, 2620))) return false;
      p.caption(slot === 0 ? 'Face the west weak point and time each Saber hit' :
        'Shift to the east weak point and keep the same rhythm');
      for (let strike = 0; strike < 10; strike++) {
        const before = boss().groupHp[slot];
        if (!boss().attackActive || before <= 0) return false;
        yield* p.strike(strike === 0 ? { x: targetX, z: 2432 } : undefined);
        if (p.life !== 320 || boss().groupHp[slot] >= before) return false;
      }
      if (boss().groupHp[slot] !== 0) return false;
    }

    p.caption('Both weak points are down. Get off the bridge');
    if (!(yield* walk(3190, 2890)) || !(yield* walk(4124, 2890))) return false;
    if (!(yield* p.until(() => boss().mode === 12, 12))) return false;
    p.caption('The ship is clear. Follow Nidhoggr inside');
    if (!(yield* p.until(() => p.scene === 4915, 245))) return false;
    yield* p.wait(26);
    const complete = p.scene === 4915 && p.life === 320 && p.position?.x === 2944;
    p.endFight(complete);
    const score = p.summary();
    return complete && p.frame - start <= 1700 && score.strikes - before.strikes === 20 &&
      score.connected - before.connected === 20;
  },
};
