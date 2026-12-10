import { guardedNavigate, clearRoom, foes } from '../story.mjs';

// Bank 0067 (World Map, story 175) on the unchanged battery. The map's Dark Castle entry
// (entries[6], listing 2576: 5056 entrance 1), CD22 to the elevator hub 5070, the floor-24 panel,
// CD23 to 5854 and up the castle's last tower to 5952 (20 rooms; 5979, 5983, 5987, 5921, 5994 and
// 5931 are split by a wall row and are crossed through a side room and back), then 5952's warp
// circle to Paradise.
// * At story >= 174 5952's door procedure (listing 5952) builds `proc_961 0x188a 0xbb89 92 9
//   0x174a`, a kind-9 circle at (2176,512,2176). Stepping in (A) runs BeginPlayerInteraction,
//   ExtendForScript, WaitForScriptParticles and EmitScriptParticles, whose frame 64 calls the
//   particle script 0x174a (listing 5961): `command 0xb49` = WarpCircle_RequestRetraction on
//   gWarpCircle (that circle: RetractToIdle), a kind-10 circle at point 93 (built a frame later
//   and put at the head of task list 9), a MoveSequence for Django whose exit script (0x174b)
//   warps to Paradise 6079 at story 175.
// Probe: tools/pilot/probes/dark-castle-paradise-circle.mjs.
// Reviewed: observer warp-circle-paradise-v1 at the segment start (5056), in 5952, at the circle,
// during EmitScriptParticles, on the first poll of RetractToIdle (one circle alive: the first
// circle task is 5952's), after the second circle appears, and in Paradise.
const OBSERVER = 'warp-circle-paradise-v1';
const CIRCLE = 0x02000118;
const TASK_LISTS = 0x03005280;
const DESTROY = 0x080531bc;
const ROUTE = [[['CD22'], 5070], [['CD23'], 5854], [['CD23'], 5979],
  [['CD23'], 5917], [['CD23'], 5979], [['CD25'], 5875], [['CD23'], 5983],
  [['CD23'], 5871], [['CD23'], 5983], [['CD25'], 5898], [['CD23'], 5987],
  [['CD23'], 5894], [['CD23'], 5987], [['CD25'], 5921], [['CD23'], 5926], [['CD22'], 5921], [['CD26'], 5940],
  [['CD23'], 5994], [['CD23'], 5934], [['CD22'], 5994],
  [['CD26'], 5931], [['CD23'], 5846], [['CD23'], 5931], [['CD25'], 5944], [['CD23'], 5948], [['CD23'], 5952]];

function* toDarkCastle(p) {
  try { yield* p.continueSave(1500); } catch { /* on the world map */ }
  if (!(yield* p.until(() => p.tasks().some(t => t.update === 'WorldMap_OnUpdate' && !t.dead), 1800))) return false;
  yield* p.wait(120);
  const menu = Number(p.tasks().find(t => t.update === 'WorldMap_OnUpdate' && !t.dead).task);
  const cursor = p.u32(menu + 1368); // WorldMapMenu.selectionCursor
  const goal = { x: p.u16(cursor + 164 + 16 * 6), y: p.u16(cursor + 166 + 16 * 6) }; // entries[6]
  const pos = () => ({ x: p.u16(cursor + 152) << 16 >> 16, y: p.u16(cursor + 154) << 16 >> 16 });
  for (let n = 0; n < 400 && (pos().x !== goal.x || pos().y !== goal.y); n++) {
    const { x, y } = pos();
    yield* p.hold([x < goal.x ? 'right' : x > goal.x ? 'left' : null, y < goal.y ? 'down' : y > goal.y ? 'up' : null]
      .filter(Boolean).join('+'), 1);
  }
  yield* p.wait(30);
  if (p.u16(menu + 1324) !== 6) return false; // WorldMapMenu.selection
  yield* p.hold('a', 2);
  return yield* p.until(() => p.scene === 5056 && p.position && p.position.x > 0, 900);
}

export default {
  id: 'dark-castle-paradise-circle',
  title: 'Dark Castle - up the last tower to the warp circle to Paradise, which retracts as it sends Django',
  save: 'build/saves/0067.sav',
  rawBattery: true,
  *play(p) {
    const g = p.lib.session.g;
    const s16 = v => (v << 16) >> 16;
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const log = (...a) => process.env.PILOT_LOG && console.log(...a);
    const floor = () => { const r = p.u32(0x02000708); return r ? u8(r + 0x17b) : -1; };
    // The live warp circle tasks, as the observer's `task`/`taskCount` find them.
    const circleTasks = () => {
      const out = [];
      for (let t = p.u32(TASK_LISTS + 9 * 8), n = 0; t && n < 1024; t = p.u32(t + 4), n++)
        if (!(p.u16(t + 0x12) & 1) && ((p.u32(t + 0xc) & ~1) >>> 0) === DESTROY) out.push(t);
      return out;
    };
    const states = () => circleTasks().map(t => g.name(p.u32(t + 0x384)));
    const fields = () => {
      const [t] = circleTasks(), c = p.u32(CIRCLE), P = p.u32(0x02000580);
      return { observer: OBSERVER, scene: p.scene, story: p.story, circles: circleTasks().length,
        firstUpdate: t ? p.u32(t + 0x384) >>> 0 : 0, firstHeight: t ? p.u16(t + 0x1c0) : 0,
        firstFrame: t ? p.u16(t + 0x382) : 0, firstSpriteY: t ? s16(p.u16(t + 0x6e)) : 0,
        circleUpdate: c ? p.u32(c + 0x384) >>> 0 : 0,
        playerX: P ? s16(p.u16(P + 0x30)) : 0, playerY: P ? s16(p.u16(P + 0x32)) : 0,
        playerZ: P ? s16(p.u16(P + 0x34)) : 0 };
    };
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      log('sample', p.tick, states().join(','), JSON.stringify(f));
      return f;
    }
    function* untilState(name, frames = 600) {
      for (let i = 0; i < frames && !states().includes(name); i++) yield* p.wait(1);
      return states().includes(name);
    }
    const settle = function* (n = 900) {
      for (let i = 0; i < n && (!p.position || p.observe().dialogue.open); i++) {
        if (p.observe().dialogue.open) yield* p.tap('a', 4); else yield* p.wait(1);
      }
      yield* p.wait(20);
    };
    p.caption('World map: to the Dark Castle');
    if (!(yield* toDarkCastle(p))) return false;
    p.beginSegment();
    yield* settle();
    if (p.scene !== 5056 || p.story !== 175) return false;
    yield* sample();
    p.caption('Up the castle to 5952');
    for (const [doors, to] of ROUTE) {
      if (p.scene === 5070 && to === 5854 && floor() !== 24) {
        p.caption('The elevator: the floor-24 panel');
        yield* p.navigate([1900, 1664], { frames: 900, eventWait: 40 });
        yield* p.walkTo(1900, 1664, { frames: 120, tolerance: 8 });
        yield* p.hold('left', 2);
        yield* p.tap('a', 20);
        for (let i = 0; i < 1200 && floor() !== 24; i += 4) { if (p.observe().dialogue.open) yield* p.tap('a', 4); else yield* p.wait(4); }
        yield* settle();
        yield* p.wait(300);
        if (floor() !== 24) return false;
        p.caption('Up the castle to 5952');
      }
      const from = p.scene;
      for (let n = 0; n < 4 && p.scene === from; n++) {
        const door = doors[Math.min(n, doors.length - 1)];
        yield* guardedNavigate(p, door, { frames: 2400, eventWait: 40 });
        if (p.scene === from && foes(p).length) yield* clearRoom(p, { frames: 2400 });
      }
      yield* settle();
      log('room', p.tick, p.scene, p.life);
      if (p.scene !== to) return false;
    }
    if (!states().includes('WarpCircle_TickIdle')) return false;
    yield* sample();
    p.caption('The warp circle to Paradise');
    yield* p.navigate([2176, 2276], { frames: 1200, eventWait: 40 });
    yield* p.walkTo(2176, 2236, { frames: 120, tolerance: 12 });
    yield* sample();
    yield* p.hold('up', 2);
    yield* p.tap('a', 2);
    if (!(yield* untilState('WarpCircle_EmitScriptParticles', 200))) return false;
    yield* p.wait(20);
    yield* sample();
    // Frame 64 of EmitScriptParticles runs the particle script: RequestRetraction.
    if (!(yield* untilState('WarpCircle_RetractToIdle', 120))) return false;
    if (circleTasks().length !== 1) return false;
    yield* sample();
    for (let i = 0; i < 60 && circleTasks().length < 2; i++) yield* p.wait(1);
    yield* p.wait(20);
    yield* sample();
    p.caption('Paradise');
    if (!(yield* p.until(() => p.scene === 6079, 900))) return false;
    yield* settle();
    yield* p.wait(60);
    const last = yield* sample();
    return last.scene === 6079 && last.story === 175;
  },
};
