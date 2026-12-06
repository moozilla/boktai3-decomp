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

function* trial(p, label, steps) {
  p.checkpoint(label);
  const before = measure(p);
  for (const step of steps) yield* step();
  const after = measure(p);
  p.rewind(label);
  return { damage: after.damage - before.damage, area: after.area - before.area,
    // Only attacks started inside the trial count, not a shot still in flight.
    hits: after.attacks.slice(before.strikes).filter(a => a.hit).length, strikes: after.strikes - before.strikes,
    left: after.scene !== before.scene || !after.life };
}

const hold = (p, keys, frames) => function* () { yield* p.hold(keys, frames); };

// The first continuation that stays clear, or the least costly one.
function* safest(p, label, action, horizon, order = moves) {
  let best = null;
  for (const cont of [0, ...order]) {
    const r = yield* trial(p, label, [action, hold(p, cont, horizon)]);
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
// options.prefer(p) -> ordered move keys for repositioning (optional).
export function* lookaheadFight(p, { target, done, frames, step = 4, horizon = 40, shotWait = 26,
  tolerance = 64, gunReady = () => true, prefer = () => moves, label = 'lookahead' }) {
  const end = p.frame + frames;
  let shots = 0, holds = 0, moved = 0, pending = -1, pendingUntil = 0;
  while (p.frame < end && !done(p)) {
    const t = target(p);
    // Wait for the previous shot to leave the gun before trying the next.
    if (pending >= 0 && (measure(p).strikes > pending || p.frame > pendingUntil)) pending = -1;
    const key = t && pending < 0 && gunReady(p) && shotLine(p.position, t, tolerance);
    if (key) {
      const shoot = function* () { yield* p.hold(key, 1); yield* p.hold('b', 2); yield* p.wait(1); };
      const r = yield* safest(p, label, shoot, shotWait);
      if (r.cost === 0 && r.hits > 0 && r.strikes > 0) {
        pending = measure(p).strikes;
        pendingUntil = p.frame + shotWait;
        yield* shoot();
        shots++;
        continue;
      }
    }
    const still = yield* safest(p, label, hold(p, 0, step), horizon);
    if (still.cost === 0) { yield* p.wait(step); holds++; continue; }
    let best = still, bestKey = 0;
    for (const dir of prefer(p)) {
      const r = yield* safest(p, label, hold(p, dir, step), horizon);
      if (r.cost < best.cost) { best = r; bestKey = dir; }
      if (r.cost === 0) break;
    }
    yield* p.hold(bestKey, step);
    moved++;
  }
  return { shots, holds, moved, done: done(p) };
}
