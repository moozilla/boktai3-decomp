import { toward } from '../pilot.mjs';
import { lookaheadFight, setTwoLegContinuations } from './lookahead.mjs';
import { fangOptions, transformWhenSafe } from './dark-trance.mjs';

export function* breakOpening(p) {
  const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Vanargand');
  const life = p.life;
  p.caption('Close to the edge of sword range while the claws are high');
  if (!(yield* p.walkTo(1180, 1180, { frames: 110, tolerance: 20 }))) return false;
  for (const remaining of [7660, 7316]) {
    if (!(yield* p.until(() => boss()?.vulnerable, 120)) || p.life !== life) return false;
    p.caption(remaining === 7660 ? 'Two hits while the central target is open' :
      'Wait for it to reopen. Two hits break the guard');
    yield* p.strike(boss(), { combo: 2 });
    if (boss()?.life !== remaining || p.life !== life) return false;
  }
  if (boss()?.tell !== 'Vanargand_UpdatePaletteLeap' || boss().breaks !== 1) return false;
  p.caption('Leave the center before Vanargand descends');
  if (!(yield* p.walkTo(1600, 1330, { frames: 110, tolerance: 20 })) ||
      !(yield* p.until(() => boss()?.mode === 1, 150)) || p.life !== life) return false;
  p.caption('The descent misses. Both claws are still active');
  return boss()?.life === 7316;
}

export function* disableLeftClaw(p) {
  const targets = () => p.observe().enemies.find(enemy => enemy.kind === 'Vanargand')?.targets;
  const claw = side => targets()?.find(part => part.side === side);
  const life = p.life;
  const walk = function* (x, z) {
    return (yield* p.walkTo(x, z, { frames: 90, tolerance: 20 })) && p.life === life;
  };
  const leftInReach = (range, height = Infinity) => {
    const left = claw(0), player = p.position;
    return left?.vulnerable && left.y < height &&
      Math.hypot(left.x - player.x, left.z - player.z) < range;
  };
  p.caption('The center is closed. Approach the left claw');
  if (!(yield* walk(1140, 1510))) return false;
  for (const remaining of [426, 254]) {
    if (!(yield* p.until(() => leftInReach(430), 120))) return false;
    p.caption(remaining === 426 ? 'Strike twice while it finishes the swipe' : 'Take the second opening');
    yield* p.strike(claw(0), { combo: 2 });
    if (p.life !== life || claw(0)?.life !== remaining) return false;
  }
  p.caption('Follow the left claw as its collider reopens');
  if (!(yield* walk(1000, 1500)) || !(yield* p.until(() => leftInReach(455), 80))) return false;
  yield* p.strike(claw(0), { combo: 2 });
  if (p.life !== life || claw(0)?.life !== 82 ||
      !(yield* p.until(() => claw(1)?.state === 13 && claw(1).phase === 1, 55))) return false;
  yield* p.wait(2);
  p.caption('The right claw commits to the grab. Step south');
  if (!(yield* walk(940, 1890)) || !(yield* walk(770, 1810)) ||
      !(yield* p.until(() => leftInReach(455, 550), 90))) return false;
  p.caption('Finish the left claw as it lowers again');
  yield* p.strike(claw(0));
  return p.life === life && !claw(0) && claw(1)?.life === 598;
}

// The rest of the fight as Black Django. Two attacks lock Django's position
// in advance: a claw's approach (VanargandCombat_UpdatePlayerApproach,
// subphase 1 copies the player position and grabs within 160 units) and the
// central dash (Vanargand_UpdateTargetDash, state 19), which lands on the
// copied position and starts the drain. On either, trial short escapes for
// 96 frames and take the farthest one that is never caught or hit.
// Otherwise the lookahead bites only when the trial lowers Vanargand's or a
// claw's HP; homing volleys get two-leg continuations.
//
// `each`, if given, is a generator run at the top of every round; when it
// returns true the round is skipped (it has played frames of its own).
// `interrupt`, if given, also ends a round of the lookahead when it holds;
// `until` ends the fight early (the result is then whether it holds).
export function* darkFight(p, { frames = 30000, stall = 2500, log = () => {}, each = null, interrupt = null, until = null } = {}) {
  const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Vanargand');
  const dirs = ['down+right', 'down', 'down+left', 'left', 'up+left', 'up', 'up+right', 'right'];
  const cost = () => {
    const s = p.summary();
    return s.rooms.reduce((t, r) => t + r.damage, 0) * 1000 + s.attackAreaFrames;
  };
  const captured = () => {
    const b = boss();
    return b && ([17, 18].includes(b.state) || b.targets.some(t => t.state === 14));
  };
  const grabbing = () => boss()?.targets.some(t => t.state === 13 && t.phase === 1);
  const dashing = () => boss()?.state === 19;
  const health = () => {
    const b = boss();
    return b ? b.life + b.targets.reduce((t, c) => t + c.life, 0) : 0;
  };
  const target = () => {
    const b = boss();
    if (!b) return null;
    if (b.vulnerable) return b;
    return b.targets.find(t => t.vulnerable && t.y < 600) ?? null;
  };
  function* escape() {
    const from = p.position;
    let best = null;
    for (const lag of [2, 0, 6]) {
      for (const d of dirs) for (const len of [16, 24, 40, 60]) {
        p.checkpoint('escape');
        const before = cost();
        yield* p.wait(lag);
        yield* p.hold(d, len);
        let caught = false;
        for (let k = 0; k < 12 && !caught; k++) {
          yield* p.wait(8);
          caught = captured();
        }
        const c = cost() - before + (caught ? 1e6 : 0), at = p.position;
        p.rewind('escape');
        const score = c * 10 - Math.hypot(at.x - from.x, at.z - from.z);
        if (!best || score < best.score) best = { score, d, len, lag, c };
        if (c === 0) break;
      }
      if (best?.c === 0) break;
    }
    log('escape', JSON.stringify(best));
    yield* p.wait(best.lag);
    yield* p.hold(best.d, best.len);
  }
  // Homing volleys corner Django against the arena walls. Prefer moves that
  // keep him toward the middle, and when no simple continuation is clear,
  // search legs of `leg` frames depth-first for a path that stays clear for
  // `depth` legs and a short stand after.
  const center = { x: 1280, z: 1280 };
  const inward = () => {
    const at = p.position, [cx, cz] = [center.x - at.x, center.z - at.z];
    const v = { 'down+right': [1, 0], down: [1, 1], 'down+left': [0, 1], left: [-1, 1],
      'up+left': [-1, 0], up: [-1, -1], 'up+right': [0, -1], right: [1, -1] };
    return [...dirs].sort((a, b) => (v[b][0] * cx + v[b][1] * cz) / Math.hypot(...v[b]) -
      (v[a][0] * cx + v[a][1] * cz) / Math.hypot(...v[a]));
  };
  function* dodge(q, { depth = 8, leg = 12, budget = 500 } = {}) {
    let trials = 0;
    const plan = [];
    function* search(d) {
      if (d === depth) {
        p.checkpoint('dodge-end');
        const before = cost();
        yield* p.wait(30);
        const clear = cost() === before && !captured();
        p.rewind('dodge-end');
        return clear;
      }
      for (const key of [0, ...inward()]) {
        if (++trials > budget) return false;
        const label = 'dodge' + d;
        p.checkpoint(label);
        const before = cost();
        yield* p.hold(key, leg);
        const ok = cost() === before && !captured() && (yield* search(d + 1));
        p.rewind(label);
        if (ok) { plan.unshift(key); return true; }
      }
      return false;
    }
    const found = yield* search(0);
    log('dodge', found, trials, plan.join(','));
    if (!found) return false;
    for (const key of plan) yield* p.hold(key, leg);
    return true;
  }
  setTwoLegContinuations(true);
  try {
    const danger = new Set([3, 6, 9, 11, 16, 19]);
    const end = p.frame + frames;
    let dashSeen = false, lowest = health(), seen = p.frame, idle = 0;
    while (p.frame < end && boss() && p.life > 0 && !until?.()) {
      // Any HP lost by the center or a claw counts; claws regrow between phases.
      // Only frames with an open target count toward a stall; the flying
      // phases leave nothing to hit for a long time.
      if (health() < lowest) idle = 0;
      else if (target()) idle += p.frame - seen;
      lowest = health();
      seen = p.frame;
      if (idle > stall) { log('stall', lowest); return false; }
      if (each && (yield* each())) continue;
      if (grabbing()) {
        p.caption('A claw locked onto this spot. Leave it');
        yield* escape();
        yield* p.until(() => !grabbing(), 60);
        continue;
      }
      if (dashing() && !dashSeen) {
        dashSeen = true;
        p.caption('Vanargand dashes at this spot. Leave it');
        yield* escape();
        continue;
      }
      if (!dashing()) dashSeen = false;
      const wary = boss()?.targets.some(t => t.state === 13) || danger.has(boss()?.state);
      // Black Django lasts only while the trance holds; after it the sword.
      // Sword hits refill the gauge; transform again once it is full.
      if (p.observe().player?.actionMode !== 1 && p.observe().player?.tranceGauge >= 1000 && !wary) {
        p.caption('The gauge is full again. Transform');
        const ok = yield* transformWhenSafe(p, { frames: 200, horizon: 90 });
        log('retransform', ok);
      }
      const dark = p.observe().player?.actionMode === 1;
      const attack = dark ? fangOptions : { attack: null, shotWait: 26, tolerance: 64, commit: true };
      yield* lookaheadFight(p, { ...attack, target, effect: health, frames: 100, horizon: wary ? 120 : 90,
        prefer: inward, rescue: dodge,
        done: () => !boss() || p.life <= 0 || grabbing() || (dashing() && !dashSeen) || Boolean(interrupt?.()),
        approach: q => {
          const t = target();
          return t && Math.hypot(t.x - q.position.x, t.z - q.position.z) > 220 ? toward(q.position, t) : null;
        } });
      const b = boss();
      const pl = p.observe().player;
      log(`am${pl?.actionMode} en${pl?.energy} tg${pl?.tranceGauge} hp${health()}`, b ? `${b.tell} m${b.mode} s${b.state} hp${b.life} ` + b.targets.map(t => `${t.side}:st${t.state} hp${t.life}`).join(' ') : 'gone');
    }
  } finally {
    setTwoLegContinuations(false);
  }
  if (until) return Boolean(until()) && p.life > 0;
  return !boss() && p.life > 0;
}
