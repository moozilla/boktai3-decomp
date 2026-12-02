import opening from './hresvelgr-skylight.mjs';

export default {
  id: 'hresvelgr-boundary-pass',
  title: 'Hresvelgr - around the falling shots',
  save: opening.save,
  witnesses: [
    ...opening.witnesses,
    { name: 'Hresvelgr projectile pool', address: 0x02000244, size: 4 },
  ],
  *play(p, settle = 20, { continuous = false } = {}) {
    if (!(yield* opening.play(p, { continuous }))) return false;
    const hres = () => p.observe().enemies.find(enemy => enemy.kind === 'Hresvelgr');
    const safe = () => p.life === 145 && hres()?.trinityHits === 0;
    if (!p.u32('gHresvelgrProjectilePool') || !safe()) return false;
    const start = p.frame;
    if (!continuous) p.beginSegment();
    p.beginFight('Hresvelgr boundary barrage and fifth sunlight pass');

    const fallingShots = () => {
      const boss = hres();
      return boss?.tell === 'Hresvelgr_UpdateBoundaryBarrage' && boss.z >= 2784;
    };
    if (!(yield* p.until(fallingShots, 910)) || !safe()) return false;
    p.caption('Wait for the barrage to move south, then cross west');
    const edge = yield* p.act('walk', { x: 3710, z: 4075, tolerance: 22, frames: 130 });
    if (!edge.ok || !safe()) return false;
    p.caption('Hold the south rim for the next pass through sunlight');
    if (!(yield* p.until(() => hres()?.life === 769, 450)) || !safe()) return false;
    p.caption('The fifth daylight hit leaves Hresvelgr at 769 HP');
    yield* p.wait(settle);
    const complete = safe() && hres()?.life === 769;
    p.endFight(complete);
    return complete && p.frame - start <= 1200 && p.summary().strikes === 0;
  },
};
