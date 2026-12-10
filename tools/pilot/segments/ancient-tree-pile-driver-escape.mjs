import { untilControl } from '../story.mjs';
import { armGenerators, dockCoffin, enterPurification, dodgeVisibleVolleys } from '../tactics/pile-driver.mjs';
import { grabCoffin } from '../tactics/carry.mjs';

// Bank 0025 (6211, story 84, the Ancient Tree Pile Driver) on the unchanged battery, the sensor
// calibrated at the title as a player does and then raised to sunlight. Read from the game
// (probe tools/pilot/probes/pile-escape.mjs):
// * Pulling the coffin south in 6211 runs the script that sets story 85 and creates the rig;
//   dockCoffin, armGenerators and enterPurification take it to the purification in 6195.
// * The shadow (the rig) breaks the generators one at a time (PileDriverRig_TickSubjectAction);
//   with none re-armed, PileDriver_WaitRigRelease counts 120 frames with no active generator,
//   stops the rig, and PileDriver_WaitRigIdle sends the coffin crawling away from the center
//   (TetherActor_BeginDirectedState: state 15, UpdateDirectedEntryTransition, state 16
//   UpdateDirectedState/UpdateDirectedMovement, 5 a frame in 30-frame bursts).
// * Django takes hold (tetherMode 6): TetherActor_SelectNextState gives state 17
//   (UpdateReverseDirectedState/UpdateReverseDirectedMovement): the coffin goes on crawling
//   at 6 a frame and TetherActor_LimitPlayerDistance drags Django after it while he only holds A.
// * Pulled back within 70 of the center (PileDriver_WaitTetherReturn, CanAcquireTether) the rig
//   takes the coffin again and the purification restarts (variant 2). Farther than 800 it fails.
// * The rig's scheduled action here is the angle burst (dodgeVisibleVolleys): no damage.
// Reviewed: observer pile-escape-v1 at the segment start, at the first poll with the coffin
// crawling (state 16 moved off the center), at the first poll in state 17 with Django dragged
// more than 60 from the spot where he took hold, at the first poll after the restart (pilePhase 10, the coffin
// back in the rig), and at the close.
const OBSERVER = 'pile-escape-v1';
const COFFIN = 0x02000488;

export default {
  id: 'ancient-tree-pile-driver-escape',
  title: 'Ancient Tree - the coffin escapes a stalled Pile Driver',
  save: 'build/saves/0025.sav',
  rawBattery: true,
  calibrateSensor: true,
  *play(p) {
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const s16 = v => (v << 16) >> 16;
    const fields = () => {
      const c = p.u32(COFFIN), D = p.u32('gPileDriver'), P = p.u32(0x02000580);
      return { observer: OBSERVER, scene: p.scene, story: p.story,
        state: c ? u8(c + 0x255) : 0, x: c ? s16(p.u16(c + 0x50)) : 0, z: c ? s16(p.u16(c + 0x54)) : 0,
        directedTimer: c ? p.u16(c + 0x46a) : 0, directedHeading: c ? p.u16(c + 0x46c) : 0,
        playerX: P ? s16(p.u16(P + 0x30)) : 0, playerZ: P ? s16(p.u16(P + 0x34)) : 0,
        tetherMode: P ? u8(P + 0x457) : 0,
        pilePhase: D ? p.u16(D + 0x4fc) : 0, rigState: D ? p.u16(D + 0x12e8) : 0,
        activeGenerators: D ? u8(D + 0x1f) : 0 };
    };
    yield* p.continueSave();
    yield* p.wait(24);
    if (p.scene !== 6211 || p.story !== 84 || p.observe().pileDriver) return false;
    p.beginSegment();
    const life = p.life;
    p.setSun(64);
    if (!(yield* p.until(() => p.status().player?.sun > 0, 240))) return false;
    // Reviews are taken at the first input poll after each mark holds.
    let marks = [() => true], pending = null;
    const base = p.reviews.length;
    p.onSample = () => {
      if (pending && p.frame <= pending.frame) pending = null;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const k = p.reviews.length - base, f = fields();
      if (k < marks.length && marks[k](f)) pending = { f, tick: p.tick, frame: p.frame };
    };
    p.caption('Pull the coffin toward the Pile Driver');
    yield* grabCoffin(p);
    yield* p.dragTo([1920, 1700], { frames: 600, stopIf: () => p.story !== 84 || p.observe().pileDriver });
    if (!(yield* untilControl(p, { quiet: 20 })) || !p.observe().pileDriver) return false;
    if (!(yield* dockCoffin(p)) || !(yield* untilControl(p, { quiet: 20 }))) return false;
    p.caption('Four generators, one shot each');
    if (!(yield* armGenerators(p))) return false;
    if (!(yield* enterPurification(p))) return false;
    if (p.scene !== 6195) return false;
    const coffin = () => p.$.gTetherActor;
    p.caption('Leave the generators to the shadow');
    const crawling = () => coffin()?.state === 15 || coffin()?.state === 16;
    yield* dodgeVisibleVolleys(p, { done: () => crawling() || p.story !== 85 || p.scene !== 6195 });
    if (!crawling() || p.life !== life) return false;
    const center = p.observe().pileDriver.center;
    marks.push(f => f.state === 16 && (f.x !== center.x || f.z !== center.z));
    // The crawl's script opens a message first.
    for (let k = 0; k < 400 && !(coffin()?.state === 16 && coffin().directedTimer !== 29); k++) {
      if (p.observe().dialogue.open) yield* p.tap('a', 8); else yield* p.wait(1);
    }
    p.caption('Trinity crawls off: catch the coffin');
    for (let k = 0; k < 600 && coffin() && coffin().state !== 17; k++) {
      const c = coffin(), d = Math.hypot(c.position.x - p.position.x, c.position.z - p.position.z);
      if (d > 120) { yield* p.walkTo(c.position.x, c.position.z, { frames: 6, tolerance: 110 }); continue; }
      yield* p.face(c);
      yield* p.drag(0, 2);
    }
    if (coffin()?.state !== 17) return false;
    const held = { x: p.position.x, z: p.position.z };
    marks.push(f => f.state === 17 && f.tetherMode === 6 && Math.hypot(f.playerX - held.x, f.playerZ - held.z) > 60);
    p.caption('Holding on: the coffin drags Django along');
    yield* p.hold('a', 120);
    if (coffin()?.state !== 17) return false;
    p.caption('Pull it back over the center');
    const c = coffin().position, dx = center.x - c.x, dz = center.z - c.z, L = Math.hypot(dx, dz) || 1;
    marks.push(f => f.pilePhase === 10 && (f.state === 13 || f.state === 14));
    yield* p.dragTo([Math.round(center.x + dx / L * 420), Math.round(center.z + dz / L * 420)],
      { frames: 600, stopIf: () => p.observe().pileDriver?.phase !== 12 });
    yield* p.until(() => p.reviews.length - base >= marks.length, 300);
    p.onSample = null;
    if (p.reviews.length - base < marks.length) return false;
    yield* p.wait(20);
    const f = fields(), tick = p.tick;
    for (let k = 0; k < 10 && p.tick <= tick; k++) yield* p.wait(1);
    p.review('observer', f);
    p.caption('The Pile Driver has Trinity again');
    return p.life === life && p.scene === 6195 && p.observe().pileDriver?.phase === 10;
  },
};
