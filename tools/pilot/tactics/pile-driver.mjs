import { grabCoffin } from './carry.mjs';

// Pirate Island approach. The first script takes control at the outer ring.
// After it restores control, the inner ring takes the coffin into the rig.
export function* dockPirateCoffin(p) {
  const released = () => p.position && !(p.status().player.flags & 0x40000);
  const pull = function* (stop, steps) {
    yield* p.face(p.observe().coffin);
    yield* p.drag(0, 3);
    for (let i = 0; i < steps && p.observe().coffin?.attached && !stop(); i++) {
      yield* p.drag('down+left', 4);
    }
  };
  const advance = function* (until, steps) {
    for (let i = 0; i < steps; i++) {
      const room = p.observe();
      if (until(room)) return true;
      if (room.dialogue.open) yield* p.tap('a', 12);
      else yield* p.wait(12);
    }
    return until(p.observe());
  };

  if (!(yield* p.walkTo(1920, 545, { tolerance: 16, frames: 35 }))) return false;
  yield* pull(() => p.position.z >= 1550, 36);
  if (!(yield* advance(room => room.pileDriver, 80))) return false;
  if (!(yield* p.until(released, 90))) return false;
  if (!(yield* p.walkTo(1920, 1425, { tolerance: 16, frames: 65 }))) return false;
  p.caption('Tow Trinity into the inner ring');
  yield* pull(() => p.observe().pileDriver?.phase !== 0, 42);
  return yield* advance(room => room.pileDriver?.phase === 3 && !room.dialogue.open && released(), 85);
}

// PileDriverSubject_ApplyContact credits shots only in state 2. The four
// firing positions approach the sockets from the inside of their ring.
export function* armPirateGenerators(p) {
  if (!(yield* p.quickChange({ gun: true })).done) return false;
  for (const [index, x, z, side] of [[3, 1844, 2140, 'South'], [0, 1610, 1996, 'West'],
    [2, 1996, 1640, 'North'], [1, 2200, 1844, 'East']]) {
    if (!(yield* p.walkTo(x, z, { frames: 95, tolerance: 14 }))) return false;
    const subject = p.observe().pileDriver?.subjects[index];
    if (subject?.state !== 2 || subject.cooldown) return false;
    p.caption(`${side} generator. One shot from the inside`);
    yield* p.chargeAndShoot(subject.home, 2, 28);
    if (p.observe().pileDriver?.subjects[index].state < 3) return false;
  }
  return yield* p.until(() => {
    const panel = p.observe().pileDriver;
    return panel?.active === 4 && panel.subjects.every(s => s.state === 4 && s.progress === s.limit);
  }, 100);
}

export function* enterPiratePurification(p) {
  p.setSun(64);
  if (!(yield* p.until(() => p.status().player?.sun > 0, 180))) return false;
  p.caption('Refill the gun under the sunlight');
  yield* p.hold('a', 48);
  yield* p.wait(22);
  const player = p.status().player;
  if (player.energy !== player.maxEnergy) return false;
  const approach = p.observe().pileDriver?.approach;
  if (!approach || !(yield* p.walkTo(approach.x, approach.z, { frames: 95, tolerance: 22 }))) return false;
  p.caption('Use the sunlight to start the purification');
  yield* p.hold('a', 8);
  for (let i = 0; i < 160; i++) {
    const room = p.observe();
    if (p.scene === 6195 && room.pileDriver?.mode === 1 && room.pileDriver.phase === 10 &&
        room.player && !(room.player.flags & 0x40000)) return true;
    if (room.dialogue.open) yield* p.tap('a', 16);
    else yield* p.wait(16);
  }
  return false;
}

// The settled shadow drains four times faster over the coffin. Strike once
// from southwest as it reaches the south generator, then withdraw west.
export function* returnPirateShadow(p) {
  const panel = () => p.observe().pileDriver;
  if (!(yield* p.until(() => panel()?.rig?.state === 3 && panel().darkness <= 2198, 600))) return false;
  p.caption('Circle south while the shadow is turning');
  if (!(yield* p.walkTo(1725, 4020, { frames: 85, tolerance: 20 })) ||
      !(yield* p.walkTo(990, 4010, { frames: 140, tolerance: 20 }))) return false;
  if (!(yield* p.until(() => {
    const driver = panel(), shadow = driver?.rig;
    return shadow?.state === 4 && shadow.target === 3 && !shadow.cooldown && driver.darkness <= 2106;
  }, 60))) return false;
  p.caption('One shot sends the shadow back over Trinity');
  yield* p.chargeAndShoot(panel().rig, 2, 10);
  p.caption('Leave the line and let the four generators work');
  yield* p.hold('up+left', 72);
  return yield* p.until(() => panel()?.rig?.state === 2 && panel().darkness <= 1580, 100);
}

// --- Any Pile Driver, from the observed geometry (first used for the Count
// in 6201/6195; notes/pilot-continuous_2026-12-07.md "The Count's
// purification"). Each returns true when its step is done.

// Pull the coffin toward the rig's center and past it: the rig's script takes
// it (coffin mode 12, phase 3, every generator state 2). dragTo lets go of A
// for the script's dialogue.
export function* dockCoffin(p, { log = () => {}, frames = 600 } = {}) {
  const docked = () => p.observe().pileDriver?.phase >= 3;
  for (let k = 0; k < 4 && !docked(); k++) {
    yield* grabCoffin(p, { log, stopIf: docked });
    const c = p.observe().pileDriver.center;
    yield* p.dragTo([c.x, c.z + 500], { frames, stopIf: docked });
  }
  return docked();
}

// One shot each from 240 units inside its home toward the center
// (PileDriverSubject_ApplyContact credits a shot only in state 2). Shots cost
// about one unit of energy each; in sunlight the gun refills between them.
export function* armGenerators(p, { log = () => {} } = {}) {
  if (!(yield* p.quickChange({ gun: true })).done) return false;
  const panel = () => p.observe().pileDriver, C = panel().center;
  // nearest first, then round the ring
  const order = panel().subjects.map((s, i) => i)
    .sort((a, b) => Math.hypot(panel().subjects[a].home.x - p.position.x, panel().subjects[a].home.z - p.position.z) -
      Math.hypot(panel().subjects[b].home.x - p.position.x, panel().subjects[b].home.z - p.position.z));
  for (const i of order) {
    const h = panel().subjects[i].home, d = Math.hypot(h.x - C.x, h.z - C.z);
    const at = [Math.round(h.x + (C.x - h.x) * 240 / d), Math.round(h.z + (C.z - h.z) * 240 / d)];
    const r = yield* p.navigate(at, { frames: 600, tolerance: 14 });
    if (panel().subjects[i].state !== 2) { log({ generator: i, state: panel().subjects[i].state, reached: r.reason }); return false; }
    p.caption('One shot from the inside');
    yield* p.chargeAndShoot(h, 2, 28);
    if (panel().subjects[i].state < 3) { log({ generator: i, missed: panel().subjects[i] }); return false; }
  }
  return yield* p.until(() => panel()?.subjects.every(s => s.state === 4), 300);
}

// Walk to the approach point, press A, read the script until the
// purification field (another scene, mode 1, phase 10) gives control back.
export function* enterPurification(p) {
  const scene = p.scene, a = p.observe().pileDriver?.approach;
  if (!a || !(yield* p.navigate([a.x, a.z], { frames: 900, tolerance: 22 })).reached) return false;
  p.caption('Use the sunlight to start the purification');
  yield* p.hold('a', 8);
  for (let i = 0; i < 200; i++) {
    const room = p.observe();
    if (p.scene !== scene && room.pileDriver?.mode === 1 && room.pileDriver.phase === 10 &&
        room.player && !(room.player.flags & 0x40000) && !room.dialogue.open) return true;
    if (room.dialogue.open) yield* p.tap('a', 16);
    else yield* p.wait(16);
  }
  return false;
}

// Wait out the Count's purification away from the rig (continuous/purify.mjs). Every
// scheduledInterval frames (600) PileDriver_TickHazardSpawner drops an AnimatedHazard on Django's
// spot in its warning state (2); AnimatedHazard_EmitWarning emits an ImpactBurst there on that
// same frame and 12 and 24 frames later (the dust a player sees at his feet; its timer counts 2 a
// frame), and the strike comes 46 frames after the drop (state 3, song 0x34D, power 15).
// Stand on the open cell farthest from the generators and the center; on each new warning wait
// `react` frames (a player's reaction), then walk to whichever of that cell and a second one
// 380-640 units away is farther from the spot. Reads (what a player sees): an active hazard slot
// in state 2 and its spot (the burst on screen) and p.position; nothing of the rig's schedule.
// Replaces holdPurification (ledger 17), which read scheduledFrame and stepped away on the drop
// frame with no delay; probe tools/pilot/probes/purify-react.mjs (react 18: 0 damage, Django 336
// from the spot at each strike).
export function* dodgeVisibleStrikes(p, { log = () => {}, done, frames = 6000, react = 18 } = {}) {
  const D = p.observe().pileDriver, homes = D.subjects.map(s => s.home);
  const far = (x, z) => Math.min(...homes.map(h => Math.hypot(h.x - x, h.z - z)), Math.hypot(D.center.x - x, D.center.z - z));
  const cells = p.lib.grid().cells.filter(c => c.open).map(c => ({ x: c.x * 256 + 128, z: c.z * 256 + 128 }))
    .map(c => ({ ...c, m: far(c.x, c.z) }));
  const best = cells.filter(c => Math.hypot(c.x - p.position.x, c.z - p.position.z) < 1400).sort((a, b) => b.m - a.m)[0];
  if (!best) return false;
  const second = cells.filter(c => { const d = Math.hypot(c.x - best.x, c.z - best.z); return d >= 380 && d <= 640; })
    .sort((a, b) => b.m - a.m)[0];
  log({ hold: [best.x, best.z], dodge: second && [second.x, second.z] });
  if (!second) return false;
  p.caption('Out of the way while the generators burn the darkness off');
  yield* p.navigate([best.x, best.z], { frames: 400, tolerance: 20 });
  const warnings = () => {
    const m = p.$.gAnimatedHazardManager, seen = [];
    if (!m) return seen;
    for (let i = 0; i < 8; i++) {
      const h = m.hazards[i];
      if (h.active && h.state === 2) seen.push({ slot: i, x: h.sprite.position.x, z: h.sprite.position.z });
    }
    return seen;
  };
  const end = p.frame + frames;
  let known = new Set();
  while (!done() && p.frame < end) {
    const now = warnings(), fresh = now.filter(w => !known.has(w.slot));
    known = new Set(now.map(w => w.slot));
    if (fresh.length) {
      const w = fresh[0], seen = p.frame;
      yield* p.wait(react);
      const dist = c => Math.hypot(c.x - w.x, c.z - w.z), at = dist(best) > dist(second) ? best : second;
      log({ warning: seen, spot: [w.x, w.z], moved: p.frame, to: [at.x, at.z] });
      p.caption('Dust at Django\'s feet: a strike is coming, step away');
      yield* p.walkTo(at.x, at.z, { frames: 150, tolerance: 24 });
      known = new Set(warnings().map(w2 => w2.slot));
    }
    yield* p.wait(1);
  }
  return done();
}

// Ancient Tree purification (6195 from 6211, probes tools/pilot/probes/pile-escape.mjs and
// pile-volley.mjs). Its rig's scheduled action is PileDriver_TickAngleBurst (resourceIndex 1):
// every 600 frames it aims at Django from the rig origin and, from the next frame, fires five
// DirectionBursts 16 angle units (22.5 degrees) apart, one a frame, the middle one at him, with
// song 994. Stand far from the rig; when the first ray of a volley is on screen, wait `react`
// frames (a player's reaction), then step to the nearest open spot about 11 degrees off the line
// from where that ray was seen to Django (between two rays): at speed 12 from at least 700 away
// the rays need about 58 frames to arrive.
//
// Reads (what a player sees): p.position (Django) and p.observe().hazards (the rays: attack
// colliders on screen, with their positions). Nothing of the rig's schedule: those fields are
// hidden (HIDDEN_FIELDS below, enforced by tools/pilot/test.mjs). Replaces holdBetweenRays
// (ledger 16), which read scheduledFrame and moved on the aim frame, one frame before anything
// was visible or audible.
const RAY = 'Hresvelgr_OnShotCollision';
export function* dodgeVisibleVolleys(p, { log = () => {}, done, home = [2100, 4150], react = 18 } = {}) {
  // 6195's open cells are x 2-8, z 10-16
  const inField = (x, z) => x >= 576 && x <= 2240 && z >= 2624 && z <= 4288;
  const rays = () => p.observe().hazards.filter(c => c.callback === RAY);
  yield* p.walkTo(home[0], home[1], { frames: 300, tolerance: 20 });
  // A volley's rays last about 100 frames and volleys come 600 apart: a ray after 120 clear
  // frames starts a new volley.
  let clear = 120;
  while (!done()) {
    const seen = rays();
    if (seen.length && clear >= 120) {
      clear = 0;
      const O = { x: seen[0].pos.x, z: seen[0].pos.z }, first = p.frame;
      yield* p.wait(react);
      const P = p.position, a0 = Math.atan2(P.z - O.z, P.x - O.x);
      let best = null;
      for (let r = 40; r <= 420 && !best; r += 20) {
        for (let k = 0; k < 32; k++) {
          const x = P.x + r * Math.cos(k * Math.PI / 16), z = P.z + r * Math.sin(k * Math.PI / 16);
          if (!inField(x, z) || Math.hypot(x - O.x, z - O.z) < 700) continue;
          let da = Math.abs(Math.atan2(z - O.z, x - O.x) - a0) * 180 / Math.PI;
          if (da > 180) da = 360 - da;
          if (da >= 9.5 && da <= 13) { best = [Math.round(x), Math.round(z)]; break; }
        }
      }
      log({ volley: first, from: [O.x, O.z], at: [P.x, P.z], to: best, moved: p.frame });
      if (best) yield* p.walkTo(best[0], best[1], { frames: 120, tolerance: 12 });
    } else clear = seen.length ? 0 : clear + 1;
    yield* p.wait(1);
  }
  return true;
}

// Fields of game state a player cannot see or infer from the screen when a tactic reads them
// (schedule counters, aims). A tactic must not read them to decide when or where to move;
// a segment's observer may record them. tools/pilot/test.mjs fails on any tactic in this
// directory that names one, except a reader listed in HIDDEN_READERS with its reason.
export const HIDDEN_FIELDS = ['scheduledFrame', 'scheduledInterval', 'scheduledStep', 'scheduledAngle'];
// Ledger 17 closed the last exception: holdPurification (read scheduledFrame) was replaced by
// dodgeVisibleStrikes; the continuous segments from purify-count on are to be re-taken with it
// (notes/ledger17_2026-12-10.md section 4).
export const HIDDEN_READERS = {};
