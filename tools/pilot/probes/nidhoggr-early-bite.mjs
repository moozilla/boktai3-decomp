// Probe: the interior Nidhoggr duel (bank 0046). Dark Trance at once (the gauge starts full),
// then Dark Fang at the boss while his damage collider is still open (before the first grid
// attack raises minions and the burst closes it). Tries each walk length / bite delay and
// logs the boss state (5 = NidhoggrDuel_UpdateDamageHold) per trial.
import { toward } from '../pilot.mjs';

const BOSS = 0x0200de24;
export default {
  save: 'build/saves/0046.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(30);
    p.beginSegment();
    p.beginFight('duel');
    const me = () => p.observe().player;
    const boss = () => p.read(BOSS, 'struct GridAttackActor');
    console.log('start', p.frame, me()?.tranceGauge, p.position, boss().transform.position);
    if (!(yield* p.selectAbility(2))) return 'no ability';
    p.checkpoint('b');
    for (const walk of [0, 24, 40]) {
      for (const delay of [0, 4]) {
        p.rewind('b');
        if (walk) yield* p.hold(toward(p.position, { x: 2944, z: 2688 }) || 'up', walk);
        yield* p.hold('l', 2);
        yield* p.until(() => me()?.actionMode === 1, 200);
        const black = p.frame;
        yield* p.until(() => me()?.mode === 0, 60);
        const free = p.frame;
        yield* p.wait(delay);
        yield* p.hold('b', 2);
        const states = new Set(); const modes = new Set(); let open = 0;
        for (let i = 0; i < 120; i++) {
          yield* p.wait(1);
          states.add(boss().state); modes.add(`${me()?.mode}.${me()?.phase}`);
          if (!(boss().flags & 4)) open = p.frame;
        }
        console.log('walk', walk, 'delay', delay, 'black', black, 'free', free, 'lastOpen', open, 'states', [...states].join(','), 'modes', [...modes].join(' '),
          'hp', boss().health, 'life', p.life, 'me', p.position.x, p.position.z);
      }
    }
    return true;
  },
};
