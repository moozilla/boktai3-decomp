// Probe (play22): WarpCircle_RequestRetraction (script command 0xB49, listing 5961 = call 5962).
// At story >= 174, scene 5952's door procedure (listing 5952) builds `proc_961 0x188a 0xbb89 92 9
// 0x174a`: a kind-9 warp circle whose particle script runs call 0x174a (5962) when Django steps
// in: RequestRetraction on gWarpCircle (that circle: RetractToIdle), a kind-10 circle at point
// 93, and a MoveSequence whose exit script 0x174b warps to Paradise (6079).
// Route: bank 0067 (World Map, story 175) -> the Dark Castle entry (entries[6] = 0xa11, listing
// 2576: 5056 entrance 1) -> CD22 5070 (elevator to floor 24 if needed) -> CD23 5854 -> 5979 ->
// 5875 -> 5983 -> 5898 -> 5987 -> 5921 -> 5940 -> 5994 -> 5931 -> 5944 -> 5948 -> 5952.
// node tools/pilot/probes/probe.mjs tools/pilot/probes/dark-castle-paradise-circle.mjs
// Env: STOP=SCENE stops on arrival there; FRAMES after the circle (default 900).
import { guardedNavigate, clearRoom, foes } from '../story.mjs';

// The castle rooms 5979, 5983 and 5987 are split by a wall row: the south door half reaches the
// north half (CD25) only through a side room (5917, 5871, 5894) and back by its other door; 5921's
// north half (entrance 7) reaches its south half (CD26) through 5926 (CD23 there, CD22 back);
// 5994 likewise through 5934, and 5931 through 5846. A step lists the doors to try in order.
export const ROUTE = [[['CD22'], 5070], [['CD23'], 5854], [['CD23'], 5979],
  [['CD23'], 5917], [['CD23'], 5979], [['CD25'], 5875], [['CD23'], 5983],
  [['CD23'], 5871], [['CD23'], 5983], [['CD25'], 5898], [['CD23'], 5987],
  [['CD23'], 5894], [['CD23'], 5987], [['CD25'], 5921], [['CD23'], 5926], [['CD22'], 5921], [['CD26'], 5940],
  [['CD23'], 5994], [['CD23'], 5934], [['CD22'], 5994],
  [['CD26'], 5931], [['CD23'], 5846], [['CD23'], 5931], [['CD25'], 5944], [['CD23'], 5948], [['CD23'], 5952]];

export function* toDarkCastle(p) {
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
  id: 'probe-dark-castle-paradise-circle',
  save: `build/saves/${process.env.BANK ?? '0067'}.sav`,
  rawBattery: true,
  *play(p) {
    const g = p.lib.session.g;
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const floor = () => { const r = p.u32(0x02000708); return r ? u8(r + 0x17b) : -1; };
    const circles = () => p.tasks().filter(t => t.update === 'WarpCircle_Tick' && !t.dead)
      .map(t => g.name(p.u32(Number(t.task) + 0x384)).replace('WarpCircle_', '')).join(',');
    let seen = '';
    const show = tag => {
      const s = `${p.scene} ${p.story} f${floor()} ${circles() || '-'}`;
      if (s !== seen || tag) { console.log('t', p.tick, p.frame, tag ?? '', s, JSON.stringify(p.position), 'life', p.life); seen = s; }
    };
    const settle = function* (n = 900) {
      for (let i = 0; i < n && (!p.position || p.observe().dialogue.open); i++) {
        if (p.observe().dialogue.open) yield* p.tap('a', 4); else yield* p.wait(1);
      }
      yield* p.wait(20);
    };
    if (!(yield* toDarkCastle(p))) { show('no map'); return false; }
    p.beginSegment();
    p.onSample = () => show();
    yield* settle();
    show('castle');
    for (let step = 0; step < ROUTE.length; step++) {
      const [doors, to] = ROUTE[step];
      if (p.scene === 5070 && to === 5854 && floor() !== 24) {
        yield* p.navigate([1900, 1664], { frames: 900, eventWait: 40 });
        yield* p.walkTo(1900, 1664, { frames: 120, tolerance: 8 });
        yield* p.hold('left', 2);
        yield* p.tap('a', 20);
        for (let i = 0; i < 1200 && floor() !== 24; i += 4) { if (p.observe().dialogue.open) yield* p.tap('a', 4); else yield* p.wait(4); }
        yield* settle();
        yield* p.wait(300);
        show('ride');
      }
      const from = p.scene;
      for (let n = 0; n < 4 && p.scene === from; n++) {
        const door = doors[Math.min(n, doors.length - 1)];
        const r = yield* guardedNavigate(p, door, { frames: 2400, eventWait: 40 });
        show(`nav ${door} ${r.reason ?? ''} foes ${foes(p).length}`);
        if (p.scene !== to && foes(p).length) {
          const c = yield* clearRoom(p, { frames: 2400 });
          show(`clear ${JSON.stringify(c)}`);
        }
      }
      yield* settle();
      show('room');
      if (p.scene !== to) return false;
      if (String(to) === process.env.STOP) return true;
    }
    // The circle (point 92): log where it is.
    const w = g.$.gWarpCircle?.world;
    console.log('circle', w && JSON.stringify({ x: w.x, y: w.y, z: w.z }));
    // Step in: stand south of it and press A facing it (WarpCircle_TickIdle: nearby and A).
    yield* p.navigate([2176, 2276], { frames: 1200, eventWait: 40 });
    yield* p.walkTo(2176, 2236, { frames: 120, tolerance: 12 });
    show('at circle');
    yield* p.hold('up', 2);
    yield* p.tap('a', 2);
    for (let i = 0; i < Number(process.env.FRAMES ?? 900); i++) {
      if (p.observe().dialogue.open) yield* p.tap('a', 4); else yield* p.wait(1);
    }
    show('end');
    return true;
  },
};
