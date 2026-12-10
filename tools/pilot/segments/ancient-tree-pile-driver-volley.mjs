import { untilControl } from '../story.mjs';
import { armGenerators, dockCoffin, enterPurification, dodgeVisibleVolleys } from '../tactics/pile-driver.mjs';
import { grabCoffin } from '../tactics/carry.mjs';

// Bank 0025 (6211, story 84) with the title's sensor calibration and the sun raised, the route
// of ancient-tree-pile-driver-escape to the purification (6195): this rig's scheduled action is
// PileDriver_TickAngleBurst (resourceIndex 1). It counts scheduledFrame up to
// scheduledInterval (600), then aims scheduledAngle at Django minus 32 (gGameState
// positionX/Z against the rig origin) and over five frames (scheduledStep 0-4) emits a
// DirectionBurst at each of five angles 16 apart, then starts the count again.
// dodgeVisibleVolleys keeps Django off the rays. The recipe closes after the first volley.
// Reviewed: observer pile-volley-v1 at the segment start, in the purification while the count
// runs (scheduledFrame 300), during the first volley (scheduledStep 3), at the first poll of the
// next count (scheduledFrame 30) and at the close.
const OBSERVER = 'pile-volley-v1';

export default {
  id: 'ancient-tree-pile-driver-volley',
  title: 'Ancient Tree - the Pile Driver fires a volley of five rays at Django',
  save: 'build/saves/0025.sav',
  rawBattery: true,
  calibrateSensor: true,
  *play(p) {
    const s16 = v => (v << 16) >> 16;
    const fields = () => {
      const D = p.u32('gPileDriver'), P = p.u32(0x02000580);
      const at = o => D ? p.u16(D + o) : 0;
      return { observer: OBSERVER, scene: p.scene, story: p.story,
        pilePhase: at(0x4fc), scheduledFrame: at(0x134c), scheduledInterval: at(0x134e),
        scheduledStep: at(0x1350), scheduledAngle: at(0x1356),
        playerX: P ? s16(p.u16(P + 0x30)) : 0, playerZ: P ? s16(p.u16(P + 0x34)) : 0 };
    };
    yield* p.continueSave();
    yield* p.wait(24);
    if (p.scene !== 6211 || p.story !== 84 || p.observe().pileDriver) return false;
    p.beginSegment();
    const life = p.life;
    p.setSun(64);
    if (!(yield* p.until(() => p.status().player?.sun > 0, 240))) return false;
    // Reviews are taken at the first input poll after each mark holds.
    const marks = [() => true], base = p.reviews.length;
    let pending = null;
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
    if (p.scene !== 6195 || p.$.gPileDriver.resourceIndex !== 1) return false;
    marks.push(f => f.scene === 6195 && f.scheduledFrame === 300,
      f => f.scheduledStep === 3,
      f => f.scheduledStep === 5 && f.scheduledFrame === 30);
    p.caption('The rig counts down, then fires five rays: stay between them');
    yield* dodgeVisibleVolleys(p, { done: () => p.reviews.length - base >= marks.length || p.scene !== 6195 });
    p.onSample = null;
    if (p.reviews.length - base < marks.length) return false;
    yield* p.wait(20);
    const f = fields(), tick = p.tick;
    for (let k = 0; k < 10 && p.tick <= tick; k++) yield* p.wait(1);
    p.review('observer', f);
    return p.life === life && p.scene === 6195;
  },
};
