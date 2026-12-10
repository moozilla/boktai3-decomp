// Probe: bank 0045, the deck Nidhoggr. After the second cannon phase the trance gauge is full
// (1000) and ability 2 is owned. Dark Fang bites through PlayerGrab_Hit, which calls the target's
// onTarget: for every Nidhoggr part that is Nidhoggr_ApplyPartDamage (TargetRegistry_RegisterSceneActor
// in Nidhoggr_InitParts). Sword and gun hits go through Nidhoggr_ReceivePartContact instead.
// Plan: the sparks segment's bridge wait, transform on the deck (trial first), cross when the
// bridge lands, then try a bite from a few spots/delays and log the weak points' group health.
import secondPhase from '../segments/nidhoggr-deck-second-phase.mjs';
import { fang } from '../tactics/dark-trance.mjs';

const BOSS = 0x0200e9d4;
const SPOTS = (process.env.SPOTS ?? '3104,2620;3180,2944;3000,2700').split(';').map(s => s.split(',').map(Number));
export default {
  save: secondPhase.save,
  rawBattery: true,
  *play(p) {
    if (!(yield* secondPhase.play(p, { continuous: false }))) return 'second phase failed';
    const me = () => p.observe().player;
    const boss = () => p.read(BOSS, 'struct Nidhoggr');
    const log = (...a) => console.log(p.frame, 'life', p.life, JSON.stringify(p.position), 'mode', boss().mode,
      'state', boss().state, 'hp', boss().groupHp.join('/'), 'blife', boss().life, 'act', me()?.actionMode,
      'pm', me()?.mode, 'gauge', me()?.tranceGauge,
      'tflags', [0, 1, 22, 23].map(i => p.read(BOSS + 0x6f60 + 16 * i, 'struct MotionTarget').flags.toString(16)).join('/'), ...a);
    const start = p.frame;
    const walk = function* (x, z) {
      return (yield* p.act('walk', { x, z, frames: 130, tolerance: 16 })).ok && p.life === 320;
    };
    const waitUntil = function* (elapsed) {
      const remaining = start + elapsed - p.frame;
      if (remaining < 0) return false;
      yield* p.wait(remaining);
      return p.life === 320;
    };
    if (!(yield* p.selectAbility(2))) return 'no ability';
    p.beginFight('bridge fang');
    if (!(yield* walk(4420, 3070)) || !(yield* waitUntil(562))) { log('wait1'); return 'w1'; }
    if (!(yield* walk(4400, 2944)) || !(yield* walk(4112, 2944))) { log('wait2'); return 'w2'; }
    const tAt = Number(process.env.TAT ?? 690);
    if (!(yield* waitUntil(tAt))) { log('wt'); return 'wt'; }
    yield* p.hold('l', 2);
    yield* p.wait(110);
    log('transformed');
    if (!(yield* waitUntil(804))) { log('wait3'); return 'w3'; }
    if (!(yield* p.until(() => boss().attackActive, 200))) { log('active'); return 'active'; }
    log('bridge active');
    p.checkpoint('cross');
    for (const [x, z] of SPOTS) {
      for (const delay of [0, 8, 16, 32]) {
        p.rewind('cross');
        if (!(yield* walk(3180, 2944))) { log('cross fail', x, z); continue; }
        if ((x !== 3180 || z !== 2944) && !(yield* walk(x, z))) { log('spot fail', x, z); continue; }
        yield* p.wait(delay);
        const before = boss().groupHp.join('/');
        yield* fang(p, 'left');
        yield* p.wait(30);
        log('try', x, z, delay, 'before', before);
      }
    }
    return 'done';
  },
};
