// Probe: the interior Nidhoggr duel (bank 0046) with the sword. Wait for the first grid attack
// to raise minions (the burst, NidhoggrDuelBurst, closes the damage collider while more than
// contactCountLimit are active), strike the burst, cut the minions down until it drops (eight
// ImpactFragments), then log how long the damage collider stays open.
const BOSS = 0x0200de24;
export default {
  save: 'build/saves/0046.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(30);
    p.beginSegment();
    p.beginFight('duel');
    const boss = () => p.read(BOSS, 'struct GridAttackActor');
    const burst = () => p.read(parseInt(boss().contactBurst, 16), 'struct ContactBurst');
    const minions = () => {
      const pool = parseInt(boss().contactPool, 16);
      return Array.from({ length: 8 }, (_, i) => p.read(pool + 52 + i * 280, 'struct ContactSequenceActor'))
        .map((a, i) => ({ i, active: a.active, state: a.state, health: a.health, x: a.position.x, z: a.position.z }))
        .filter(a => a.active && a.state === 2);
    };
    let last = '';
    p.onSample = () => {
      const a = boss(), b = burst();
      const k = `${a.state} ${a.flags & 4} ${b.enabled} ${b.contactTimer > 0} ${minions().length}`;
      if (k !== last) { console.log(p.frame, k, 'life', p.life, 'hp', a.health); last = k; }
    };
    yield* p.act('walk', { x: 2944, z: 2990, frames: 90, tolerance: 16 });
    console.log('at', p.frame, p.position);
    yield* p.until(() => burst().enabled, 300);
    console.log('burst up', p.frame);
    yield* p.wait(10);
    const b0 = p.observe().enemies.find(e => e.id === BOSS);
    yield* p.strike({ x: b0.x, z: b0.z });
    console.log('struck burst', p.frame, 'timer', burst().contactTimer);
    for (let n = 0; n < 8 && burst().enabled; n++) {
      const m = minions().map(a => ({ ...a, d: Math.hypot(a.x - p.position.x, a.z - p.position.z) })).sort((a, b) => a.d - b.d)[0];
      if (!m) { yield* p.wait(4); continue; }
      console.log(p.frame, 'me', p.position.x, p.position.z, 'minions', JSON.stringify(minions().map(a => [a.i, a.x, a.z, a.health])));
      if (m.d > 200) yield* p.walkTo(m.x, m.z, { tolerance: 150, frames: 60 });
      yield* p.strike({ x: m.x, z: m.z });
    }
    console.log('burst down', p.frame, burst().enabled);
    yield* p.wait(400);
    return true;
  },
};
