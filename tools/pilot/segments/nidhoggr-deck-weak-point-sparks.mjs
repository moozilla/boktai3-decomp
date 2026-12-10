import secondPhase from './nidhoggr-deck-second-phase.mjs';
import defeat from './nidhoggr-deck-defeat.mjs';
import { readObserver } from '../observer_read.mjs';

const bossAddress = 0x0200e9d4;

// Bank 0045: the deck Nidhoggr's second phase (nidhoggr-deck-second-phase), then the gun with
// lens 4 (Player_GetAttackAttributeFlags mode 4: element 0x10, every Nidhoggr part's weakness,
// statRewardFlags 16) on the first weak point when the bridge lands. A weak hit sets the
// collider's costFlags to 4 (Collision_CalculateDamageResponse), and Nidhoggr_ReceivePartContact
// then calls Nidhoggr_EmitSparks (SparkParticle_Spawn at the hit). The sword hits of the other
// Nidhoggr recipes are neutral (costFlags 1).
// Reviewed: observer nidhoggr-deck-sparks-v1 at the start, at every change of the boss mode,
// state, group health, either weak point's cost or cost flags or the spark pool (and every
// 30 polls) from the crossing on, and at the close.
const OBSERVER = 'nidhoggr-deck-sparks-v1';

export default {
  id: 'nidhoggr-deck-weak-point-sparks',
  title: 'Nidhoggr - the weak points under the lens their element fears',
  save: secondPhase.save,
  rawBattery: true,
  witnesses: defeat.witnesses.concat([
    { name: 'deck Nidhoggr mode, state and background', address: bossAddress + 0x7249, size: 3 },
  ]),
  *play(p) {
    if (!(yield* secondPhase.play(p, { continuous: false }))) return false;
    const boss = () => p.read(bossAddress, 'struct Nidhoggr');
    const log = (...a) => process.env.PILOT_LOG && console.log(p.frame, p.life, JSON.stringify(p.position), 'mode', boss().mode, 'state', boss().state,
      'hp', boss().groupHp.join('/'), 'bg', boss().bgMode, ...a);
    const fields = () => readObserver(p, OBSERVER);
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
    }
    let pending = null, watching = false;
    const key = f => [f.scene, f.mode, f.state, f.groupHp0, f.groupHp1, f.life, f.cost0, f.costFlags0,
      f.cost1, f.costFlags1, f.sparkPool].join();
    p.onSample = () => {
      if (!watching) return;
      if (pending && p.frame <= pending.frame) pending = null;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const f = fields(), last = p.reviews[p.reviews.length - 1];
      if (!last || key(f) !== key(last) || p.tick - last.tick >= 30) pending = { f, tick: p.tick, frame: p.frame };
    };
    yield* sample();
    if (boss().mode !== 5) return false;
    p.caption('Fit lens 4 to the gun: Nidhoggr\'s weak points fear its element');
    if (!(yield* p.equipLens(4)).done || p.status().player?.weapon.lens !== 4) { log('lens'); return false; }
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
    p.beginFight('Nidhoggr bridge, lens 4');
    if (!(yield* walk(4420, 3070)) || !(yield* waitUntil(562))) { log('wait1'); return false; }
    p.caption('Wait outside the bridge landing area');
    if (!(yield* walk(4400, 2944)) || !(yield* walk(4112, 2944)) || !(yield* waitUntil(804))) { log('wait2'); return false; }
    if (boss().mode !== 6 || boss().state < 2 || boss().state > 3) { log('bridge'); return false; }
    p.caption('Cross once it lands and shoot the first weak point');
    if (!(yield* p.until(() => boss().attackActive, 200))) { log('active'); return false; }
    watching = true;
    if (!(yield* walk(3180, 2944)) || !boss().attackActive) { log('cross'); return false; }
    if (!(yield* walk(3104, 2620))) { log('to point'); return false; }
    // Shoot only when a trial from here lands; otherwise wait a moment.
    const before = boss().groupHp[0];
    let landed = false;
    for (let delay = 0; delay < 80 && !landed; delay += 4) {
      p.checkpoint('shot');
      yield* p.wait(delay);
      yield* p.strike({ x: 2880, z: 2432 });
      yield* p.wait(20);
      landed = p.life === 320 && boss().groupHp[0] < before;
      p.rewind('shot');
      if (landed) {
        yield* p.wait(delay);
        yield* p.strike({ x: 2880, z: 2432 });
        yield* p.wait(20);
      }
    }
    log('shot', landed);
    if (!landed || p.life !== 320 || boss().groupHp[0] >= before) return false;
    yield* p.wait(30);
    p.caption('Back to the deck before the bridge retracts');
    if (!(yield* walk(3190, 2890)) || !(yield* walk(4124, 2890))) { log('back'); return false; }
    p.endFight(p.life === 320);
    watching = false;
    yield* sample();
    const score = p.summary();
    return p.life === 320 && score.strikes === score.connected && !score.healingItems;
  },
};
