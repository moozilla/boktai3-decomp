import fs from 'node:fs';

// Bank 0015 (scene 3107, story 58) on the unchanged battery: the committed ordinary recipe
// reachability-coffin-trap-bounce's controller movie, replayed as recorded. It clears the
// Mummies, drags the coffin through 3112-3154 into 3161 and walks onto the floor trap at
// (1152,512,896); Django falls to 3154 and the coffin is brought down after him.
// * Scene 3154's arrival (the procedure that runs `command 0x9bc7` when the coffin came along)
//   calls TetherActor_BeginDisplayPositionState: state 8, the auxiliary shadow sprite, the
//   coffin drawn 1500 above its place (displayOffsetY 0x5dc).
// * TetherActor_UpdateBounceReturn (state 8) lowers it 30 a frame, then bounces it (offset
//   16-48 for stateFrame 1-7), shakes it for stateFrame <= 11, emits the ring at stateFrame 2
//   (TetherActor_EmitRingEffects: eight particle bursts, whose jitter draws advance
//   gRandomIndex) and at stateFrame 30 returns it to state 0 with chargeReady 1, charge 287.
// The movie was reviewed only at its close, after the bounce; the observer samples here are
// taken during it. Nothing is played beyond the recorded movie.
// Reviewed: observer coffin-bounce-v1 at the segment start (3161, dragging), at the first
// input poll that sees the coffin in state 8 high above (offset >= 1000), the first in the
// bounce with stateFrame 2-5 (ring emitted, shaking), the first back in state 0 with
// chargeReady, and at the close.
const OBSERVER = 'coffin-bounce-v1';
const COFFIN = 0x02000488;
const movie = JSON.parse(fs.readFileSync(new URL('../../portcov/recipes/reachability-coffin-trap-bounce.json', import.meta.url)));

export default {
  id: 'lifeless-town-coffin-trap-bounce',
  title: 'Lifeless Town - the coffin brought down after a floor-trap fall',
  save: 'build/saves/0015.sav',
  rawBattery: true,
  *play(p) {
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const fields = () => {
      const c = p.u32(COFFIN);
      const s16 = v => (v << 16) >> 16;
      return { observer: OBSERVER, scene: p.scene, story: p.story,
        state: c ? u8(c + 0x255) : 0, stateFrame: c ? p.u16(c + 0x256) : 0,
        shakeX: c ? s16(p.u16(c + 0x37e)) : 0, displayOffsetY: c ? p.u16(c + 0x380) : 0,
        shakeZ: c ? s16(p.u16(c + 0x382)) : 0, chargeReady: c ? p.u16(c + 0x384) : 0,
        charge: c ? p.u16(c + 0x386) : 0, randomIndex: p.u16(0x03005308) };
    };
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      return f;
    }
    const start = 9300;
    let poll = 0, begun = false;
    // The start is marked by the per-frame hook too: waiting for a poll here would add a
    // frame to the recorded movie and let go of the coffin.
    const marks = [
      () => true,
      f => f.scene === 3154 && f.state === 8 && f.displayOffsetY >= 1000,
      f => f.scene === 3154 && f.state === 8 && f.stateFrame >= 2 && f.stateFrame <= 5,
      f => f.scene === 3154 && f.state === 0 && f.chargeReady === 1,
    ];
    let pending = null, base = 0;
    for (const [mask, count] of movie.keyRuns) {
      for (let i = 0; i < count; i++) {
        if (poll === start) {
          if (p.scene !== 3161 || p.story !== 58 || u8(p.u32(COFFIN) + 0x255) !== 1) return false;
          p.beginSegment();
          p.caption('Drag the coffin onto the floor trap');
          base = p.reviews.length;
          p.onSample = () => {
            if (pending && p.frame <= pending.frame) pending = null;
            if (pending) {
              if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
              return;
            }
            const n = p.reviews.length - base, f = fields();
            if (n < marks.length && marks[n](f)) pending = { f, tick: p.tick, frame: p.frame };
          };
          begun = true;
        }
        yield* p.hold(mask, 1);
        poll++;
      }
    }
    if (!begun || p.reviews.length - base < marks.length) return false;
    p.onSample = null;
    p.caption('The coffin is back in 3154');
    const end = yield* sample();
    return end.scene === 3154 && end.state === 0;
  },
};
