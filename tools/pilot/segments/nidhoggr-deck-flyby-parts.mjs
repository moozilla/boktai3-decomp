import secondPhase from './nidhoggr-deck-second-phase.mjs';
import defeat from './nidhoggr-deck-defeat.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';
import { readObserver } from '../observer_read.mjs';

const bossAddress = 0x0200e9d4;

// nidhoggr-deck-flyby's take again (bank 0045, the same inputs and tactics), sampled by an observer
// of the two weak points' body rows (22, 23) instead of the actor reviews. The weak points are
// wounded but left standing on each bridge, so their damage stages (1-3) hold through the two
// fly-bys, where the body plays its background-mode-1 part animations
// (Nidhoggr_SelectRandomPart22Animation / Part23Animation: state 0x3f + c / 0x39 + c,
// Nidhoggr_UpdateOneShotAnimation2F..3A), and every hit restarts the alternate ones
// (0x22 + c / 0x2a + c: OneShotAnimation18..1B, PartAnimation1C..25); c is a counter that steps by
// 1-4 and wraps after 5.
// Reviewed: observer nidhoggr-deck-parts-v1 at the start, at every change of the boss mode,
// state, background mode, group health or either row's part state, init or done flag (and every
// 60 polls) through the fight, and at the close in 4915.
const OBSERVER = 'nidhoggr-deck-parts-v1';

export default {
  id: 'nidhoggr-deck-flyby-parts',
  title: 'Nidhoggr - the fly-by, the weak points\' part animations',
  save: secondPhase.save,
  rawBattery: true,
  clipRanges: [[4296, 5500], [6100, 6760], [8426, 9278]],
  witnesses: defeat.witnesses.concat([
    { name: 'deck Nidhoggr mode, state and background', address: bossAddress + 0x7249, size: 3 },
  ]),
  *play(p) {
    if (!(yield* secondPhase.play(p, { continuous: false }))) return false;
    const start = p.frame;
    const boss = () => p.read(bossAddress, 'struct Nidhoggr');
    const log = (...a) => process.env.PILOT_LOG && console.log(p.frame, p.life, JSON.stringify(p.position), 'mode', boss().mode, 'state', boss().state,
      'hp', boss().groupHp.join('/'), boss().life, 'bg', boss().bgMode, ...a);
    log('start');
    const fields = () => readObserver(p, OBSERVER);
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
    }
    let pending = null, watching = false;
    const key = f => [f.scene, f.mode, f.state, f.bgMode, f.groupHp0, f.groupHp1, f.life,
      f.part22State, f.part22Init, f.part22Done, f.part23State, f.part23Init, f.part23Done].join();
    p.onSample = () => {
      if (!watching) return;
      if (pending && p.frame <= pending.frame) pending = null;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const f = fields(), last = p.reviews[p.reviews.length - 1];
      if (!last || key(f) !== key(last) || p.tick - last.tick >= 60) pending = { f, tick: p.tick, frame: p.frame };
    };
    yield* sample();
    watching = true;
    if (boss().mode !== 5 || p.status().player?.weapon.sword !== 19) return false;
    const walk = function* (x, z) {
      return (yield* p.act('walk', { x, z, frames: 130, tolerance: 16 })).ok && p.life === 320;
    };
    const waitUntil = function* (elapsed) {
      const remaining = start + elapsed - p.frame;
      if (remaining < 0) return false;
      yield* p.wait(remaining);
      return p.life === 320;
    };
    p.beginFight('Nidhoggr bridge and fly-by');
    if (!(yield* walk(4420, 3070)) || !(yield* waitUntil(562))) return false;
    p.caption('Wait outside the bridge landing area');
    if (!(yield* walk(4400, 2944)) || !(yield* walk(4112, 2944)) ||
        !(yield* waitUntil(804))) return false;
    log('bridge');
    if (boss().mode !== 6 || boss().state !== 2) return false;
    // Hits per weak point on each bridge. Partly damaged weak points keep
    // their damage stage (1-3) through the fly-by, where the body plays its
    // background-mode-1 part animations.
    const plans = [[4, 4], [3, 3], [3, 3]];
    for (let visit = 0; visit < plans.length; visit++) {
      if (visit) {
        p.caption('The bridge is down again. Cross back over');
        if (!(yield* walk(4124, 2944))) return false;
        if (!(yield* p.until(() => boss().attackActive, 200))) return false;
      } else p.caption('Cross once it lands. Wound both weak points, but keep them standing');
      log('bridge', visit);
      if (!(yield* walk(3180, 2944)) || !boss().attackActive) { log('cross'); return false; }
      for (const [slot, x, targetX] of [[0, 3104, 2880], [1, 3190, 3200]]) {
        if (!(yield* walk(x, 2620))) { log('to point', slot); return false; }
        for (let strike = 0; strike < plans[visit][slot]; strike++) {
          const before = boss().groupHp[slot];
          if (!boss().attackActive || before <= 0) { log('closed', slot, strike); return false; }
          // Strike only when a trial from here lands; otherwise wait a moment.
          let landed = false;
          for (let delay = 0; delay < 60 && !landed; delay += 4) {
            p.checkpoint('strike');
            yield* p.wait(delay);
            yield* p.strike(strike === 0 ? { x: targetX, z: 2432 } : undefined);
            landed = p.life === 320 && boss().groupHp[slot] < before;
            p.rewind('strike');
            if (landed) {
              yield* p.wait(delay);
              yield* p.strike(strike === 0 ? { x: targetX, z: 2432 } : undefined);
            }
          }
          if (p.life !== 320 || boss().groupHp[slot] >= before) { log('miss', slot, strike); return false; }
        }
      }
      log('struck', visit);
      if (visit === plans.length - 1) break;
      p.caption('Back to the deck before the bridge retracts');
      if (!(yield* walk(3190, 2890)) || !(yield* walk(4124, 2890))) return false;
      if (!(yield* p.until(() => boss().mode === 10, 600))) { log('no flyby'); return false; }
      log('flyby', visit);
      p.caption('Nidhoggr circles the ship. Keep clear of its fire');
      const fight = yield* lookaheadFight(p, { target: () => null, done: q => boss().mode === 6 && boss().state >= 2,
        frames: 2400, horizon: 40 });
      log('after flyby', JSON.stringify(fight));
      if (!fight.done || p.life !== 320) return false;
    }
    if (boss().groupHp[0] || boss().groupHp[1]) return false;
    p.caption('Both weak points are down. Get off the bridge');
    if (!(yield* walk(3190, 2890))) { log('walk1'); return false; }
    if (!(yield* walk(4124, 2890))) { log('walk2'); return false; }
    if (!(yield* p.until(() => boss().mode === 12, 400))) { log('no 12'); return false; }
    log('mode 12');
    p.caption('The ship is clear. Follow Nidhoggr inside');
    if (!(yield* p.until(() => p.scene === 4915, 400))) return false;
    yield* p.wait(26);
    const complete = p.scene === 4915 && p.life === 320;
    p.endFight(complete);
    log('inside');
    watching = false;
    yield* sample();
    const score = p.summary();
    return complete && score.strikes === score.connected && !score.healingItems;
  },
};
