import { waitForField } from '../tactics/white-forest-merchant.mjs';
import { armors, breakArmor } from '../tactics/armor-break.mjs';

// Bank 0060 (story 165, scene 5524, entrance 97: the Armor wakes in the hall) on the unchanged
// battery. Story 165 -> 166 -> Trinity's scene in 5056, where the warp circle 0x1acf lowers
// its lift (WarpCircle_LowerLift, ExtendSegments, WaitForParticles, EmitFallingParticles,
// RetractToIdle).
// * 5524's doors stay barred until the Armor (procedure 1632 [call id], at (1664,1920)) is
//   defeated: the sword lookahead of dark-castle-destruction-demo.
// * Story 166 has no literal setter: 5514 (5524 CD23) places, while story < 166, a DungeonProp
//   `-t 14 -l 3` at (2048,256,1792) with pending script 4974 (procedure 5513 -> 4973). Three
//   sword hits break it; 4974's demo calls the callback 5514 registered (proc_956 0x158c:
//   procedure 5516, a warp to 5070 entrance 62). 5070's entrance 62 runs 5078, the floor-24
//   panel demo, procedure 5079 with arg6 166: its last state runs proc_875 arg6 (story = 166)
//   and returns Django to 5514 entrance 47.
// * 5514 CD22 -> 5524 CD22 -> 5378 CD22 -> 5070 (the elevator hall, floor 18: gGameVariables
//   +0x17B). The floor-24 button (procedure 5065, InteractionPrompt orientation 0, enabled from
//   story 166) is at (1792, 1536 + 0x80): A within 164 of it, east of it, facing west. The
//   elevator demo (procedure 5066) rides to floor 24.
// * 5070 CD23 on floor 24 with story < 167 leads to 5056 entrance 58 (procedure 5071): its
//   cutscene 93 (Trinity: "Huh? Where am I?") sends the circle a kind-6 scene message, which
//   WarpCircle_ConsumeTriggers maps to LowerLift: the lift drops by 2 a frame to 0, the
//   segments extend to 7, after 16 frames eight falling particles start one every four
//   frames, and at frame 64 the segments retract to idle.
// Probe: tools/pilot/probes/dark-castle-elevator.mjs.
// Reviewed: observer warp-circle-v1 at the segment start, back in 5514 at story 166, on floor
// 24, on arrival in 5056, in each lift state of the circle, back at idle and at the close.
const OBSERVER = 'warp-circle-v1';
const CIRCLE = 0x02000118;

export default {
  id: 'dark-castle-trinity-lift',
  title: 'Dark Castle - break the seal for floor 24, ride the elevator up, Trinity\'s warp circle lowers its lift',
  save: 'build/saves/0060.sav',
  rawBattery: true,
  *play(p) {
    const g = p.lib.session.g;
    const s16 = v => (v << 16) >> 16;
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const log = (...a) => process.env.PILOT_LOG && console.log(...a);
    const floor = () => { const r = p.u32(0x02000708); return r ? u8(r + 0x17b) : 0; };
    const fields = () => {
      const c = p.u32(CIRCLE), P = p.u32(0x02000580);
      const f = { observer: OBSERVER, scene: p.scene, story: p.story, floor: floor(),
        circleUpdate: c ? p.u32(c + 0x384) >>> 0 : 0, lift: c ? u8(c + 0x368) : 0,
        height: c ? p.u16(c + 0x1c0) : 0, circleFrame: c ? p.u16(c + 0x382) : 0,
        spriteFlags: c ? p.u32(c + 0x50) >>> 0 : 0, renderMode: c ? u8(c + 0x57) : 0,
        spriteY: c ? s16(p.u16(c + 0x6e)) : 0, shadowFlags: c ? p.u32(c + 0xa0) >>> 0 : 0 };
      for (const n of [0, 7]) {
        const q = c + 0x1c8 + 52 * n;
        Object.assign(f, { [`particle${n}Enabled`]: c ? u8(q + 0x28) : 0, [`particle${n}Life`]: c ? u8(q + 0x29) : 0,
          [`particle${n}Y`]: c ? s16(p.u16(q + 0x1a)) : 0 });
      }
      Object.assign(f, { playerX: P ? s16(p.u16(P + 0x30)) : 0, playerZ: P ? s16(p.u16(P + 0x34)) : 0 });
      return f;
    };
    const state = () => { const c = p.u32(CIRCLE); return c ? g.name(p.u32(c + 0x384)) : null; };
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      log('sample', p.tick, state(), JSON.stringify(f));
      return f;
    }
    function* cross(door, scene) {
      for (let n = 0; n < 3 && p.scene !== scene; n++) yield* p.navigate(door, { frames: 1500, eventWait: 40 });
      yield* p.until(() => p.scene === scene, 300);
      yield* waitForField(p, 60);
      return p.scene === scene;
    }
    yield* p.continueSave();
    if (!(yield* waitForField(p, 80)) || p.scene !== 5524 || p.story !== 165) return false;
    p.beginSegment();
    yield* sample();
    const id = armors(p)[0]?.id;
    if (!id) return false;
    const armor = () => armors(p).find(a => a.id === id);
    p.caption('The hall Armor: swing only when the swing lands and nothing lands back');
    const fight = yield* breakArmor(p, armor, { watch: 300 });
    if (!fight.defeated) return false;
    yield* waitForField(p, 120);
    p.caption('The doors open: CD23 to the seal room');
    if (!(yield* cross('CD23', 5514))) return false;
    p.caption('Three hits break the seal');
    yield* p.lib.hitAt(8, 7, { hits: 12, done: () => p.scene !== 5514 || !p.position });
    p.caption('The panel for floor 24 lights up');
    for (let i = 0; i < 3000 && !(p.scene === 5514 && p.story === 166 && p.position && !p.observe().dialogue.open); i++) {
      if (p.observe().dialogue.open) yield* p.hold('a', 2); else yield* p.wait(1);
    }
    if (!(yield* waitForField(p, 60)) || p.scene !== 5514 || p.story !== 166) return false;
    yield* sample();
    p.caption('Back to the elevator hall');
    for (const [door, scene] of [['CD22', 5524], ['CD22', 5378], ['CD22', 5070]])
      if (!(yield* cross(door, scene))) return false;
    p.caption('The floor 24 button');
    yield* p.navigate([1900, 1664], { frames: 900, eventWait: 40 });
    yield* p.walkTo(1900, 1664, { frames: 120, tolerance: 8 });
    yield* p.hold('left', 2);
    yield* p.tap('a', 20);
    for (let i = 0; i < 1200 && floor() !== 24; i++) yield* p.wait(1);
    if (floor() !== 24) return false;
    yield* waitForField(p, 300);
    yield* p.wait(60);
    yield* sample();
    p.caption('Through the top floor door');
    yield* p.navigate('CD23', { frames: 1500, eventWait: 40 });
    if (!(yield* p.until(() => p.scene === 5056, 300))) return false;
    yield* p.until(() => state() === 'WarpCircle_TickIdle', 120);
    yield* p.wait(20);
    yield* sample();
    p.caption('Trinity: the warp circle lowers its lift');
    // One sample a few frames into each lift state (dialogue advanced with A meanwhile).
    for (const [name, after] of [['WarpCircle_LowerLift', 4], ['WarpCircle_ExtendSegments', 4],
      ['WarpCircle_WaitForParticles', 6], ['WarpCircle_EmitFallingParticles', 30], ['WarpCircle_RetractToIdle', 3],
      ['WarpCircle_TickIdle', 10]]) {
      for (let i = 0; i < 2400 && state() !== name; i++) {
        if (p.observe().dialogue.open) yield* p.hold('a', 2); else yield* p.wait(1);
      }
      if (state() !== name) { log('missed', name, state()); return false; }
      yield* p.wait(after);
      yield* sample();
    }
    yield* p.wait(30);
    yield* sample();
    return p.scene === 5056;
  },
};
