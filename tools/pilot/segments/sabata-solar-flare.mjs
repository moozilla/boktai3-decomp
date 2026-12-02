import sunlight from './sabata-return-to-sun.mjs';

export default {
  id: 'sabata-solar-flare',
  title: 'Sabata - Sol Flare breaks the first phase',
  save: sunlight.save,
  witnesses: sunlight.witnesses,
  *play(p, { continuous = false } = {}) {
    if (!(yield* sunlight.play(p))) return false;
    const boss = () => p.observe().enemies.find(actor => actor.kind === 'Sabata');
    const player = () => p.status().player;
    const rested = () => player()?.mode <= 1;
    const start = p.frame;
    const walk = function* (x, z) {
      return (yield* p.act('walk', { x, z, frames: 100, tolerance: 19 })).ok && p.life === 280;
    };
    const flare = function* (remaining) {
      const target = boss();
      if (!target || (target.flags & 4)) return false;
      yield* p.face(target);
      yield* p.hold('b', 2);
      yield* p.wait(4);
      return (yield* p.until(rested, 145)) && boss()?.life === remaining && p.life === 280;
    };

    if (!continuous) p.beginSegment();
    const before = p.summary();
    p.beginFight('Sabata Solar Trance opening');
    p.caption('Enter Solar Trance while Sabata retreats');
    if (!(yield* p.selectAbility(1))) return false;
    yield* p.hold('l', 2);
    if (!(yield* p.until(() => player()?.actionMode === 2 && rested(), 145))) return false;
    p.caption('Take the west flank as Sabata closes from the south');
    if (!(yield* walk(2440, 2430)) || !(yield* walk(2050, 2430))) return false;
    if (!(yield* p.until(() => {
      const target = boss(), q = p.position;
      return target && !(target.flags & 4) && Math.hypot(target.x - q.x, target.z - q.z) < 650;
    }, 90))) return false;
    p.caption('One Sol Flare hits as he finishes his landing');
    if (!(yield* flare(1071))) return false;
    yield* p.wait(3);
    p.caption('Move east to bring Sabata back into view');
    if (!(yield* walk(2460, 2428))) return false;
    p.caption('The second Flare catches him before the spin');
    if (!(yield* flare(805))) return false;
    yield* p.wait(18);
    p.caption('Sabata withdraws at less than half life');
    yield* p.wait(45);
    const complete = boss()?.life === 805 && p.life === 280;
    p.endFight(complete);
    const score = p.summary();
    return complete && p.frame - start <= 450 &&
      score.strikes - before.strikes === 2 && score.connected - before.connected === 2;
  },
};
