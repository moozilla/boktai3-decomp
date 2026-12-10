import { waitForField } from '../tactics/white-forest-merchant.mjs';

// Bank 0013 (scene 3238, story 53) on the unchanged battery: Django's energy 168 of 180, the
// solar bank 500. The room's Solar Stand (DC21, proc 1182 at (512,768); its trigger point
// (640,1152)). Django walks up to it from the south and presses A facing it:
// ResourceStation_CheckInteraction starts the stand sequence (Player_BeginResourceStationInteraction,
// tetherMode 8) and puts the stand in state 1. Holding A, Player_UpdateHeldInteraction reaches
// phase 2 (energy below the maximum, balance above 0) and sets statusFlags 0x40 each frame, and
// ResourceStation_TransferStoredResource moves the bank into the energy one a frame, 168 -> 180
// (phase 3 when full). Letting go ends the sequence; the stand goes back to state 0.
// Probe: tools/pilot/probes/solar-stand.mjs.
// Reviewed: observer solar-stand-v1 at the first field poll, at the first poll in phase 2 (drawing),
// at the first poll with the energy full, and at the close after letting go.
const OBSERVER = 'solar-stand-v1';
const DESTROY = 0x0804f418;

export default {
  id: 'solar-stand-withdraw',
  title: 'Solar Stand - draw the solar bank into the gun\'s energy',
  save: 'build/saves/0013.sav',
  rawBattery: true,
  *play(p) {
    const s16 = v => (v << 16) >> 16;
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const station = () => {
      for (let t = p.u32(0x03005280 + 8 * 8), n = 0; t && n < 1024; t = p.u32(t + 4), n++) {
        if (p.u16(t + 0x12) & 1) continue;
        if (((p.u32(t + 0xc) & ~1) >>> 0) === ((DESTROY & ~1) >>> 0)) return t;
      }
      return 0;
    };
    const fields = () => {
      const s = station(), g = p.u32(0x02000710), P = p.u32(0x02000580);
      return { observer: OBSERVER, scene: p.scene, story: p.story,
        stationState: s ? u8(s + 0x262) : 0, stationNearby: s ? u8(s + 0x264) : 0,
        balance: g ? p.u32(g + 0x77c) | 0 : 0, energy: P ? p.u16(P + 0x428) : 0,
        statusFlags: P ? p.u32(P + 0x20) >>> 0 : 0, tetherMode: P ? u8(P + 0x457) : 0,
        tetherPhase: P ? u8(P + 0x458) : 0, playerX: P ? s16(p.u16(P + 0x30)) : 0,
        playerZ: P ? s16(p.u16(P + 0x34)) : 0 };
    };
    yield* p.continueSave();
    if (p.scene !== 3238 || p.story !== 53) return false;
    p.beginSegment();
    const life = p.life;
    if (!(yield* waitForField(p, 80))) return false;
    const marks = [
      () => true,
      f => f.tetherMode === 8 && f.tetherPhase === 2 && f.stationState === 1,
      f => f.tetherMode === 8 && f.energy === 180,
    ];
    let pending = null;
    const base = p.reviews.length;
    p.onSample = () => {
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const k = p.reviews.length - base, f = fields();
      if (k < marks.length && marks[k](f)) pending = { f, tick: p.tick };
    };
    const start = fields();
    if (start.energy !== 168 || start.balance !== 500 || !station()) return false;
    p.caption('Walk up to the Solar Stand');
    if (!(yield* p.navigate([640, 1090], { frames: 900, tolerance: 16 })).reached) return false;
    yield* p.hold('up', 4);
    yield* p.wait(10);
    p.caption('Hold A on it: the solar bank flows into the gun');
    yield* p.hold('a', 2);
    for (let i = 0; i < 120 && p.reviews.length - base < marks.length; i++) yield* p.hold('a', 1);
    if (p.reviews.length - base < marks.length) return false;
    yield* p.hold('a', 20);
    p.onSample = null;
    p.caption('Let go');
    yield* p.wait(40);
    const f = fields(), tick = p.tick;
    for (let k = 0; k < 10 && p.tick <= tick; k++) yield* p.wait(1);
    p.review('observer', f);
    return p.life === life && f.energy === 180 && f.balance === 488 && f.stationState === 0;
  },
};
