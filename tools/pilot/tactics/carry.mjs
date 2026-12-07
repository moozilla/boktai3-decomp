import { clearRoom, close, foes, guardedNavigate, stageOf } from '../story.mjs';
import { trapCells } from '../room.mjs';
import { crossDropSwitch, trapToCross } from './drop-switch.mjs';

// Carry (pull) a coffin to a door, as a player does: hold A the whole way.
//
// Read from the game (src/objects/coffin/tether_actor.c,
// src/player/interaction/Player_UpdateTetherMovement.c):
// * Pulling is player tether mode 6 while A is held; the coffin follows
//   (TetherActor_SelectNextState: state 1 only while gPlayers[0].tetherMode
//   is 6). Releasing A, or any hit that knocks Django back (mode 29), drops
//   it. The story-57 attempt "came loose on the drop" in 3232: the trace showed
//   mode 29 and 12 damage from the patrol at the foot of the slope, not the
//   slope itself.
// * The grip (secondaryValue, kind table x 60 = 600 frames here) runs down
//   one a frame while pulling (TetherActor_UpdateSecondaryLock), moving or
//   not. At 0 it reloads to full and the coffin locks: 128 frames of shaking
//   (TetherActor_UpdateLockedShake), then the recovery state 2 for 300 frames
//   (recoveryDuration), the first 236 with a damaging burst collider 256 then
//   128 units wide round the coffin (TetherActor_UpdateRecoveryState). So a
//   rest costs about 430 frames and must be waited out well away.
// * Left alone (state 0) the coffin's own counter (currentValue, kind x 120 =
//   1200) runs down once it has been moved more than 256 units from its
//   starting point; at 0 it crawls off on its own (TetherActor_
//   SelectInteractionState, states 3/4). Fights with the coffin down must be
//   short.
//
// Tactic: a guarded drag (the walk lookahead with A held): a trial that would
// be hit stops the drag; then let go, fight what is close with the lookahead,
// grab it again and go on. Before a leg whose route needs more grip than is
// left, rest: hold on in place until it locks, let go, stand clear until it
// settles, grab again with a full grip. Floor switches that drop a rock
// (room.py TRAP, 3199) are kept off by every move; one that closes the only
// way is crossed from its edge with the coffin in tow (drop-switch.mjs).

const struggling = c => Boolean(c && (c.locked || c.mode === 2));
const FRAMES_PER_CELL = 52;  // measured: about 5 units a frame pulling in 3232

// Frames of pulling to the door box along the planned path (cells x 52).
export function pullFrames(p, door) {
  const grid = p.lib.grid(), box = p.lib.boxes().find(b => b.name === door), at = p.position;
  if (!grid || !box || !at) return null;
  const goals = new Set();
  for (let cz = box.z0 >> 8; cz <= (box.z1 - 1) >> 8; cz++)
    for (let cx = box.x0 >> 8; cx <= (box.x1 - 1) >> 8; cx++) goals.add(`${cx},${cz}`);
  const path = p.lib.findPath(grid, [at.x >> 8, at.z >> 8], goals, new Set());
  return path ? path.length * FRAMES_PER_CELL : null;
}

// Take hold: stand beside it, face it, press A (each side in turn).
export function* grabCoffin(p, { log = () => {}, avoidCells, stopIf } = {}) {
  // Never through a door box: a coffin pulled in lies just inside the door
  // (3199's CD22), and a side of it in the box walks Django back out.
  const scene = p.scene, doors = stageOf(scene).doors.map(d => d.box);
  const inDoor = (x, z) => p.lib.boxes().some(b => doors.includes(b.name) && x >= b.x0 && x < b.x1 && z >= b.z0 && z < b.z1);
  for (const [dx, dz] of [[0, 110], [0, -110], [110, 0], [-110, 0]]) {
    if (p.scene !== scene || p.observe().coffin?.attached) break;
    const c = p.observe().coffin;
    if (!c || struggling(c)) break;
    if (inDoor(c.x + dx, c.z + dz)) continue;
    const r = yield* p.navigate([c.x + dx, c.z + dz], { tolerance: 35, frames: 600, avoid: doors, ...(avoidCells?.size ? { avoidCells } : {}), ...(stopIf ? { stopIf } : {}) });
    if (stopIf?.()) break;
    if (!r.reached) continue;
    const now = p.observe().coffin;
    if (!now) break;
    yield* p.face(now);
    yield* p.drag(0, 3);
  }
  const attached = Boolean(p.observe().coffin?.attached);
  log({ grab: attached, at: p.position && [p.position.x, p.position.z], coffin: p.observe().coffin && [p.observe().coffin.x, p.observe().coffin.z] });
  return attached;
}

// Let go and stand 420-900 units away until the lock and the burst are over.
export function* settleCoffin(p, { log = () => {}, avoidCells = new Set(), near = 320, horizon = 60 } = {}) {
  yield* p.wait(2);
  const t = p.$.gTetherActor, scene = p.scene, life = p.life;
  if (t) yield* p.lib.standClear(t, { avoidCells: [...avoidCells] });
  // Wait it out; an enemy that comes close meanwhile is dodged or fought
  // with the lookahead (the coffin is no help now).
  for (let i = 0; i < 80 && p.scene === scene && struggling(p.observe().coffin); i++) {
    if (close(p, near).length) yield* clearRoom(p, { frames: 60, horizon, name: false, done: q => !close(q, near).length });
    else yield* p.wait(10);
  }
  const ok = !struggling(p.observe().coffin);
  log({ settled: ok, life: p.life, hurt: life - p.life });
  return ok;
}

// Hold on in place until the grip runs out (it reloads), then settle. Stops
// (still holding) when an enemy comes close or Django is hurt.
export function* restCoffin(p, { log = () => {}, avoidCells, near = 320, horizon = 60 } = {}) {
  const c = p.observe().coffin, life = p.life;
  log({ rest: c?.grip });
  for (let i = 0; i < (c?.grip ?? 0) + 20 && !p.observe().coffin?.locked && p.observe().coffin?.attached; i++) {
    if (close(p, near).length || p.life < life) return false;
    yield* p.drag(0, 1);
  }
  if (!p.observe().coffin?.locked) return false;
  return yield* settleCoffin(p, { log, avoidCells, near, horizon });
}

// Fight with the coffin down for up to `frames`. Its idle counter
// (currentValue, 1200) runs only while it lies idle and away from where it
// was last reset, carries over between rooms, and is reloaded only when it
// runs out (TetherActor_SelectInteractionState: it then crawls back toward its
// interactionTarget, state 3/4) or under Otenko's tether rings
// (TetherRing_TickActive -> blendRequested). Taking hold again does not
// reload it. So when it starts to crawl, stop fighting and take hold (the
// crawl stops; the counter is full again), let go and fight on.
const crawling = c => c && (c.mode === 3 || c.mode === 4);
function* keptFight(p, { frames, horizon, log, avoidCells, done }) {
  const end = p.frame + frames;
  while (p.frame < end && !done(p)) {
    const ok = yield* clearRoom(p, { frames: end - p.frame, horizon, name: false, done: q => done(q) || crawling(q.observe().coffin) });
    if (!p.observe().coffin) return false;
    if (ok && !crawling(p.observe().coffin)) return true;
    if (crawling(p.observe().coffin)) {
      yield* p.wait(2);
      const held = yield* grabCoffin(p, { log, avoidCells });
      log({ coffinKept: held, life: p.observe().coffin?.life, mode: p.observe().coffin?.mode });
      yield* p.wait(2);
      if (!held) return false;
    }
  }
  return done(p);
}

// Pull the coffin through `door` (an HP box name). Returns { reached, reason }.
// giveUp(): checked between legs and during a drag (the caller's room budget).
export function* carryTo(p, door, { log = () => {}, near = 320, horizon = 60, fightFrames = 900, legs = 40, giveUp = () => false, clearFirst = 0 } = {}) {
  const scene = p.scene, story = p.story;
  let rested = false;
  let traps;
  try { traps = trapCells(scene, p.story); } catch { traps = new Set(); }
  // Pits (cell flag 0x40): the navigator only charges extra for them, but a
  // coffin over one drops in (TetherActor_TestTerrainTransition -> state 5,
  // destroyed after 256 frames and put back by its script: lost from 3112).
  for (const c of p.lib.grid()?.cells ?? []) if (c.flags & 0x40) traps.add(`${c.x},${c.z}`);
  const avoid = traps.size ? { avoidCells: traps } : {};
  // A player clears the room before hauling the coffin through it: 3112's two
  // mummies grab and swing at a puller (51 damage while pulling), but the
  // fight alone, coffin down, took them both for none in 1,440 frames.
  // Skeletons get up again (3177), so this is time-boxed and the drag still
  // fights what comes near.
  // The escort clock (proc 855: a CountdownTimer of r708[0xd4], 300 s from
  // proc 856, completion proc 857 sends the coffin back to its home ring) runs
  // from Otenko's last tether ring (TetherRing, box 0x92C4 via proc 851: 3192,
  // 3107, 3011 on the way out of the Ancient Tree). Bringing the coffin into a
  // ring stops it and makes that ring home (proc 9891); leaving restarts the
  // full 300 s (proc 9892). Clear the room first only with 6,000 frames left.
  const timer = () => { const t = p.$.gCountdownTimer; return t && t.remaining > 0 ? t.remaining : 0; };
  const ring = p.lib.boxes().find(b => b.name === '92C4');
  if (ring && timer() && p.observe().coffin) {
    for (let k = 0; k < 6 && timer() && p.scene === scene; k++) {
      if (!p.observe().coffin?.attached && !(yield* grabCoffin(p, { log, avoidCells: traps }))) break;
      yield* guardedNavigate(p, '92C4', { frames: 1200, ...avoid, stopIf: () => !p.observe().coffin?.attached || !timer() || close(p, near).length > 0 },
        { horizon, move: (t, o) => p.dragTo(t, o) });
      for (let i = 0; i < 90 && timer() && p.observe().coffin?.attached; i++) yield* p.drag(0, 1);
      if (timer() && close(p, near).length) yield* clearRoom(p, { frames: 120, horizon, name: false, done: q => !close(q, near).length });
    }
    log({ ring: !timer(), timer: timer(), life: p.life });
  }
  // Not where skeletons stand: they get up again (3177: a clear first cost 12
  // and then 36 more, where the guarded drag had cost 12).
  const revive = foes(p).some(e => e.kind === 'Skeleton');
  // Off by default: the guarded drag carried the coffin 3192 -> 3124 for 12
  // damage, and a clear first in 3187 spent the grip it needed in 3177 (57
  // damage there). advance retries a room it gave up on with it (3112).
  if (clearFirst && !revive && foes(p).length && p.observe().coffin && !p.observe().coffin.attached) {
    const ok = yield* keptFight(p, { frames: clearFirst, horizon, log, avoidCells: traps, done: q => !foes(q).length || giveUp() });
    log({ carryClear: ok, life: p.life, coffin: p.observe().coffin?.life });
  }
  for (let leg = 0; leg < legs && p.scene === scene; leg++) {
    const c = p.observe().coffin;
    if (!c) return { reached: false, reason: 'no coffin' };
    if (giveUp()) return { reached: false, reason: 'gave up' };
    if (struggling(c)) { yield* settleCoffin(p, { log, avoidCells: traps, near, horizon }); continue; }
    if (close(p, near).length) {
      yield* p.wait(2);
      const ok = yield* keptFight(p, { frames: fightFrames, horizon, log, avoidCells: traps, done: q => !close(q, near + 120).length });
      log({ carryFight: ok, life: p.life, coffin: p.observe().coffin?.life });
      continue;
    }
    const need = pullFrames(p, door);
    const rest = need !== null && c.grip < need + 30 && c.grip < c.gripMax - 60;
    if (rest && close(p, near + 300).length) {
      // A rest takes about 430 frames: first fight what is within reach of it
      // (a struck skeleton lies down for a while; foes() leaves it out).
      yield* p.wait(2);
      const ok = yield* keptFight(p, { frames: fightFrames, horizon, log, avoidCells: traps, done: q => !close(q, near + 300).length });
      log({ carryFight: ok, beforeRest: true, life: p.life, coffin: p.observe().coffin?.life });
      if (!ok) rested = true;
      if (!rested) continue;
    }
    if (!c.attached) {
      // Walking to it among enemies (3177: skeletons revive beside it) stops
      // when one comes near, and the loop fights first.
      const stop = () => close(p, near).length > 0 || giveUp();
      if (!(yield* grabCoffin(p, { log, avoidCells: traps, stopIf: stop })) && !stop()) return { reached: false, reason: 'no grab' };
      continue;
    }
    if (rest && !rested) {
      yield* restCoffin(p, { log, avoidCells: traps, near, horizon });
      continue;
    }
    // A rock switch on the only way to the door: cross it from its edge.
    if (traps.size) {
      const box = p.lib.boxes().find(b => b.name === door), goals = new Set();
      if (box) for (let cz = box.z0 >> 8; cz <= (box.z1 - 1) >> 8; cz++) for (let cx = box.x0 >> 8; cx <= (box.x1 - 1) >> 8; cx++) goals.add(`${cx},${cz}`);
      const live = new Map(p.lib.floorSwitches().map(s => [`${s.x >> 8},${s.z >> 8}`, s]).filter(([k]) => traps.has(k)));
      const cross = box && trapToCross(p, live, goals);
      if (cross) {
        const r = yield* crossDropSwitch(p, cross, { avoidCells: traps, log, drag: true });
        log({ carryCrossed: cross.cell, ...r, life: p.life, attached: p.observe().coffin?.attached });
        traps.delete(cross.cell);
        if (!r.done) continue;
      }
    }
    const r = yield* guardedNavigate(p, door, { frames: 2400, ...avoid, stopIf: () => !p.observe().coffin?.attached ||
      struggling(p.observe().coffin) || close(p, near).length > 0 || giveUp() || p.story !== story }, { horizon, move: (t, o) => p.dragTo(t, o) });
    log({ drag: door, reason: r.reason, scene: p.scene, life: p.life, coffin: p.observe().coffin && { grip: p.observe().coffin.grip, life: p.observe().coffin.life } });
    if (r.reached || p.scene !== scene) return { reached: true, reason: r.reason };
    // A story beat on the way (3124's CD22 trap plays cutscene 19 and starts
    // the escort clock): hand back to the caller at once. The story-58 keep
    // let one leg run on 14,500 frames after it and spent the clock.
    if (p.story !== story) return { reached: false, reason: 'story' };
    if (r.reason === 'danger') {
      // A trial was hit: let go and let the lookahead dodge and fight for a
      // while (as advance does for a guarded walk), then pull on.
      // Nothing near: the danger is on the way ahead (3177's way to CD22 bends
      // west through a skeleton's patrol, 1300 units off at the start). Go and
      // fight until one foe is down, since dodging here only repeats the trial.
      yield* p.wait(2);
      const n0 = foes(p).length, far = !close(p, near + 300).length;
      if (far && n0) yield* keptFight(p, { frames: fightFrames, horizon, log, avoidCells: traps, done: q => foes(q).length < n0 || giveUp() });
      else yield* clearRoom(p, { frames: 90, horizon, name: false, done: () => false });
      log({ carryFight: true, danger: true, far, life: p.life, foes: foes(p).map(e => [e.kind, Math.round(e.x), Math.round(e.z)]) });
    }
  }
  return { reached: p.scene !== scene, reason: p.scene !== scene ? 'scene' : 'legs' };
}
