// Probe: the interior Nidhoggr duel (bank 0046). Log when the duel's damage collider is open
// (flags 4 clear), with the minion count, burst and stun, while Django keeps clear; with
// TRANCE=1 Django transforms first and tries a Dark Fang whenever the collider is open.
import { lookaheadFight } from '../tactics/lookahead.mjs';
import { transformWhenSafe } from '../tactics/dark-trance.mjs';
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
    const st = () => {
      const a = p.read(BOSS, 'struct GridAttackActor');
      const pool = a.contactPool ? p.read(a.contactPool, 'struct ContactSequenceOwner') : null;
      const burst = a.contactBurst ? p.read(a.contactBurst, 'struct ContactBurst') : null;
      return { state: a.state, flags: a.flags.toString(16), stun: a.stun, hp: a.health, limit: a.contactCountLimit,
        minions: pool?.activeCount, burst: burst?.enabled, mode: me()?.mode, phase: me()?.phase, am: me()?.actionMode,
        life: p.life, x: a.transform?.position?.x, z: a.transform?.position?.z };
    };
    let last = '';
    p.onSample = () => {
      const s = st();
      const k = `${s.state} ${s.flags} ${s.minions} ${s.burst} ${s.am}`;
      if (k !== last) { console.log(p.frame, JSON.stringify(s)); last = k; }
    };
    if (process.env.TRANCE) {
      const ok = yield* transformWhenSafe(p, { frames: 600, horizon: 60 });
      console.log('transform', ok, p.frame);
    }
    yield* lookaheadFight(p, { target: () => null, done: () => false, frames: Number(process.env.FRAMES ?? 1500), horizon: 60 });
    console.log('end', JSON.stringify(st()), p.position);
    return true;
  },
};
