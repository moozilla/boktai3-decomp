import { clearRoom, foes, locked, untilControl } from '../story.mjs';
import { CLEAR_FIRST, GUARDED, clockLeft, escortRoom } from '../tactics/escort.mjs';

// The Count's coffin out of the Ancient Tree, one leg of Otenko's clock at a
// time (notes/pilot-continuous_2026-12-07.md "The escort clock, measured"):
//
//   LEG=1: 3192's ring -> CD24 3219 (its Axe Armor: fight it first) -> CD23
//          3148 -> 3141 -> 3124 (the CD22 trap: cutscene 19, story 58, the
//          clock frozen; it ends in 3112) -> 3112 -> 3107's ring. Not by
//          3187 and 3177: 3177's two skeletons stand on its only way and get
//          up again about 900 frames after each fall; no pull got past them
//          for less than 55 damage.
//   LEG=2: 3107's ring -> 3095 -> 3091 -> 3035 -> 3028 -> 3016 -> 3011's ring
//   LEG=3: 3011's ring -> 2984 -> 2973 -> 2969 -> 2961 -> 6201 (its trap sets
//          story 59 with the coffin pulled)
//
//  Each room is played by trial
// (tactics/escort.mjs escortRoom: the lookahead search of this segment): a
// plain pull, then pulls that never go on with a standing foe within 500,
// 700, 900 or 1,200 units (fight it down first, coffin on the floor).
// Room damage budget: 12% of max life (20 at 170), as the standard.
//
//   LEG=1 node tools/pilot/continuous.mjs play tools/pilot/continuous/escort.mjs
const leg = Number(process.env.LEG ?? 1);
const LEGS = {
  1: { ring: 3107, story: 58 },
  2: { ring: 3011, story: 58 },
  3: { ring: null, story: 59 },
};
// The exit of each room on the way (CD22 unless listed).
// 6201 is entered by CD22 (from 2961) and its goal is not a door: the trap
// area 0x4CA7 (scene_6201_trap), entered by Django with the coffin pulled
// (gs[0x85c] == 6), sets story 59.
const EXITS = { 3192: 'CD24', 3219: 'CD23', 6201: '4CA7' };
const STRATEGIES = [{ wait: 0, fight: 0 }, ...CLEAR_FIRST, GUARDED[1], GUARDED[3]];
const RINGS = new Set([3107, 3011]);

// 3219, with the coffin left in 3192's ring (the clock stopped): a floor of
// spikes (four SceneIndicators, power 15, cells (4,5) (4,6) (4,7) (5,7))
// closes the way from CD22 to CD23 while floor switch 4 at (1280,1024) is
// up. Its block starts at (1792,1024): two pushes west put it on the switch,
// which pauses the spikes, and ancient_tree_3219_set_state makes it stay
// there (r708[0x147.4] = 1, read on every later entry). The Axe Armor on the
// way is fought first (278 frames, no damage, measured; it is back on every
// entry).
const solved3148 = p => { const v = p.u32('gGameVariables'); return Boolean((p.u16(v + 0x146) >> 13) & 1); };
const solved3219 = p => { const v = p.u32('gGameVariables'); return Boolean((p.u16(v + 0x146) >> 12) & 1); };
function* prepare3219(p, log) {
  if (solved3219(p) && solved3148(p)) return true;
  p.caption('Ahead without the coffin: the spikes in 3219');
  yield* p.navigate('CD24', { frames: 2000 });
  if (!(yield* untilControl(p, { log, quiet: 20 })) || p.scene !== 3219) return false;
  // 3219's Axe Armor, before it comes near (278 frames, no damage, measured).
  yield* clearRoom(p, { frames: 3000, horizon: 50, name: false });
  for (let i = 0; i < 2 && !solved3219(p); i++) {
    const b = p.blocks().find(x => x.kind === 0);
    log({ block: b, foes: foes(p).length });
    if (!b || !(yield* p.pushBlock(b.name, 'west'))) break;
    yield* p.wait(20);
  }
  log({ solved3219: solved3219(p), life: p.life });
  if (!solved3219(p)) return false;
  if (!solved3148(p)) {
    // 3148's block (2048,512) closes the corridor from CD24 (the 3219 side)
    // to the rest of the room; one push west puts it on its mark and
    // ancient_tree_3148_set_state keeps it there (r708[0x147.5] = 1).
    p.caption('Ahead without the coffin: the block in 3148');
    yield* p.navigate('CD23', { frames: 3000 });
    if (!(yield* untilControl(p, { log, quiet: 20 })) || p.scene !== 3148) return false;
    const b = p.blocks().find(x => x.kind === 0);
    log({ block3148: b, foes: foes(p).map(e => [e.kind, Math.round(e.x), Math.round(e.z)]) });
    if (b) yield* p.pushBlock(b.name, 'west');
    yield* p.wait(20);
    log({ solved3148: solved3148(p), life: p.life });
    if (!solved3148(p)) return false;
    yield* p.navigate('CD24', { frames: 3000 });
    if (!(yield* untilControl(p, { log, quiet: 20 })) || p.scene !== 3219) return false;
  }
  yield* p.navigate('CD22', { frames: 3000 });
  return (yield* untilControl(p, { log, quiet: 20 })) && p.scene === 3192;
}

export default {
  id: `escort-leg-${leg}`,
  title: `The coffin escort, leg ${leg}${LEGS[leg].ring ? ` to ${LEGS[leg].ring}'s ring` : ' to 6201 (story 59)'}`,
  params: { leg },
  *play(p) {
    const log = e => process.stderr.write(JSON.stringify({ f: p.frame, ...e }) + '\n');
    const { ring, story } = LEGS[leg];
    if (!(yield* untilControl(p, { log }))) return false;
    p.beginSegment();
    const timerStopped = () => !(p.$.gCountdownTimer?.remaining > 0) && clockLeft(p) === 0;
    if (leg === 1 && p.scene === 3192 && !timerStopped()) {
      // The story-57 head left the coffin outside 3192's ring with the last
      // leg's clock still running: into the ring first (it stops), so the
      // leg starts with all 18,000 frames when it leaves.
      p.caption("Into Otenko's ring (3192)");
      const r = yield* escortRoom(p, '92C4', { log, strategies: STRATEGIES, frames: 3000, arrived: timerStopped });
      log({ ringDone: r.ok, clock: clockLeft(p) });
      if (!r.ok) return false;
    }
    if (leg === 1 && p.scene === 3192 && !(yield* prepare3219(p, log))) return false;
    for (let rooms = 0; rooms < 12; rooms++) {
      if (!(yield* untilControl(p, { log, quiet: 20 }))) return false;
      yield* p.wait(1);
      const scene = p.scene, s0 = p.story;
      log({ room: scene, story: s0, clock: clockLeft(p), life: p.life });
      if (ring !== null && scene === ring) {
        // Into the ring: pull through the ring box until the clock stops.
        const box = p.lib.boxes().find(b => b.name === '92C4');
        if (!box) return false;
        p.caption(`Into Otenko's ring (${scene})`);
        const r = yield* escortRoom(p, '92C4', { log, strategies: STRATEGIES, frames: 3000, arrived: timerStopped });
        log({ ringDone: r.ok, clock: clockLeft(p) });
        return r.ok && timerStopped();
      }
      const exit = EXITS[scene] ?? 'CD22';
      p.caption(`Pull the coffin through ${scene} to ${exit}`);
      // A trap's cutscene (3124's CD22) freezes the clock in the room: the
      // timer task is gone while frames are left (it exists from about 80
      // frames after each room entry).
      const start = p.frame;
      const frozen = () => p.scene === scene && p.frame - start > 300 && (p.lib.message().open || (locked(p) && !p.$.gCountdownTimer)) && clockLeft(p) > 0;
      const r = yield* escortRoom(p, exit, { log, strategies: STRATEGIES, frames: 6000,
        arrived: () => p.scene !== scene || p.story !== s0 || frozen(), accept: frozen });
      if (!r.ok) { log({ stop: 'room failed', scene, results: r.results }); return false; }
      if (p.story !== s0 || frozen()) {
        // A story beat on the way (3124's trap, 6201's): its cutscene.
        if (!(yield* untilControl(p, { log }))) return false;
        if (p.story >= story && ring === null) return true;
      }
      if (RINGS.has(scene) && p.scene !== scene) continue;
    }
    return false;
  },
};
