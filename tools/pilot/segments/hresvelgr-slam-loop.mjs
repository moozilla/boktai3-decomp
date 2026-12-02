import opening from './hresvelgr-boundary-pass.mjs';

export default {
  id: 'hresvelgr-slam-loop',
  title: 'Hresvelgr - around the ground slams',
  save: opening.save,
  witnesses: opening.witnesses,
  *play(p, { continuous = false } = {}) {
    if (!(yield* opening.play(p, 1, { continuous }))) return false;
    const start = p.frame;
    const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Hresvelgr');
    const safe = () => p.life === 145 && boss()?.trinityHits === 0;
    const walk = function* (x, z) {
      const receipt = yield* p.act('walk', { x, z, frames: 130, tolerance: 22 });
      return receipt.ok && safe();
    };
    if (!continuous) p.beginSegment();
    p.beginFight('Hresvelgr - ground slams and return flight');
    p.caption('Retreat northwest before the ground wave can reach you');
    if (!(yield* walk(3110, 3160)) || !(yield* walk(2860, 1840))) return false;
    if (boss()?.tell !== 'Hresvelgr_UpdateAlternatingMotion') return false;
    // Keep the north perch until the second slam starts, then take a
    // wide arc away from the shot as it turns and speeds up.
    yield* p.wait(start + 379 - p.frame);
    p.caption('Loop south and east as the second slam aims north');
    for (const [x, z] of [[3200, 3050], [3970, 3220], [4050, 3740]]) {
      if (!(yield* walk(x, z))) return false;
    }
    p.caption('Use the east rim to draw one more pass through sunlight');
    if (!(yield* p.until(() => boss()?.life === 719, 430)) || !safe()) return false;
    yield* p.wait(start + 1109 - p.frame);
    p.caption('Step north before the returning volley reaches the rim');
    const complete = (yield* walk(4010, 3525)) && boss()?.life === 719;
    p.endFight(complete);
    return complete && p.frame - start <= 1200 && p.summary().strikes === 0;
  },
};
