// Bank 0067 on the unchanged battery opens the world map (scene 2569). Move the cursor to
// entry 7 (Paradise, scene 6079) with the d-pad and confirm with A. On arrival the Paradise
// character (scene actor kind 0x1D) runs command state 97, MessageActor_WaitForState5D, which
// clears enterCommand and requests animation state 0x5d; its animation step
// SceneCharacter_IdleTalkablePose sets flag 0x1000.
// Reviewed: observer scene-character-command-v1 at the first field poll, the poll after, and
// 60 frames later.
const OBSERVER = 'scene-character-command-v1';
export default {
  id: 'paradise-arrival-story-character',
  title: 'World map to Paradise - the waiting story character',
  save: 'build/saves/0067.sav',
  rawBattery: true,
  *play(p) {
    // Title and Continue menus; the save resumes on the world map, not a field, so this
    // stops at its frame limit.
    try { yield* p.continueSave(1500); } catch { /* on the world map */ }
    if (!(yield* p.until(() => p.tasks().some(t => t.update === 'WorldMap_OnUpdate' && !t.dead), 1800))) return false;
    yield* p.wait(120);
    const menu = Number(p.tasks().find(t => t.update === 'WorldMap_OnUpdate' && !t.dead).task);
    const cursor = p.u32(menu + 1368); // WorldMapMenu.selectionCursor (struct MenuCursor)
    const goal = { x: p.u16(cursor + 164 + 16 * 7), y: p.u16(cursor + 166 + 16 * 7) }; // entries[7]
    const pos = () => ({ x: p.u16(cursor + 152) << 16 >> 16, y: p.u16(cursor + 154) << 16 >> 16 });
    p.caption('World map: cursor to Paradise');
    for (let n = 0; n < 400 && (pos().x !== goal.x || pos().y !== goal.y); n++) {
      const { x, y } = pos();
      yield* p.hold([x < goal.x ? 'right' : x > goal.x ? 'left' : null, y < goal.y ? 'down' : y > goal.y ? 'up' : null]
        .filter(Boolean).join('+'), 1);
    }
    yield* p.wait(30);
    if (p.u16(menu + 1324) !== 7) return false; // WorldMapMenu.selection
    yield* p.hold('a', 2);
    if (!(yield* p.until(() => p.scene === 6079 && p.position && p.position.x > 0, 900))) return false;
    const actor = () => { const m = p.u32(0x02000480); return m ? p.u32(m + 0x1c) : 0; };
    const a = actor();
    if (!a || p.u16(a) >> 8 !== 29) return false;
    const fields = () => {
      const b = actor(), byte = o => p.u16(b + o) & 0xff;
      return { observer: OBSERVER, scene: p.scene, state: byte(4), nextState: byte(5), done: byte(7),
        enterCommand: byte(8), enter: byte(9), flags: p.u16(b + 0xe) };
    };
    function* sample() {
      const f = fields();
      const tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.hold(0, 1);
      p.review('observer', f);
      return f;
    }
    p.caption('Paradise: the character waits in command state 97');
    const first = yield* sample();
    if (first.state !== 97 || !(first.flags & 0x1000)) return false;
    yield* sample();
    yield* p.wait(60);
    yield* sample();
    return true;
  },
};
