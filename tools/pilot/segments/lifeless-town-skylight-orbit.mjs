import { waitForField } from '../tactics/white-forest-merchant.mjs';

// Bank 0012 (story 49, scene 3154) on the unchanged battery with the title's sensor
// calibration. Through CD22 into 3148 in the dark. The room's procedure 3150 creates the
// OrbitBackground (the dark vignette around Django; `-m 1`, enabled) and calls procedure 1170
// with mode 0 (a skylight area): a trap on the room region (0xa679) asks Solar_GetLevel every
// time it fires; below 1 it runs OrbitBackground_Enable, at 1 or more OrbitBackground_Disable
// (enabled = 0; OrbitBackground_UpdateVisibility then turns BG1 off: the vignette goes).
// Django looks round the dark room (vignette on), steps back through CD23 into 3154 while the
// sun comes out (sensor 64, applied while the game's measurement is off for the transition:
// raised in the middle of a room, the port reads it at once and the ROM a few frames later),
// and comes back into 3148 in the sun: the trap's first run turns the vignette off.
// Probe: the segment itself on the port (`probes/probe.mjs`, PILOT_LOG=1).
// Reviewed: observer orbit-background-v1 at the segment start, in 3148 in the dark (enabled 1),
// back in 3154 in the sun, in 3148 in the sun (enabled 0) and at the close.
const OBSERVER = 'orbit-background-v1';
const ORBIT = 0x0200048c;

export default {
  id: 'lifeless-town-skylight-orbit',
  title: 'Lifeless Town - sunlight through the skylight lifts the dark vignette',
  save: 'build/saves/0012.sav',
  rawBattery: true,
  calibrateSensor: true,
  *play(p) {
    const s16 = v => (v << 16) >> 16;
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const log = (...a) => process.env.PILOT_LOG && console.log(...a);
    const fields = () => {
      const o = p.u32(ORBIT), g = p.u32(0x02000710), P = p.u32(0x02000580);
      return { observer: OBSERVER, scene: p.scene, story: p.story,
        sunLevel: g ? p.u16(g + 0x876) : 0,
        orbitId: o ? p.u16(o + 0x1c) : 0, enabled: o ? u8(o + 0x1f) : 0, specialMode: o ? u8(o + 0x37) : 0,
        playerX: P ? s16(p.u16(P + 0x30)) : 0, playerZ: P ? s16(p.u16(P + 0x34)) : 0 };
    };
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      log('sample', p.tick, JSON.stringify(f));
      return f;
    }
    function* arrive(scene) {
      if (!(yield* p.until(() => p.scene === scene, 300))) { log("arrive?", scene, p.scene, p.story, JSON.stringify(p.position), p.observe().dialogue.open); return false; }
      yield* waitForField(p, 40);
      yield* p.wait(60);
      return p.scene === scene;
    }
    yield* p.continueSave();
    if (p.scene !== 3154 || p.story !== 49) return false;
    p.beginSegment();
    const life = p.life;
    if (!(yield* waitForField(p, 80))) return false;
    yield* p.wait(30);
    yield* sample();
    p.caption('Through the east door into the dark room');
    yield* p.navigate([2700, 1920], { frames: 900, eventWait: 40 });
    if (!(yield* arrive(3148))) return false;
    const dark = yield* sample();
    if (!dark.orbitId || dark.enabled !== 1 || dark.sunLevel !== 0) return false;
    p.caption('Back out while the sun comes out');
    p.setSunWhenIdle(64);
    yield* p.navigate('CD23', { frames: 600, eventWait: 40 });
    if (!(yield* arrive(3154))) return false;
    yield* p.until(() => fields().sunLevel > 0, 600);
    yield* p.wait(20);
    const out = yield* sample();
    if (out.sunLevel === 0 || p.sunPending) return false;
    p.caption('Into the skylit room again');
    yield* p.navigate([2700, 1920], { frames: 900, eventWait: 40 });
    if (!(yield* arrive(3148))) return false;
    const lit = yield* sample();
    if (!lit.orbitId || lit.enabled !== 0 || lit.sunLevel === 0) return false;
    yield* p.wait(30);
    yield* sample();
    return p.life === life && p.scene === 3148;
  },
};
