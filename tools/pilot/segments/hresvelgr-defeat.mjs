import opening from './hresvelgr-north-gust.mjs';

export default {
  id: 'hresvelgr-defeat',
  title: 'Hresvelgr - dash clear of the charges',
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
    const charging = (axis, edge) => {
      const current = boss();
      return current?.tell === 'Hresvelgr_UpdateTurningCharge' &&
        current[axis] >= edge && current[axis] <= edge + 48;
    };

    if (!continuous) p.beginSegment();
    p.beginFight('Hresvelgr - final charge loop');
    yield* waitUntil(10);
    if (!coffin() || !(yield* walk(coffin().x - 55, coffin().z + 64))) return false;
    yield* p.face(coffin());
    yield* p.drag(0, 3);
    if (!coffin()?.attached) return false;
    p.caption('Pull her north while Hresvelgr blows south');
    while (p.frame < start + 478 && safe() && coffin()?.attached) {
      const pull = p.frame >= start + 218 && coffin().z >= 2110;
      yield* p.drag(pull ? 'up+right' : 0, 5);
    }
    if (!safe() || !coffin()?.attached) return false;
    yield* p.wait(1);
    if (!(yield* walk(4090, 3710, 255))) return false;

    p.caption('Line up the first charge. Dash west as it commits');
    yield* waitUntil(768);
    if (boss()?.tell !== 'Hresvelgr_UpdateTurningCharge' ||
        !(yield* p.dodge('up+left', 35, { dash: true })) ||
        !(yield* p.until(() => boss()?.life === 369, 40)) || !safe()) return false;
    yield* waitUntil(878);
    if (!(yield* walk(4060, 3640)) ||
        !(yield* p.until(() => charging('x', 3580), 275))) return false;
    p.caption('The next charge comes from the west. Dash south');
    if (!(yield* p.dodge('down+left', 23, { dash: true })) ||
        !safe() || boss()?.life !== 319) return false;

    for (const [axis, edge, x, z, direction, frames, hp] of [
      ['z', 3520, 3730, 3950, 'up+left', 20, 269],
      ['x', 3580, 4060, 3640, 'down+left', 23, 219],
    ]) {
      if (!(yield* p.until(() => boss()?.tell === 'OffsetActor_PlayBoundarySequence', 108)))
        return false;
      if (axis === 'x' && !(yield* walk(p.position.x, 3640))) return false;
      if (!(yield* walk(x, z)) ||
          !(yield* p.until(() => charging(axis, edge), 315))) return false;
      p.caption(axis === 'z' ? 'Turn the southbound charge through the sun' :
        'Make the fourth charge miss to the south');
      if (!(yield* p.dodge(direction, frames, { dash: true })) ||
          !safe() || boss()?.life !== hp) return false;
    }

    yield* waitUntil(1735);
    p.caption('From the east rim, draw the low flights through the skylight');
    if (!(yield* walk(4050, 3710)) ||
        !(yield* p.until(() => boss()?.life === 19, 800)) || !safe()) return false;
    yield* waitUntil(2378);
    p.caption('Hold the south rim until the barrage clears');
    if (!(yield* walk(3700, 4060)) ||
        !(yield* p.until(() => !boss(), 1000))) return false;
    const won = p.life === 145;
    p.endFight(won);
    if (!won) return false;
    p.caption('The last daylight hit brings Hresvelgr down');
    if (!(yield* p.until(() => p.story === 83, 570))) return false;
    yield* p.wait(30);
    return p.scene === 3588 && p.story === 83 && p.life === 145 && !boss() &&
      p.frame - start <= 3800 && p.summary().strikes === 0;
  },
};
