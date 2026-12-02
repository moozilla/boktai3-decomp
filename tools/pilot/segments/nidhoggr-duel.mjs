const arenaBoss = 0x0200de24;

export default {
  id: 'nidhoggr-duel',
  title: 'Nidhoggr - full interior duel',
  save: 'build/saves/0046.sav',
  witnesses: [
    { name: 'Nidhoggr duel HP', address: arenaBoss + 0x94, size: 2 },
    { name: 'Nidhoggr duel phase', address: arenaBoss + 0xab, size: 1 },
  ],
  *play(p, { continuous = false } = {}) {
    if (!continuous) {
      yield* p.continueSave();
      yield* p.wait(30);
    }
    const boss = () => p.observe().enemies.find(actor => actor.id === arenaBoss && actor.form === 'interior');
    if (p.scene !== 4915 || p.story !== 144 || p.status().player?.weapon.sword !== 19 ||
        p.life !== 320 || boss()?.life !== 1198) return false;
    const start = p.frame;
    if (!continuous) p.beginSegment();
    const before = p.summary();
    p.beginFight('Nidhoggr interior duel');
    p.caption('Close down the center before the first grid attack');
    const approach = yield* p.act('walk', { x: 2944, z: 2990, frames: 90, tolerance: 16 });
    if (!approach.ok) return false;
    p.caption('Strike from the edge of reach');
    for (let strike = 0; strike < 10; strike++) {
      if (!(yield* p.until(() => boss()?.vulnerable, 24))) return false;
      const opening = boss();
      const distance = Math.hypot(opening.x - p.position.x, opening.z - p.position.z);
      if (distance < 172 || distance > 310) return false;
      if (strike === 1) p.caption('Let his guard drop before each swing');
      if (strike === 4) p.caption('The staggers keep the grid clear');
      yield* p.strike(opening);
      const after = p.read(arenaBoss, 'struct GridAttackActor').health;
      if (after >= opening.life || p.life !== 320) return false;
    }
    const defeated = p.read(arenaBoss, 'struct GridAttackActor');
    p.endFight(defeated.health === 0 && defeated.state === 8);
    if (defeated.health !== 0 || defeated.state !== 8) return false;
    p.caption('Nidhoggr falls. Take the scripted return to the ship');
    if (!(yield* p.until(() => p.scene === 4859 && p.story === 145 && Boolean(p.position), 175))) return false;
    yield* p.wait(25);
    const score = p.summary();
    return p.frame - start <= 460 && p.life === 320 && score.strikes - before.strikes === 10 &&
      score.connected - before.connected === 10;
  },
};
