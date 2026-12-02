import opening from './hresvelgr-slam-loop.mjs';

export default {
  id: 'hresvelgr-south-rim',
  title: 'Hresvelgr - rescue Trinity and draw three low flights',
  save: opening.save,
  witnesses: opening.witnesses,
  *play(p, { continuous = false } = {}) {
    if (!(yield* opening.play(p, { continuous }))) return false;
    const start = p.frame;
    const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Hresvelgr');
    const coffin = () => p.observe().coffin;
    const safe = () => p.life === 145 && boss()?.trinityHits === 0;
    const walk = function* (x, z, frames) {
      const receipt = yield* p.act('walk', { x, z, frames, tolerance: 22 });
      return receipt.ok && safe();
    };
    if (!continuous) p.beginSegment();
    p.beginFight('Hresvelgr - second gust and south rim');
    p.caption('Let the last shot pass, then return for Trinity');
    yield* p.wait(39);
    if (!coffin() || !(yield* walk(coffin().x + 65, coffin().z, 130))) return false;
    yield* p.face(coffin());
    yield* p.drag(0, 3);
    if (!coffin()?.attached) return false;
    p.caption('Grab Trinity and pull west against the next gust');
    while (p.frame < start + 459 && safe() && coffin()?.attached) {
      const pull = p.frame >= start + 249 && coffin().x >= 1980;
      yield* p.drag(pull ? 'up+left' : 0, 5);
    }
    if (!safe() || !coffin()?.attached || boss()?.tell === 'Hresvelgr_UpdateFacingActionPhase')
      return false;

    p.caption('Trinity is clear. Take the south rim for the low flights');
    yield* p.wait(1);
    if (!(yield* walk(3580, 4055, 255))) return false;
    for (const [hp, caption] of [
      [669, 'The low flight clips the skylight'],
      [619, 'Hold the lane for another pass'],
      [569, 'Three more daylight hits leave Hresvelgr at 569 HP'],
    ]) {
      if (!(yield* p.until(() => boss()?.life === hp, 560)) || !safe()) return false;
      p.caption(caption);
    }
    yield* p.wait(18);
    const complete = safe() && boss()?.life === 569;
    p.endFight(complete);
    return complete && p.frame - start <= 1540 && p.summary().strikes === 0;
  },
};
