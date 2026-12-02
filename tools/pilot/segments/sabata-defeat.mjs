import opening from './sabata-ice-lanes.mjs';
import { evadeFirstOrbRing } from '../tactics/sabata-orb-ring.mjs';

export default {
  id: 'sabata-defeat',
  title: 'Sabata - the last lunge',
  save: opening.save,
  witnesses: opening.witnesses,
  *play(p, { continuous = false } = {}) {
    if (!(yield* opening.play(p, { continuous }))) return false;
    const start = p.frame;
    const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Sabata');
    const walk = function* (x, z) {
      const receipt = yield* p.act('walk', { x, z, frames: 130, tolerance: 17 });
      return receipt.ok && p.life === 280;
    };
    const openingAt = distance => {
      const enemy = boss(), q = p.position;
      return enemy && !(enemy.flags & 4) && Math.hypot(enemy.x - q.x, enemy.z - q.z) < distance &&
        p.status().player?.mode <= 1;
    };
    if (!continuous) p.beginSegment();
    const before = p.summary();
    p.beginFight('Sabata final phase');
    if (!(yield* evadeFirstOrbRing(p, boss, start)) ||
        !(yield* p.until(() => openingAt(235), 200))) return false;

    p.caption('Touch the guard to invite a lunge');
    yield* p.strike(boss());
    if (boss()?.life !== 402 || p.life !== 280) return false;
    yield* p.wait(6);
    p.caption('Counter with a combo before the spin reaches Django');
    yield* p.strike(boss(), { combo: 3 });
    if (boss()?.life !== 171 || p.life !== 280) return false;

    p.caption('Cross the north lane to draw his retreat through sunlight');
    if (!(yield* walk(3190, 1920))) return false;
    yield* p.wait(1);
    if (!(yield* walk(2200, 1918))) return false;
    if (!(yield* p.until(() => boss()?.life === 121 && openingAt(220), 100))) return false;
    p.caption('Meet the last lunge with two sword hits');
    yield* p.strike(boss(), { combo: 2 });
    const won = !boss() && p.life === 280;
    p.endFight(won);
    if (!won) return false;

    p.caption('Sabata falls. Django leaves at full life');
    if (!(yield* p.until(() => p.scene === 4227 && p.life === 280, 380))) return false;
    yield* p.wait(32);
    const score = p.summary();
    return p.scene === 4227 && p.story === 113 && p.life === 280 &&
      score.strikes - before.strikes === 6 && score.connected - before.connected === 6;
  },
};
