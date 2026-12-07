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

// Wait out the purification away from the rig. PileDriver_TickHazardSpawner
// drops an AnimatedHazard on Django's position every scheduledInterval frames
// (600); it strikes about 47 frames later where it was dropped (power 15).
// Stand on the open cell farthest from the generators and the center, and on
// each drop walk to a second cell 380-640 units away (and back on the next).
export function* holdPurification(p, { log = () => {}, done, frames = 6000 } = {}) {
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
  const sched = () => p.$.gPileDriver?.scheduledFrame ?? 0;
  const end = p.frame + frames;
  let at = best;
  while (!done() && p.frame < end) {
    const f0 = sched();
    yield* p.wait(1);
    if (sched() < f0) {
      at = at === best ? second : best;
      p.caption('A strike marked where Django stands: step away');
      yield* p.walkTo(at.x, at.z, { frames: 150, tolerance: 24 });
    }
  }
  return done();
}
