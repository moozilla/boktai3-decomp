// Short-horizon lookahead over ordinary pad inputs. Each decision tries a
// candidate input for a few frames, then checks whether some simple
// continuation (stand still or walk one of eight directions) keeps Django out
// of every damaging collider for the horizon. The trial frames are rewound;
// only the chosen input stays in the movie. A gun shot is taken only when the
// same trial shows it connecting, so the take does not spray missed shots.

const moves = ['down+right', 'down', 'down+left', 'left', 'up+left', 'up', 'up+right', 'right'];
// World direction of each key, matching toward() in pilot.mjs.
const vectors = { 'down+right': [1, 0], down: [1, 1], 'down+left': [0, 1], left: [-1, 1],
  'up+left': [-1, 0], up: [-1, -1], 'up+right': [0, -1], right: [1, -1] };

function measure(p) {
  const s = p.summary();
  return { damage: s.rooms.reduce((t, r) => t + r.damage, 0), area: s.attackAreaFrames,
    attacks: s.attacks, strikes: s.strikes, scene: p.scene, life: p.life };
}

function* trial(p, label, steps, effect = null) {
  p.checkpoint(label);
  const before = measure(p), from = p.position, was = effect?.(p);
  for (const step of steps) yield* step();
  const after = measure(p), to = p.position, now = effect?.(p);
  p.rewind(label);
  return { damage: after.damage - before.damage, area: after.area - before.area,
    // Only attacks started inside the trial count, not a shot still in flight.
    hits: after.attacks.slice(before.strikes).filter(a => a.hit).length, strikes: after.strikes - before.strikes,
    left: after.scene !== before.scene || !after.life, effective: !effect || now < was,
    moved: from && to ? Math.hypot(to.x - from.x, to.z - from.z) : 0 };
}

const hold = (p, keys, frames) => function* () { yield* p.hold(keys, frames); };

// Two-leg continuations: half the horizon in one direction, then turn 90
// degrees. A homing shot follows any straight line; a turn can shake it.
const turns = order => order.flatMap((d, i) => [[d, moves[(moves.indexOf(d) + 2) % 8]], [d, moves[(moves.indexOf(d) + 6) % 8]]]);
let twoLeg = false;
export function setTwoLegContinuations(on) { twoLeg = on; }

// Play `limit` frames of a continuation planned over `frames`.
const holdCont = (p, cont, frames, limit = frames) => function* () {
  if (Array.isArray(cont)) {
    const half = frames >> 1;
    yield* p.hold(cont[0], Math.min(half, limit));
    if (limit > half) yield* p.hold(cont[1], limit - half);
  } else yield* p.hold(cont, limit);
};

// The first continuation that stays clear, or the least costly one.
function* safest(p, label, action, horizon, order = moves, effect = null) {
  let best = null;
  const options = [0, ...order, ...(twoLeg && order.length ? turns(order) : [])];
  for (const cont of options) {
    const r = yield* trial(p, label, [action, holdCont(p, cont, horizon)], effect);
    const cost = (r.left ? 1e6 : 0) + r.damage * 1000 + r.area;
    if (!best || cost < best.cost) best = { ...r, cost, cont };
    if (cost === 0) break;
  }
  return best;
}

// Octant key whose world direction points from the player at the target, or
// null when the target is not close to one of the eight shot lines.
export function shotLine(from, to, tolerance) {
  const dx = to.x - from.x, dz = to.z - from.z;
  for (const key of moves) {
    const [vx, vz] = vectors[key];
    const length = Math.hypot(vx, vz);
    const along = (dx * vx + dz * vz) / length;
    const across = Math.abs(dx * vz - dz * vx) / length;
    if (along > 0 && across <= tolerance) return key;
  }
  return null;
}

// options.target(p) -> {x,z} | null, options.done(p) -> bool,
// options.prefer(p) -> ordered move keys for repositioning (optional),
// options.approach(p) -> a move key to close in while standing still is safe
// (optional; taken only when its own trial is clear).
// options.commit: after an attack, play the continuation its trial verified
// for shotWait frames instead of re-planning every step. A sword swing turns
// toward a direction held during its windup, so a re-planned sidestep can
// make a swing that connected in its trial miss in the take.
// options.attackHorizon: frames after an attack that its trial must keep clear
// (default the horizon). A struck skeleton's reply lands about 55 frames after
// the swing, while Django is still locked in it: a 50-frame check passes the
// swing and every option afterwards is a hit.
// options.escape: when no simple continuation stays clear (cornered between two
// enemies, a reply already wound up), search two-leg escapes: walk each of the
// eight directions for each of escape.legs frames, then any simple
// continuation for the horizon; play the first leg of the cheapest. Used
// before options.rescue.
// options.unavoidable(p) -> bool: damage everyone takes right now whatever
// Django does (a screen-wide drain): while true, standing still is trialed
// first and its cost is the bar an attack or approach must not exceed,
// instead of zero.
// options.attack(p, key) -> a generator for one attack toward octant `key`
// (optional; the default faces and presses B once).
// options.effect(p) -> a number that a useful attack lowers (such as the
// target's HP); when given, an attack is taken only if its trial lowers it,
// so a hit on a minion or a guarded part does not count.
// options.seek = { after, frames }: once standing still has been safe for
// `after` frames without an attack, try walking `frames` frames (a number
// or a list of lengths, shortest first) in each
// direction followed by an attack toward the target, and walk the first
// direction whose trial connects with no damage or attack-area contact.
export function* lookaheadFight(p, { target, done, frames, step = 4, horizon = 40, shotWait = 26,
  tolerance = 64, gunReady = () => true, prefer = () => moves, approach = () => null, commit = false,
  seek = null, attack = null, effect = null, rescue = null, escape = null, attackHorizon = horizon, label = 'lookahead',
  unavoidable = () => false }) {
  const end = p.frame + frames;
  // PILOT_TRACE=1: log each played decision that cost life (stderr), with the
  // trial's own verdict, to see why a verified choice was hit.
  const trace = process.env.PILOT_TRACE === '1';
  let lifeWas = p.life, history = [];
  const traced = (kind, r) => { history = [...history.slice(-14), { kind, f: p.frame, life: p.life, cost: r?.cost, damage: r?.damage, cont: r?.cont,
    me: p.position && [p.position.x, p.position.z], foes: trace ? p.observe().enemies.map(e => [e.x, e.z, e.tell, e.animation]) : undefined }]; };
  const check = () => {
    if (trace && p.life < lifeWas) process.stderr.write(JSON.stringify({ hit: lifeWas - p.life, f: p.frame, history,
      me: p.position && [p.position.x, p.position.z], foes: p.observe().enemies.map(e => [e.kind, e.x, e.z, e.life, e.tell, e.animation]) }) + '\n');
    lifeWas = p.life;
  };
  let shots = 0, holds = 0, moved = 0, pending = -1, pendingUntil = 0, attacked = p.frame;
  while (p.frame < end && !done(p)) {
    check();
    const t = target(p);
    // Wait for the previous shot to leave the gun before trying the next.
    if (pending >= 0 && (measure(p).strikes > pending || p.frame > pendingUntil)) pending = -1;
    const bar = unavoidable(p) ? (yield* safest(p, label, hold(p, 0, step), horizon)).cost : 0;
    const key = t && pending < 0 && gunReady(p) && shotLine(p.position, t, tolerance);
    if (key) {
      const shoot = attack ? () => attack(p, key) :
        function* () { yield* p.hold(key, 1); yield* p.hold('b', 2); yield* p.wait(1); };
      // A committed attack is checked over the full horizon: the reply to a
      // swing can land after the follow-through.
      const r = yield* safest(p, label, shoot, commit ? Math.max(shotWait, attackHorizon) : shotWait, moves, effect);
      if (r.cost <= bar && r.hits > 0 && r.strikes > 0 && r.effective) {
        traced('attack', r);
        pending = measure(p).strikes;
        pendingUntil = p.frame + shotWait;
        yield* shoot();
        if (commit) yield* holdCont(p, r.cont, Math.max(shotWait, attackHorizon), shotWait)();
        shots++;
        attacked = p.frame;
        continue;
      }
    }
    const still = yield* safest(p, label, hold(p, 0, step), horizon);
    if (still.cost <= bar) {
      const closer = approach(p);
      const ahead = closer && (yield* safest(p, label, hold(p, closer, step), horizon, []));
      // Only a step that is clear and actually moves Django; a wall stops it.
      if (ahead && ahead.cost <= bar && ahead.moved >= step) {
        traced('approach', ahead);
        yield* p.hold(closer, step);
        moved++;
        continue;
      }
      if (seek && t && p.frame - attacked >= seek.after) {
        const strikeAfter = function* () {
          const aim = target(p);
          if (!aim) return;
          const line = shotLine(p.position, aim, Infinity);
          if (line) yield* p.hold(line, 1);
          yield* p.hold('b', 2);
          yield* p.wait(1);
        };
        let found = null;
        for (const length of [].concat(seek.frames)) {
          for (const dir of moves) {
            const r = yield* trial(p, label, [hold(p, dir, length), strikeAfter, hold(p, 0, shotWait)]);
            if (!r.left && !r.damage && !r.area && r.hits > 0) { found = [dir, length]; break; }
          }
          if (found) break;
        }
        attacked = p.frame;
        if (found) {
          traced('seek', { cont: found });
          yield* p.hold(found[0], found[1]);
          moved++;
          continue;
        }
      }
      traced('wait', still);
      yield* p.wait(step);
      holds++;
      continue;
    }
    let best = still, bestKey = 0;
    for (const dir of prefer(p)) {
      const r = yield* safest(p, label, hold(p, dir, step), horizon);
      if (r.cost < best.cost) { best = r; bestKey = dir; }
      if (r.cost === 0) break;
    }
    if (best.cost > 0 && escape) {
      let found = null;
      for (const length of [].concat(escape.legs ?? [8, 16])) {
        for (const dir of moves) {
          const r = yield* safest(p, label, hold(p, dir, length), horizon);
          if (!found || r.cost < found.cost) found = { ...r, dir, length };
          if (r.cost === 0) break;
        }
        if (found.cost === 0) break;
      }
      if (found.cost < best.cost) {
        traced('escape', { ...found, cont: [found.dir, found.length, found.cont] });
        yield* p.hold(found.dir, found.length);
        moved++;
        continue;
      }
    }
    // options.rescue(p): a deeper search to play when no simple
    // continuation stays clear; it returns false when it found nothing.
    if (best.cost > 0 && rescue && (yield* rescue(p))) {
      moved++;
      continue;
    }
    traced('dodge', { ...best, cont: [bestKey, best.cont] });
    yield* p.hold(bestKey, step);
    moved++;
  }
  check();
  return { shots, holds, moved, done: done(p) };
}
