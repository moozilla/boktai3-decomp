// Probe (port only): bank 0025 (6211, the Ancient Tree Pile Driver) on the unchanged battery
// with the sensor calibrated at the title. Dock the coffin, arm the four generators, start the
// purification, then leave the generators to the shadow (no re-arming) and log the rig, the
// generators and the coffin until the coffin crawls off (state 15/16). Then grab it and log
// states 16/17 and Django's position each frame for a while.
//   node tools/pilot/probes/probe.mjs tools/pilot/probes/pile-escape.mjs
// Env: UNTIL (frame cap after the purification starts, default 9000), GRAB=0 to watch only,
// HOLD (frames held, default 120), SIDE (a direction pressed with A while held).
import { untilControl } from '../story.mjs';
import { armGenerators, dockCoffin, enterPurification, dodgeVisibleVolleys } from '../tactics/pile-driver.mjs';
import { grabCoffin } from '../tactics/carry.mjs';

const log = e => process.stderr.write(JSON.stringify(e) + '\n');

export default {
  id: 'probe-pile-escape',
  save: 'build/saves/0025.sav',
  rawBattery: true,
  calibrateSensor: true,
  // TetherActor_BlockPlayerAcrossTerrain: Django's position before and after each call that moves him.
  onBoot(g) {
    let before = null;
    const at = () => { const q = g.$.gPlayers[0].position; return [q.x, q.z]; };
    g.on('TetherActor_BlockPlayerAcrossTerrain', () => { before = at(); });
    g.on('TetherActor_BlockPlayerAcrossTerrain', () => {
      const after = at();
      if (before && (after[0] !== before[0] || after[1] !== before[1])) log({ block: before, to: after });
    }, { exit: true });
  },
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(24);
    log({ f: p.frame, scene: p.scene, story: p.story, life: p.life, pile: Boolean(p.observe().pileDriver) });
    p.beginSegment();
    p.setSun(64);
    if (!(yield* p.until(() => p.status().player?.sun > 0, 240))) { log({ stop: 'no sun' }); return false; }
    // 6211 at story 84 has no rig yet: pulling the coffin south runs the script that sets
    // story 85 and creates it (b26 replayed on the port: story 85 with Django at z 1546).
    yield* grabCoffin(p, { log });
    yield* p.dragTo([1920, 1700], { frames: 600, stopIf: () => p.story !== 84 || p.observe().pileDriver });
    if (!(yield* untilControl(p, { log, quiet: 20 }))) return false;
    log({ f: p.frame, story: p.story, pile: Boolean(p.observe().pileDriver), coffin: p.observe().coffin });
    if (!(yield* dockCoffin(p, { log }))) { log({ stop: 'dock' }); return false; }
    if (!(yield* untilControl(p, { log, quiet: 20 }))) return false;
    log({ f: p.frame, docked: true, life: p.life });
    if (!(yield* armGenerators(p, { log }))) { log({ stop: 'arm' }); return false; }
    log({ f: p.frame, armed: true, energy: p.status().player.energy });
    if (!(yield* enterPurification(p))) { log({ stop: 'enter' }); return false; }
    const t = () => p.$.gTetherActor;
    const snap = () => {
      const D = p.observe().pileDriver, c = t();
      return { f: p.frame, tick: p.tick, scene: p.scene, story: p.story, life: p.life,
        pos: p.position && [p.position.x, p.position.z], eff: D?.phase, rig: D?.rig?.state,
        dark: D?.darkness, rigAt: D?.rig && [D.rig.x, D.rig.z], gens: D?.subjects.map(s => s.state).join(''),
        coffin: c && [c.state, c.position.x, c.position.z, c.directedTimer, c.directedHeading],
        mode: p.status().player?.mode };
    };
    log({ action: (p.$.gPileDriver.scheduledAction >>> 0).toString(16), resIdx: p.$.gPileDriver.resourceIndex, origin: [p.$.gPileDriver.origin.x, p.$.gPileDriver.origin.z] });
    if (process.env.GRID) {
      const g = p.grid();
      for (let z = 0; z < g.h; z++)
        console.log('z', String(z).padStart(2), g.cells.slice(z * g.w, z * g.w + g.w).map(c => (c.open ? '.' : '#') + c.level).join(' '));
    }
    log({ entered: snap(), center: p.observe().pileDriver?.center });
    const end = p.frame + Number(process.env.UNTIL ?? 9000);
    let last = '';
    const watch = () => {
      const s = snap();
      const key = JSON.stringify([s.scene, s.eff, s.rig, s.gens, s.coffin?.[0], s.story, s.life]);
      if (key !== last) { log(s); last = key; }
      const D = p.$.gPileDriver, G = p.$.gGameState;
      if (D && (D.scheduledFrame <= 1 || p.frame % 50 === 0)) log({ sf: D.scheduledFrame, f: p.frame, G: [G.positionX, G.positionZ], at: s.pos }), D && D.scheduledFrame === 0 && log({ drop: p.frame, saved: [G.positionX, G.positionZ], at: s.pos });
      return s.coffin && (s.coffin[0] === 16 || s.coffin[0] === 15) || p.story > 85 || p.frame >= end;
    };
    if (process.env.SHADE) {
      // the sensor back to shade during the purification
      yield* p.wait(Number(process.env.SHADE));
      p.setSun(232);
      log({ shade: p.frame });
    }
    yield* dodgeVisibleVolleys(p, { log, done: watch });
    log({ crawl: snap(), rooms: JSON.stringify(p.summary().rooms).slice(0, 1500) });
    if (process.env.GRAB === '0') { yield* p.wait(600); log({ after: snap() }); return true; }
    for (let k = 0; k < 400 && !(t()?.state === 16 && t().directedTimer !== 29); k++) {
      const room = p.observe();
      if (k % 20 === 0) log({ wait: snap(), dialogue: room.dialogue.open, flags: p.status().player?.flags });
      if (room.dialogue.open) yield* p.tap('a', 8); else yield* p.wait(1);
    }
    // Chase it: walk straight at the crawling coffin, then face it and take hold.
    for (let k = 0; k < 600 && t() && t().state !== 17; k++) {
      const c = t(), d = Math.hypot(c.position.x - p.position.x, c.position.z - p.position.z);
      if (k % 10 === 0) log({ chase: snap(), d: Math.round(d), dialogue: p.observe().dialogue.open });
      if (d > 120) { yield* p.walkTo(c.position.x, c.position.z, { frames: 6, tolerance: 110 }); continue; }
      yield* p.face(c);
      yield* p.drag(0, 2);
    }
    log({ grabbed: t()?.state, s: snap() });
    const n = Number(process.env.HOLD ?? 120);
    for (let i = 0; i < n; i++) {
      // SIDE=left|right|up|down (play22): press a direction too, to walk Django sideways
      // while the coffin drags him (TetherActor_BlockPlayerAcrossTerrain needs him in a wall cell).
      yield* p.hold(process.env.SIDE ? `a+${process.env.SIDE}` : 'a', 1);
      const s = snap();
      if (i % 4 === 0 || s.coffin?.[0] !== 17) log(s);
    }
    // Pull it back over the center: walk through the center and on past it.
    const C = p.observe().pileDriver.center, c = t().position;
    const dx = C.x - c.x, dz = C.z - c.z, L = Math.hypot(dx, dz) || 1;
    const goal = [Math.round(C.x + dx / L * 420), Math.round(C.z + dz / L * 420)];
    log({ pullBack: goal, s: snap() });
    yield* p.dragTo(goal, { frames: 600, stopIf: () => p.observe().pileDriver?.phase !== 12 });
    for (let i = 0; i < 300; i++) {
      const s = snap();
      if (i % 10 === 0) log({ after: s, dialogue: p.observe().dialogue.open });
      if (p.observe().dialogue.open) yield* p.tap('a', 8); else yield* p.wait(1);
    }
    return true;
  },
};
