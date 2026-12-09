import { toward } from '../pilot.mjs';
import { untilControl } from '../story.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';
import { fangOptions, transformAfterMove } from '../tactics/dark-trance.mjs';
import { takeControl } from '../tactics/iron-armor.mjs';

// Ancient Tree 3466: the Earth Armor (836 HP), story 74 to 75 (proc 3468 sets
// 75 when it falls). Django arrives with the trance gauge full; the Autopilot
// beat it only once it entered Dark Trance as soon as the gauge was full
// (notes/autopilot-continuous_2026-11-26.md "Armor in 3466"). The armor idles
// until struck and hits hard (8, then 32 in the approach recipe,
// notes/codex-earth-armor-approach_2026-12-02.md), so every move is chosen by
// the lookahead: transform only when the whole transformation is safe
// (transformAfterMove: the shortest move after which the whole transformation is safe), bite with Dark Fang only when the trial lands and
// nothing lands back; out of the trance, the sword the same way until the
// gauge is full again.
const fightFrames = Number(process.env.FIGHT ?? 9000);
const heal = Number(process.env.HEAL ?? 0);
const drainEvents = Number(process.env.DRAIN_EVENTS ?? 0);
const drainLife = Number(process.env.DRAIN_LIFE ?? 0);
const armor = p => p.observe().enemies.find(e => e.kind === 'Armor' && (e.life === undefined || e.life > 0)) ?? null;
const swing = function* (q, key) { yield* q.hold(key, 1); yield* q.hold('b', 2); yield* q.wait(1); };

export default {
  id: 'earth-armor',
  title: 'Ancient Tree: the Earth Armor in 3466 with Dark Trance',
  params: { fight: fightFrames, heal },
  // Dark Fang bites drain life back (the Dark Trance mechanic): declared from
  // the measured run (DRAIN_EVENTS, DRAIN_LIFE).
  policy: { healingItems: heal, lifeGainEvents: { drain: drainEvents }, lifeGainLife: { drain: drainLife } },
  *play(p) {
    const log = e => process.stderr.write(JSON.stringify({ f: p.frame, ...e }) + '\n');
    if (!(yield* untilControl(p, { log }))) return false;
    if (p.scene !== 3466 || p.story !== 74) { log({ stop: 'not at the Earth Armor', scene: p.scene, story: p.story }); return false; }
    p.beginSegment();
    if (!(yield* takeControl(p, q => armor(q), 600))) { log({ stop: 'no armor' }); return false; }
    const a0 = armor(p);
    log({ armor: { id: a0.id, type: a0.type, life: a0.life, x: a0.x, z: a0.z }, life: p.life, trance: p.observe().player?.tranceGauge });
    p.beginFight('Earth Armor');
    const end = p.frame + fightFrames;
    const near = q => { const t = armor(q); return t && Math.hypot(t.x - q.position.x, t.z - q.position.z) > 160 ? toward(q.position, t) : null; };
    const dark = () => p.observe().player?.actionMode === 1;
    while (armor(p) && p.frame < end) {
      if (!dark() && p.observe().player?.tranceGauge >= 1000) {
        p.caption('Become Black Django when the transformation is safe');
        yield* transformAfterMove(p, { frames: 600 });
        log({ transform: dark(), life: p.life, armor: armor(p)?.life });
        continue;
      }
      if (dark()) {
        p.caption('Dark Fang only when the bite lands and nothing lands back');
        yield* lookaheadFight(p, { ...fangOptions, target: armor, frames: 600, horizon: 60, approach: near,
          done: q => !armor(q) || q.observe().player?.actionMode !== 1 });
      } else {
        p.caption('Sword only when the swing lands and nothing lands back');
        yield* lookaheadFight(p, { target: armor, frames: 600, horizon: 60, shotWait: 24, tolerance: Infinity, commit: true,
          attack: swing, approach: near, seek: { after: 60, frames: 12 },
          done: q => !armor(q) || q.observe().player?.tranceGauge >= 1000 });
      }
      log({ armor: armor(p)?.life ?? 0, life: p.life, dark: dark(), trance: p.observe().player?.tranceGauge });
    }
    const done = !armor(p);
    p.endFight(done);
    log({ done, life: p.life });
    if (!done) return false;
    p.caption('The Earth Armor falls');
    return (yield* takeControl(p, q => q.story >= 75, 900)) && p.story >= 75;
  },
};
