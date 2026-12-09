import { advance } from '../story.mjs';

// Bank 0067 (story 175, world map) on the unchanged battery. Bank 0068 (Paradise, first visit)
// cannot be played: its Continue leaves the player at (0,0,0) with no input reaching it
// (notes/outcome-fixes_2026-12-06.md), so this enters Paradise from the world map as
// paradise-arrival-story-character does, then walks the story with story.mjs `advance`:
// 6079 (176) -> 6086 (177, 178) -> 6092 (179) -> 6102 (181) -> 6109 (182) -> 6115.
// In 6115, talking to Phantom Sabata starts cutscene 126 (proc 6046). Step 17 runs proc 1768:
// a repeating script (0xBC1E) drops rocks (proc 1232: FallingObject type 1) every 30-60
// frames until step 33 (proc 1769) stops it. A type-1 rock that lands (state 1) runs
// FallingObject_UpdateShatter (sFallingObjectStateCallbacks row 1 maps states 1-3 to it):
// bouncing debris, parameter 30, then `remove` after 30 frames. The cutscene ends with story 183 (proc 6026) and the story reaches 184.
// Reviewed: observer falling-object-v1 (the story value and the first falling object) on
// arrival in 6115, at the first poll that sees a rock shattering, and after the cutscene.
const OBSERVER = 'falling-object-v1';
const MANAGER = 0x0200046c;

function* toParadise(p) {
  try { yield* p.continueSave(1500); } catch { /* on the world map */ }
  if (!(yield* p.until(() => p.tasks().some(t => t.update === 'WorldMap_OnUpdate' && !t.dead), 1800))) return false;
  yield* p.wait(120);
  const menu = Number(p.tasks().find(t => t.update === 'WorldMap_OnUpdate' && !t.dead).task);
  const cursor = p.u32(menu + 1368); // WorldMapMenu.selectionCursor
  const goal = { x: p.u16(cursor + 164 + 16 * 7), y: p.u16(cursor + 166 + 16 * 7) }; // entries[7]
  const pos = () => ({ x: p.u16(cursor + 152) << 16 >> 16, y: p.u16(cursor + 154) << 16 >> 16 });
  for (let n = 0; n < 400 && (pos().x !== goal.x || pos().y !== goal.y); n++) {
    const { x, y } = pos();
    yield* p.hold([x < goal.x ? 'right' : x > goal.x ? 'left' : null, y < goal.y ? 'down' : y > goal.y ? 'up' : null]
      .filter(Boolean).join('+'), 1);
  }
  yield* p.wait(30);
  if (p.u16(menu + 1324) !== 7) return false; // WorldMapMenu.selection
  yield* p.hold('a', 2);
  return yield* p.until(() => p.scene === 6079 && p.position && p.position.x > 0, 900);
}

export default {
  id: 'paradise-phantom-sabata-rocks',
  title: 'Paradise - to Phantom Sabata, whose cutscene drops shattering rocks',
  save: 'build/saves/0067.sav',
  rawBattery: true,
  *play(p) {
    p.caption('World map: to Paradise');
    if (!(yield* toParadise(p))) return false;
    p.beginSegment();
    const head = () => { const m = p.u32(MANAGER); return m ? p.u32(m + 0x1c) : 0; };
    const fields = () => {
      const h = head(), byte = o => h ? p.u16(h + (o & ~1)) >> (8 * (o & 1)) & 0xff : 0;
      return { observer: OBSERVER, scene: p.scene, story: p.story, type: byte(2), state: byte(4), remove: byte(0xd),
        timer: h ? p.u16(h + 6) : 0, parameter: h ? p.u16(h + 8) : 0 };
    };
    function* sample(keys = 0) {
      const f = fields();
      const tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.hold(keys, 1);
      p.review('observer', f);
      return f;
    }
    p.caption('Paradise: follow the story to Phantom Sabata');
    if (!(yield* advance(p, { goal: q => q.scene === 6115, rooms: 60 })) || p.story !== 182) return false;
    yield* sample();
    // The talk and the cutscene run inside advance, and its goal is tested only with Django in
    // control, so the first shattering rock is sampled from the per-frame hook: the fields read
    // at the end of a frame are what the next input poll sees (as `sample` does). Reviews and
    // frames are restored on a rewind, so a sample taken in a discarded trial is dropped and
    // taken again on the kept path.
    const base = p.reviews.length;
    let pending = null;
    p.onSample = () => {
      if (pending && p.frame <= pending.frame) pending = null;
      if (p.reviews.length > base) return;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const f = fields();
      if (f.type === 1 && f.state >= 1 && f.parameter === 30) pending = { f, tick: p.tick, frame: p.frame };
    };
    p.caption('Phantom Sabata: the cutscene drops rocks');
    const done = yield* advance(p, { goal: q => q.story >= 184, rooms: 10 });
    p.onSample = null;
    if (!done || p.reviews.length !== base + 1) return false;
    yield* p.wait(30);
    const last = yield* sample();
    return last.scene === 6115 && last.state === 0 && last.type === 0;
  },
};
