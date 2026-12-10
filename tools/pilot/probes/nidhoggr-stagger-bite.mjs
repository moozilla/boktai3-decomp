// Probe: the interior Nidhoggr duel (bank 0046). Sword strikes (as nidhoggr-duel) until the
// boss staggers (state 7, NidhoggrDuel_UpdateStaggerState: all minions die), Dark Trance during
// the stagger, then Dark Fang. The fang only takes hold while the boss carries flag 0x40
// (SceneActors_UpdateEffects clears the target entry's disable bit then; the burst clears 0x40).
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
    const raw = () => p.read(BOSS, 'struct GridAttackActor');
    const boss = () => p.observe().enemies.find(e => e.id === BOSS && e.form === 'interior');
    let last = '';
    p.onSample = () => {
      const a = raw();
      const k = `${a.state} ${(a.flags & 0x44).toString(16)} am${me()?.actionMode} m${me()?.mode}.${me()?.phase}`;
      if (k !== last) { console.log(p.frame, k, 'hp', a.health, 'life', p.life); last = k; }
    };
    yield* p.selectAbility(2);
    yield* p.act('walk', { x: 2944, z: 2990, frames: 90, tolerance: 16 });
    let strikes = 0, staggered = false;
    const hook = p.onSample;
    p.onSample = () => { hook(); if (raw().state === 7) staggered = true; };
    function* trial(label) {
      p.checkpoint('s');
      for (const delay of [0, 2, 4, 8]) {
        p.rewind('s');
        yield* p.wait(delay);
        yield* p.hold('l', 2);
        yield* p.until(() => me()?.actionMode === 1, 200);
        yield* p.until(() => me()?.mode === 0, 60);
        const free = p.frame;
        const b = boss();
        const key = b && toward(p.position, b);
        if (key) yield* p.hold(key, 1);
        yield* p.hold('b', 2);
        const states = new Set();
        for (let i = 0; i < 150; i++) { yield* p.wait(1); states.add(raw().state); }
        console.log(label, 'delay', delay, 'free', free, 'states', [...states].join(','), 'hp', raw().health, 'life', p.life);
      }
      p.rewind('s');
    }
    while (strikes < 9) {
      if (!(yield* p.until(() => boss()?.vulnerable, 60))) break;
      staggered = false;
      yield* p.strike(boss());
      strikes++;
      console.log('strike', strikes, p.frame, 'staggered', staggered);
      if (process.env.WATCH && staggered) {
        yield* p.hold('l', 2);
        const pool = () => p.read(parseInt(raw().contactPool, 16), 'struct ContactSequenceOwner').activeCount;
        let k0 = '';
        for (let i = 0; i < Number(process.env.WATCH); i++) {
          yield* p.wait(1);
          const k = `minions ${pool()} attackCount ${raw().attackCount}/${raw().attackLimit} action ${raw().action}`;
          if (k !== k0) { console.log(p.frame, k); k0 = k; }
        }
        break;
      }
      if (!process.env.WATCH) yield* trial(`after strike ${strikes}${staggered ? ' (stagger)' : ''}`);
    }
    return true;
  },
};
