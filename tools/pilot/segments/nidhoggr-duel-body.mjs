import duel from './nidhoggr-duel.mjs';
import { untilControl } from '../story.mjs';

// Bank 0046 (story 144, scene 4915) on the unchanged battery: the interior duel as
// nidhoggr-duel (ten Saber strikes), then its aftermath in 4859. At appearance point 57,
// proc slot 4861 places the defeated Nidhoggr as a locked NidhoggrDuel (-i 1 -D 3) at
// (1152, 768, 2304) and slot 4864 calls proc slot 1150, whose case for gs[0x5AC] = 4
// schedules two scene-command packets to it (DDD0 -n 0x917F -k 4):
// * after 60 frames command 17 with 1 (messageParameter: while locked, every 16 frames
//   NidhoggrDuel_UpdateAnimationAndTargets calls NidhoggrDuel_EmitSpriteParticles, two
//   SparkParticle_Spawn bursts) and command 18 (special action 8,
//   NidhoggrDuel_UpdateAnimationSeventeen, which requests state 17,
//   NidhoggrDuel_UpdateTimedHideState: animation 11, the sprite blinks out);
// * 186 frames later command 17 with 0 and command 0 (special action 0,
//   NidhoggrDuel_UpdateStateNineAction, which requests state 9,
//   NidhoggrDuel_UpdateHiddenState).
// The story moves to 146.
// Reviewed: observer nidhoggr-body-v1 at the start, at the first input poll that sees the
// body in state 17 and the first that sees state 9 (each with a poll 10 frames later), and after control
// returns (story 146; the body is gone by then).
const OBSERVER = 'nidhoggr-body-v1';
const TASK_LIST8 = 0x03005280 + 8 * 8, DUEL_DESTROY = 0x0802bf88;

export default {
  id: 'nidhoggr-duel-body',
  title: 'Nidhoggr - the interior duel and the body that fades',
  save: 'build/saves/0046.sav',
  rawBattery: true,
  *play(p) {
    const task = () => {
      for (let t = p.u32(TASK_LIST8), n = 0; t && n < 1024; t = p.u32(t + 4), n++)
        if (!(p.u16(t + 0x12) & 1) && ((p.u32(t + 0xc) & ~1) >>> 0) === DUEL_DESTROY) return t;
      return 0;
    };
    const fields = () => {
      const t = task(), byte = offset => t ? p.u16(t + (offset & ~1)) >> ((offset & 1) * 8) & 0xff : 0;
      return { observer: OBSERVER, scene: p.scene, story: p.story, requested: byte(0xaa), state: byte(0xab),
        action: byte(0xae), messageParameter: byte(0x1a7), flags: t ? p.u32(t + 0x9c) >>> 0 : 0,
        sparkPool: p.u32(0x02000168) >>> 0, randomIndex: p.u16(0x03005308) };
    };
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      return f;
    }
    yield* p.continueSave();
    yield* p.wait(30);
    p.beginSegment();
    yield* sample();
    // The hook marks the first input poll that sees the locked body in state 17 and the first
    // that sees it in state 9, each with a poll 10 frames later. Reviews are restored on a rewind.
    const base = p.reviews.length;
    let pending = null;
    p.onSample = () => {
      if (pending && p.frame <= pending.frame) pending = null;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      if (p.scene !== 4859) return;
      const n = p.reviews.length - base, f = fields();
      if (n === 0 || n === 2 ? f.state === (n ? 9 : 17) : n < 4 && p.frame >= p.reviews[base + n - 1].frame + 10)
        pending = { f, tick: p.tick, frame: p.frame };
    };
    if (!(yield* duel.play(p, { continuous: true }))) return false;
    p.caption('The defeated Nidhoggr fades');
    if (!(yield* untilControl(p, { ready: q => q.story === 146 && p.reviews.length === base + 4, quiet: 30, limit: 3000 })))
      return false;
    p.onSample = null;
    const last = yield* sample();
    const score = p.summary();
    return last.story === 146 && score.strikes === 10 && score.connected === 10;
  },
};
