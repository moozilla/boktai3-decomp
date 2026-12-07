import { untilControl } from '../story.mjs';
import { GUARDED, clockLeft, escortRoom } from '../tactics/escort.mjs';

// The Count's coffin out of the Ancient Tree, one leg of Otenko's clock at a
// time (notes/pilot-continuous_2026-12-07.md "The escort clock, measured"):
//
//   LEG=1: 3192's ring -> 3187 -> 3177 -> 3154 -> 3148 -> 3141 -> 3124 (the CD22
//          trap: cutscene 19, story 58, the clock frozen; it ends in 3112) ->
//          3112 -> 3107's ring
//   LEG=2: 3107's ring -> 3095 -> 3091 -> 3035 -> 3028 -> 3016 -> 3011's ring
//   LEG=3: 3011's ring -> 2984 -> 2973 -> 2969 -> 2961 -> 6201 (its trap sets
//          story 59 with the coffin pulled)
//
// Every room's exit on the way is CD22. Each room is played by trial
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
const STRATEGIES = [{ wait: 0, fight: 0 }, ...GUARDED];
const RINGS = new Set([3107, 3011]);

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
    for (let rooms = 0; rooms < 12; rooms++) {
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
      p.caption(`Pull the coffin through ${scene}`);
      const r = yield* escortRoom(p, 'CD22', { log, strategies: STRATEGIES, frames: 6000,
        arrived: () => p.scene !== scene || p.story !== s0 });
      if (!r.ok) { log({ stop: 'room failed', scene, results: r.results }); return false; }
      if (p.story !== s0) {
        // A story beat on the way (3124's trap, 6201's): its cutscene.
        if (!(yield* untilControl(p, { log }))) return false;
        if (p.story >= story && ring === null) return true;
      }
      if (RINGS.has(scene) && p.scene !== scene) continue;
    }
    return false;
  },
};
