import opening from './hresvelgr-south-rim.mjs';

export default {
  id: 'hresvelgr-north-gust',
  title: 'Hresvelgr - north of the volley',
  save: opening.save,
  witnesses: opening.witnesses,
  *play(p, { continuous = false } = {}) {
    if (!(yield* opening.play(p, { continuous }))) return false;
    const start = p.frame;
    const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Hresvelgr');
    const coffin = () => p.observe().coffin;
    const safe = () => p.life === 145 && boss()?.trinityHits === 0;
    const waitUntil = elapsed => p.wait(start + elapsed - p.frame);
    const walk = function* (x, z, frames = 130) {
      const receipt = yield* p.act('walk', { x, z, frames, tolerance: 22 });
      return receipt.ok && safe();
    };
    if (!continuous) p.beginSegment();
    p.beginFight('Hresvelgr - third gust and east rim');
    p.caption('Step north across the gap in the volley');
    if (!(yield* walk(3670, 3720)) ||
        !(yield* p.until(() => boss()?.life === 519, 35)) || !safe()) return false;

    p.caption('As the boss flies north, approach Trinity from the south');
    yield* waitUntil(91);
    if (!coffin() || !(yield* walk(coffin().x - 55, coffin().z + 64))) return false;
    yield* p.face(coffin());
    yield* p.drag(0, 3);
    if (!coffin()?.attached) return false;
    p.caption('Pull north and keep Trinity away from the south thorns');
    while (p.frame < start + 576 && safe() && coffin()?.attached) {
      const pull = p.frame >= start + 311 && coffin().z >= 2200;
      yield* p.drag(pull ? 'up+right' : 0, 5);
    }
    if (!safe() || !coffin()?.attached || boss()?.tell !== 'Hresvelgr_PlayTargetedTravel')
      return false;

    p.caption('Return to the east rim to line up the low flight');
    yield* p.wait(1);
    if (!(yield* walk(4090, 3710, 255)) ||
        !(yield* p.until(() => boss()?.life === 469, 680)) || !safe()) return false;
    yield* waitUntil(1203);
    p.caption('Move before the volley reaches the rim');
    if (!(yield* walk(4075, 3450)) ||
        !(yield* p.until(() => boss()?.life === 419, 45)) || !safe()) return false;
    p.caption('Another daylight hit leaves Hresvelgr at 419 HP');
    yield* p.wait(40);
    const complete = safe() && boss()?.life === 419;
    p.endFight(complete);
    return complete && p.frame - start <= 1310 && p.summary().strikes === 0;
  },
};
