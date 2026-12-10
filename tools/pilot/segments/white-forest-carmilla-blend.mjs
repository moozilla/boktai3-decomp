import frost from './white-forest-frost-armor.mjs';
import { advance } from '../story.mjs';
import { toward } from '../pilot.mjs';

// Bank 0030 (story 101, White Forest before the Frost Armor) on the unchanged battery. Bank
// 0031 (story 103, after the Frost Armor) cannot be used: its Continue re-arms the room's
// defeat-count event with no armor present and the door CD23 never opens (notes/play12).
// So this plays the shipped Frost Armor segment (its own reviews are dropped: this recipe's
// outcome is the observer below), then the story to scene 4136 (story 105 -> 106):
// 4017 -> 4025 (104) -> 4031 (105) -> 4036 -> 4061 -> 4066 -> 4095 -> 4136.
// 4036 is a slippery-floor room (ice cells, flag 0x80): a tap starts a slide that stops only
// at a wall, and two walls (cells (8,2), (8,3)) hurt. Story advance's walk took 80 damage
// there; the hand route below takes none: from floor (5,8) slide N to (5,7), W to (3,7),
// N to floor (3,5), E to (4,5), N to (4,3), E to (6,3), N through floor (6,2) into CD24.
// In 4136 the traps 0x4CA7/0x4CA8 (story < 106) start cutscene 45 or 46 (Carmilla and
// Sabata), which sends screen.blend_palette twice (steps 19 and 26):
// SceneCommands_BlendPalette sets gObjPaletteEffect = 1 (argument 6) and queues an object
// palette fade (ColorFade_QueueCommand mode 2, then 1).
// Reviewed: observer obj-palette-blend-v1 on arrival in 4136, at the first poll that sees the
// blend (gObjPaletteEffect 1), 60 frames later, and after the cutscene (story 106).
const OBSERVER = 'obj-palette-blend-v1';
const EFFECT = 0x030051c8, LEVEL = 0x030051d4, FLAGS = 0x03005210;
const DIRS = { n: [0, -1], s: [0, 1], w: [-1, 0], e: [1, 0] };

function* slide(p, d, tap) {
  const pos = p.position;
  yield* p.hold(toward(pos, { x: pos.x + DIRS[d][0] * 100, z: pos.z + DIRS[d][1] * 100 }), tap);
  let last = null, still = 0;
  for (let n = 0; n < 240 && still < 6 && p.position; n++) {
    yield* p.wait(1);
    const q = p.position;
    if (!q) break;
    still = last && q.x === last.x && q.z === last.z ? still + 1 : 0;
    last = { x: q.x, z: q.z };
  }
}

export default {
  id: 'white-forest-carmilla-blend',
  title: 'White Forest - across the ice room to Carmilla, whose cutscene blends the palette',
  save: 'build/saves/0030.sav',
  rawBattery: true,
  *play(p) {
    yield* frost.play(p);
    if (p.story !== 103 || p.scene !== 4017) return false;
    p.reviews.length = 0;
    const fields = () => ({ observer: OBSERVER, scene: p.scene, story: p.story,
      effect: p.u32(EFFECT) & 0xff, level: p.u32(LEVEL), flags: p.u16(FLAGS) });
    function* sample() {
      const f = fields();
      const tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      return f;
    }
    p.caption('White Forest: follow the story to the ice room');
    if (!(yield* advance(p, { goal: q => q.scene === 4036, rooms: 20 })) || p.story !== 105) return false;
    p.caption('Slide across the ice to the north door');
    if (!(yield* p.walkTo(1408, 2176, { tolerance: 8 }))) return false;
    for (const [d, tap] of [['n', 20], ['w', 4], ['n', 4], ['e', 20], ['n', 4], ['e', 4], ['n', 40]]) {
      yield* slide(p, d, tap);
      if (p.scene !== 4036) break;
    }
    if (!(yield* p.until(() => p.scene === 4061 && p.position, 300))) return false;
    p.caption('On to Carmilla');
    if (!(yield* advance(p, { goal: q => q.scene === 4136, rooms: 20 })) || p.story !== 105) return false;
    yield* sample();
    // The cutscene runs inside advance, so the blend is sampled from the per-frame hook: the
    // fields read at the end of a frame are what the next input poll sees. Reviews are restored
    // on a rewind, so a sample from a discarded trial is dropped and taken again.
    const base = p.reviews.length;
    let pending = null;
    p.onSample = () => {
      if (pending && p.frame <= pending.frame) pending = null;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const n = p.reviews.length - base;
      const f = fields();
      if ((n === 0 && f.effect === 1) || (n === 1 && p.frame >= p.reviews[base].frame + 60))
        pending = { f, tick: p.tick, frame: p.frame };
    };
    p.caption('Carmilla: the cutscene blends the palette');
    const done = yield* advance(p, { goal: q => q.story >= 106, rooms: 4 });
    p.onSample = null;
    if (!done || p.reviews.length !== base + 2) return false;
    yield* p.wait(30);
    const last = yield* sample();
    return last.scene === 4136 && last.story === 106 && p.life === 240;
  },
};
