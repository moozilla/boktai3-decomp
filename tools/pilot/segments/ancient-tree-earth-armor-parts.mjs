import { lookaheadFight } from '../tactics/lookahead.mjs';
import { toward } from '../pilot.mjs';
import { readObserver } from '../observer_read.mjs';

const earthArmor = p => p.observe().enemies.find(e => e.kind === 'Armor' && e.type === 2);

// Advance any message until `ready` holds and Django has control.
function* takeControl(p, ready, limit = 400) {
  for (let i = 0; i < limit; i++) {
    const room = p.observe();
    if (room.dialogue.open) { yield* p.tap('a', 12); continue; }
    if (ready(p) && room.player?.x && !(room.player.flags & 0x40000)) return true;
    yield* p.wait(8);
  }
  return false;
}

// ancient-tree-earth-armor's take again (bank 0021, the same inputs and tactics), sampled by an
// observer of the Armor's behavior and its three parts instead of the actor reviews. The parts'
// rain (behavior 31, Armor_UpdateAction10Sequence) queues them (Armor_QueueFallingParts), each
// starts its descent (Armor_InitPartDescent: update = Armor_UpdatePartDescent), lands
// (update = Armor_UpdatePartRebound) and bounces; the defeat is the alternate death
// (behavior 40, Armor_UpdateAlternateDeathSequence: action 0x2e, then Armor_FinalizeDefeat).
// Reviewed: observer armor-parts-v1 at the start, at every change of the behavior, its phase,
// the action, a part's update callback, height or action (and every 60 polls), and at the close.
const OBSERVER = 'armor-parts-v1';

// Bank 0021 continues in 3466 facing the Earth Armor (kind 2, decision
// Armor_UpdateAxisAttackDecision, 836 HP). Played on the unchanged bank
// battery (`rawBattery`), so the recipe needs no sensor-baseline edit.
// In its grid mode the Armor drops its parts (behavior 10, then 11/12) when
// it ends a walk lined up with Django two or three cells away; stepping
// up+right as it starts the first walk sets that up. Below about half its
// life it comes apart (flags 0xB32 bit 0 clears) and changes tactics.
export default {
  id: 'ancient-tree-earth-armor-parts',
  title: 'Ancient Tree - Earth Armor rains its parts (the parts observed)',
  save: 'build/saves/0021.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    if (!(yield* takeControl(p, q => q.scene === 3466 && earthArmor(q)))) return false;
    const boss = earthArmor(p);
    if (p.story !== 75 || !boss || boss.life !== 836) return false;
    p.beginSegment();
    const fields = () => readObserver(p, OBSERVER);
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
    }
    let pending = null, watching = false;
    const key = f => [f.scene, f.behavior, f.behaviorPhase, f.action, f.part0Update, f.part0Y, f.part0Action,
      f.part1Update, f.part1Y, f.part1Action, f.part2Update, f.part2Y, f.part2Action].join();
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
    p.beginFight('Earth Armor');
    p.caption('Step off the axis so the Armor stops two cells short');
    yield* p.hold('up+right', 40);
    let dropped = false;
    for (let f = 0; f < 300 && !dropped; f++) {
      yield* p.wait(1);
      dropped = earthArmor(p)?.mode === 10;
    }
    if (!dropped) return false;
    p.caption('Fight until the Armor comes apart');
    const grid = q => { const a = earthArmor(q); return a && (q.u16(a.id + 0xb32) & 1); };
    const split = yield* lookaheadFight(p, { target: earthArmor, done: q => !grid(q), frames: 3000, horizon: 60 });
    if (!split.done || !earthArmor(p)) return false;
    // Apart, it counts frames spent away from Django and, past 300, rains its
    // parts down (behavior 31, Armor_UpdateAction10Sequence). Only evade.
    p.caption('Keep away until its parts rain down');
    // Walk away from it, bending toward the room's middle, whenever it is
    // within about 2.7 cells; the lookahead fight would stay too close.
    let rained = false;
    for (let i = 0; i < 300 && !rained; i++) {
      const a = earthArmor(p), q = p.status().player;
      if (!a || !q) return false;
      const away = { x: q.x + (q.x - a.x) + (2176 - q.x) * 0.6, z: q.z + (q.z - a.z) + (3200 - q.z) * 0.6 };
      if (Math.hypot(q.x - a.x, q.z - a.z) < 700) yield* p.hold(toward(q, away), 10);
      else yield* p.wait(10);
      rained = earthArmor(p)?.mode === 31;
    }
    const rain = { done: rained };
    if (!rain.done) return false;
    p.caption('Wait out the falling parts, then finish it');
    const fight = yield* lookaheadFight(p, { target: earthArmor, done: q => !earthArmor(q), frames: 6000, horizon: 60 });
    p.endFight(fight.done);
    if (!fight.done) return false;
    p.caption('The Earth Armor falls');
    if (!(yield* takeControl(p, () => true))) return false;
    // The ledger's boss observer follows the Armor task until it is removed.
    const task = () => p.tasks().some(t => !t.dead && t.update === 'Armor_Update');
    if (!(yield* p.until(() => !task(), 1200))) return false;
    yield* p.wait(40);
    watching = false;
    yield* sample();
    return true;
  },
};
