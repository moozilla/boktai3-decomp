// Probe: the interior Nidhoggr duel (bank 0046). Let the first grid attack raise its minions
// (the burst closes the boss), strike the burst once, cut the minions with the lookahead until
// the burst drops (NidhoggrDuel_UpdateCollidersAndPalette: no more than contactCountLimit
// active), then Dark Trance at once and Dark Fang while the boss carries flag 0x40.
import { lookaheadFight } from '../tactics/lookahead.mjs';
import { toward } from '../pilot.mjs';

const BOSS = 0x0200de24;
export function nidhoggrReaders(p) {
  const me = () => p.observe().player;
  const raw = () => p.read(BOSS, 'struct GridAttackActor');
  const boss = () => p.observe().enemies.find(e => e.id === BOSS && e.form === 'interior');
  const burst = () => p.read(parseInt(raw().contactBurst, 16), 'struct ContactBurst');
  const minions = () => {
    const pool = parseInt(raw().contactPool, 16);
    return Array.from({ length: 8 }, (_, i) => p.read(pool + 52 + i * 280, 'struct ContactSequenceActor'))
      .map((a, i) => ({ i, active: a.active, state: a.state, x: a.position.x, z: a.position.z }))
      .filter(a => a.active && a.state === 2);
  };
  const nearest = () => minions().map(a => ({ ...a, d: Math.hypot(a.x - p.position.x, a.z - p.position.z) }))
    .sort((a, b) => a.d - b.d)[0] ?? null;
  return { me, raw, boss, burst, minions, nearest };
}

export default {
  save: 'build/saves/0046.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(30);
    p.beginSegment();
    p.beginFight('duel');
    const { me, raw, boss, burst, minions, nearest } = nidhoggrReaders(p);
    const damage = () => p.summary().rooms.reduce((t, r) => t + r.damage, 0);
    let last = '';
    p.onSample = () => {
      const a = raw(), b = burst();
      const k = `${a.state} ${(a.flags & 0x44).toString(16)} burst${b.enabled}${b.contactTimer ? '*' : ''} m${minions().length} am${me()?.actionMode}`;
      if (k !== last) { console.log(p.frame, k, 'life', p.life); last = k; }
    };
    yield* p.selectAbility(2);
    yield* lookaheadFight(p, { target: () => null, done: () => burst().enabled, frames: 400, horizon: 60 });
    console.log('burst up', p.frame, 'damage', damage());
    // Strike the burst (the boss's own position).
    yield* lookaheadFight(p, { target: boss, done: () => burst().contactTimer > 0, frames: 400, horizon: 60,
      effect: () => -burst().contactTimer, seek: { after: 8, frames: [8, 16, 24, 32] } });
    console.log('burst struck', p.frame, burst().contactTimer, 'damage', damage());
    yield* lookaheadFight(p, { target: nearest, done: () => !burst().enabled, frames: 2000, horizon: 60,
      effect: () => minions().length, seek: { after: 8, frames: [8, 16, 24, 32, 48] } });
    console.log('burst down', p.frame, !burst().enabled, 'damage', damage(), 'state', raw().state, 'flags', raw().flags.toString(16));
    p.checkpoint('d');
    for (const delay of [0, 4, 8, 16]) {
      p.rewind('d');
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
      console.log('delay', delay, 'free', free, 'states', [...states].join(','), 'hp', raw().health, 'damage', damage());
    }
    return true;
  },
};
