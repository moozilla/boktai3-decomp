import firstGust from './hresvelgr-first-gust.mjs';

export default {
  id: 'hresvelgr-skylight',
  title: 'Hresvelgr - draw four passes into the skylight',
  save: firstGust.save,
  witnesses: firstGust.witnesses,
  *play(p) {
    if (!(yield* firstGust.play(p))) return false;
    const actor = () => p.observe().enemies.find(enemy => enemy.kind === 'Hresvelgr');
    if (actor()?.life !== 1019 || p.life !== 145) return false;
    const safe = () => p.life === 145 && actor()?.trinityHits === 0;
    const walk = function* (x, z) {
      return (yield* p.act('walk', { x, z, frames: 255, tolerance: 22 })).ok && safe();
    };
    // The cartridge and the port sample the sensor on different frames.
    // Finish the adjustment before starting the measured fight.
    p.setSun(64);
    yield* p.wait(48);
    if (!safe() || p.status().player?.sun !== 10) return false;
    const start = p.frame;
    p.beginSegment();
    p.beginFight('Hresvelgr skylight pass');
    p.caption('Use the outside rim to draw the flight over sunlight');
    if (!(yield* walk(4090, 3710))) return false;
    if (!(yield* p.until(() => actor()?.life <= 969, 530)) || !safe()) return false;
    p.caption('Hold here while Hresvelgr circles through the light');
    if (!(yield* p.until(() => actor()?.life <= 819, 400)) || !safe()) return false;
    p.caption('Four passes take 200 HP. Trinity is still clear');
    yield* p.wait(38);
    const complete = safe() && actor()?.life === 819;
    p.endFight(complete);
    return complete && p.frame - start <= 980 && p.summary().strikes === 0;
  },
};
