import opening from './nidhoggr-deck-cannons.mjs';

const bossAddress = 0x0200e9d4;
const batteryAddress = 0x0200d694;
const lanes = [2176, 2688, 3200];

export default {
  id: 'nidhoggr-deck-second-phase',
  title: 'Nidhoggr - the second cannon phase',
  save: opening.save,
  witnesses: opening.witnesses,
  *play(p, { continuous = false } = {}) {
    if (!(yield* opening.play(p))) return false;
    const start = p.frame;
    const boss = () => p.read(bossAddress, 'struct Nidhoggr');
    const delay = p.read(batteryAddress, 'struct DeckCannonBattery').delay;
    const walk = function* (x, z) {
      return (yield* p.act('walk', { x, z, frames: 96, tolerance: 19 })).ok && p.life === 320;
    };
    const waitUntil = function* (elapsed) {
      const remaining = start + elapsed - p.frame;
      if (remaining < 0) return false;
      yield* p.wait(remaining);
      return p.life === 320;
    };
    const fire = function* (slot, elapsed) {
      const address = batteryAddress + 0x28 + 0xd4 * slot;
      const cannon = () => p.read(address, 'struct CallbackSlot');
      if (!(yield* waitUntil(elapsed)) || cannon().state !== 0 || cannon().timer < delay) return false;
      yield* p.strike({ x: 3968, z: lanes[slot] });
      return p.life === 320 && cannon().state === 3;
    };

    if (!continuous) p.beginSegment();
    const before = p.summary();
    p.beginFight('Nidhoggr second cannon phase');
    p.caption('Step off the rail. A falling shot is aimed here');
    if (!(yield* walk(4450, 2700)) || !(yield* waitUntil(303))) return false;
    p.caption('Lead the next wave from north, middle, then south');
    for (const [slot, elapsed] of [[0, 380], [1, 445], [2, 511]]) {
      if (!(yield* walk(4224, lanes[slot])) || !(yield* fire(slot, elapsed))) return false;
    }
    p.caption('Leave each falling shot at the spot where it aimed');
    if (!(yield* waitUntil(543)) || !(yield* walk(4436, 3200)) ||
        !(yield* waitUntil(583)) || !(yield* walk(4436, 2880))) return false;
    if (boss().life !== 3990 || !(yield* waitUntil(623))) return false;

    p.caption('Cross behind the sweep and return to the north gun');
    for (const [slot, elapsed] of [[0, 722], [1, 786]]) {
      if (!(yield* walk(4224, lanes[slot])) || !(yield* fire(slot, elapsed))) return false;
    }
    p.caption('Wait between the firing lanes while the middle reloads');
    if (!(yield* walk(4240, 2380)) || boss().life !== 3117 ||
        !(yield* waitUntil(1253)) || !(yield* walk(4224, lanes[1])) ||
        !(yield* fire(1, 1280)) || !(yield* walk(4460, 2688))) return false;
    if (boss().life !== 2826) return false;

    p.caption('Draw the homing shot north, away from the cannon lane');
    if (!(yield* walk(4400, 2300)) || !(yield* waitUntil(1589))) return false;
    p.caption('Return to the middle and lead the last moving part');
    if (!(yield* walk(4224, lanes[1])) || !(yield* fire(1, 1633)) ||
        !(yield* walk(4450, 2700)) || !(yield* waitUntil(1720))) return false;
    const final = boss();
    const complete = final.mode === 5 && final.life === 2535 && final.hp.every(hp => hp === 0);
    if (complete) p.caption('The second wave is clear. Nidhoggr turns back');
    yield* p.wait(32);
    p.endFight(complete);
    const score = p.summary();
    return complete && p.life === 320 && score.strikes - before.strikes === 7 &&
      score.connected - before.connected === 7;
  },
};
