// Cross a room of timed hazards (Ooze puddles, traps) to a door by
// lookahead. The terrain route to the door is planned once (the navigator's
// cell path, read in a rewound trial); Django then walks it in short legs.
// Before each leg a trial plays the leg and then a horizon of standing
// still or walking one of eight directions. The leg is taken when some
// continuation stays out of every damaging collider; otherwise Django waits
// in place if waiting is clear, or takes the clearest single step. Trial
// frames are rewound, so only the chosen inputs stay in the movie.
import { toward } from '../pilot.mjs';

const moves = ['down+right', 'down', 'down+left', 'left', 'up+left', 'up', 'up+right', 'right'];

function measure(p) {
  const s = p.summary();
  return { damage: s.rooms.reduce((t, r) => t + r.damage, 0), area: s.rooms.reduce((t, r) => t + r.attackAreaFrames, 0) };
}

function* trial(p, steps, label) {
  p.checkpoint(label);
  const before = measure(p), scene = p.scene, from = p.position;
  let crossed = false;
  for (const step of steps) {
    yield* step();
    if (p.scene !== scene) { crossed = true; break; }
  }
  const after = measure(p), to = p.position;
  p.rewind(label);
  const damage = after.damage - before.damage, area = after.area - before.area;
  return { damage, area, crossed, cost: damage * 1000 + area,
    moved: from && to && !crossed ? Math.hypot(to.x - from.x, to.z - from.z) : 0 };
}

function* clearest(p, first, horizon, label, onward = null, order = [0, ...moves], reachAhead = horizon) {
  let best = null;
  // Continuations: keep walking the route (onward), stand still, or walk one way.
  // Onward continuations walk k frames further along the route, then stand
  // in the pocket they reached for the rest of the reach.
  const ahead = onward ? [reachAhead, 128, 96, 64, 32].filter(k => k <= reachAhead).map(k => 'onward' + k) : [];
  for (const cont of [...ahead, ...order]) {
    const k = typeof cont === 'string' ? Number(cont.slice(6)) : 0;
    const rest = k ? function* () { yield* onward(k); yield* p.hold(0, reachAhead - k); } :
      function* () { yield* p.hold(cont, horizon); };
    const r = yield* trial(p, [first, rest], label);
    if (!best || r.cost < best.cost) best = { ...r, cont };
    if (r.cost === 0) break;
  }
  return best;
}

// The navigator's planned cell path to a door box, as world waypoints.
export function* planRoute(p, door, label = 'route') {
  let path = null;
  p.checkpoint(label);
  yield* p.navigate(door, { frames: 2, trace: t => { if (t.path && !path) path = t.path; } });
  p.rewind(label);
  return path && path.map(([cx, cz]) => ({ x: cx * 256 + 128, z: cz * 256 + 128 }));
}

// door: box name. Returns { reached, legs, waits, dodges }.
export function* crossGauntlet(p, door, { leg = 8, horizon = 48, onwardHorizon = 180, frames = 6000, label = 'gauntlet', log = null, reach = 64,
  allowance = 0, areaAllowance = 0 } = {}) {
  const scene = p.scene, end = p.frame + frames, start = measure(p);
  const route = yield* planRoute(p, door);
  if (!route?.length) return { reached: false, reason: 'no route' };
  let legs = 0, waits = 0, dodges = 0, next = 0;
  // A point a little ahead on the current route segment, so that a step off
  // the line (an Ooze body, a dodge) is steered back instead of followed.
  const carrot = (q, n) => {
    const b = route[n], a = n ? route[n - 1] : q;
    const dx = b.x - a.x, dz = b.z - a.z, len = Math.hypot(dx, dz);
    if (!len) return b;
    const t = Math.max(0, Math.min(len, ((q.x - a.x) * dx + (q.z - a.z) * dz) / len + 96));
    return { x: a.x + dx * t / len, z: a.z + dz * t / len };
  };
  const walk = function* (frames) {
    let n = next;
    for (let f = 0; f < frames && p.scene === scene; f++) {
      const q = p.position;
      while (n < route.length - 1 && Math.hypot(route[n].x - q.x, route[n].z - q.z) < reach) n++;
      yield* p.hold(toward(q, carrot(q, n)), 1);
    }
    return n;
  };
  const go = function* () { return yield* walk(leg); };
  const onward = function* (frames) {
    // continues from wherever the leg left Django along the same route
    let n = next;
    for (let f = 0; f < frames && p.scene === scene; f++) {
      const q = p.position;
      while (n < route.length - 1 && Math.hypot(route[n].x - q.x, route[n].z - q.z) < reach) n++;
      yield* p.hold(toward(q, carrot(q, n)), 1);
    }
  };
  const wait = function* () { yield* p.wait(leg); };
  while (p.scene === scene && p.frame < end) {
    log?.(`${p.frame} (${p.position?.x},${p.position?.z}) wp ${next}/${route.length} legs ${legs} waits ${waits} dodges ${dodges}`);
    const ahead = yield* clearest(p, go, horizon, label, onward, undefined, onwardHorizon);
    // A leg is taken when it is clear, or, where the room leaves no clear
    // window, when its cost fits what is left of the room's allowance.
    const spent = measure(p);
    const fits = r => r.cost === 0 || (r.damage <= allowance - (spent.damage - start.damage) &&
      r.area <= areaAllowance - (spent.area - start.area));
    if (fits(ahead) && (ahead.crossed || ahead.moved > 0)) {
      next = yield* go();
      legs++;
      continue;
    }
    const still = yield* clearest(p, wait, horizon, label, onward, undefined, onwardHorizon);
    if (still.cost === 0) { yield* wait(); waits++; continue; }
    let best = ahead, bestStep = go;
    if (still.cost < best.cost) { best = still; bestStep = wait; }
    for (const dir of moves) {
      const step = function* () { yield* p.hold(dir, leg); };
      const r = yield* clearest(p, step, horizon, label);
      if (r.cost < best.cost) { best = r; bestStep = step; }
      if (r.cost === 0) break;
    }
    const n = yield* bestStep();
    if (bestStep === go) next = n;
    dodges++;
  }
  return { reached: p.scene !== scene, legs, waits, dodges };
}
