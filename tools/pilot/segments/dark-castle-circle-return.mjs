import { waitForField } from '../tactics/white-forest-merchant.mjs';
import { armors, breakArmor } from '../tactics/armor-break.mjs';

// Bank 0054 (story 156, scene 5111, entrance 97: the Earth Armor stands in the hall) on the
// unchanged battery. Defeat the Armor (its defeat opens the hall's doors, as in
// dark-castle-destruction-demo), CD22 to the armor hub 5082, its kind-6 warp circle (point
// 95, (3200,3200)) to 5279, CD25 to 5344, and 5344's kind-2 circle (point 92, built once
// r708[0x14e.4] is set; all four dungeon flags are set by story 155) back to 5082 point 96.
// * A warp circle's particle script (procedure 963/964 [call ids]) sets r708[0x6e.0] before it
//   runs the destination script, so procedure 961 builds 5082's kind-3 circle at point 96
//   (`proc_920 0xbb8d 4 96 0x675a 3`: `-f 1 -s 1`, active with removeAfterUse). Django arrives
//   inside it (WaitForPlayerRelease, EmitRisingParticles, WaitForRetraction,
//   FinishPlayerInteraction), and FinishPlayerInteraction hands it to WarpCircle_Disappear: it
//   shrinks and spins for 63 frames and kills its task at frame 64.
// * gWarpCircle is the last circle built (here one of the hub's idle circles); WarpCircle_Destroy
//   clears it, so it reads 0 once the arrival circle is gone.
// Probe: tools/pilot/probes/dark-castle-circle-return.mjs.
// Reviewed: observer warp-circle-return-v1 at the segment start, in the hub, in 5279, in 5344,
// as 5344's circle takes Django, on arrival in the hub circle, after its release, during
// Disappear, after it and at the close.
const OBSERVER = 'warp-circle-return-v1';
const CIRCLE = 0x02000118;
const TASK_LISTS = 0x03005280;
const DESTROY = 0x080531bc;

export default {
  id: 'dark-castle-circle-return',
  title: 'Dark Castle - back to the armor hub through a dungeon warp circle; the arrival circle disappears',
  save: 'build/saves/0054.sav',
  rawBattery: true,
  *play(p) {
    const g = p.lib.session.g;
    const s16 = v => (v << 16) >> 16;
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const log = (...a) => process.env.PILOT_LOG && console.log(...a);
    // The live warp circle tasks, as the observer's taskCount finds them.
    const circleTasks = () => {
      const out = [];
      for (let t = p.u32(TASK_LISTS + 9 * 8), n = 0; t && n < 1024; t = p.u32(t + 4), n++)
        if (!(p.u16(t + 0x12) & 1) && ((p.u32(t + 0xc) & ~1) >>> 0) === DESTROY) out.push(t);
      return out;
    };
    const states = () => circleTasks().map(t => g.name(p.u32(t + 0x384)));
    const fields = () => {
      const c = p.u32(CIRCLE), P = p.u32(0x02000580);
      return { observer: OBSERVER, scene: p.scene, story: p.story, circles: circleTasks().length,
        circleUpdate: c ? p.u32(c + 0x384) >>> 0 : 0, lift: c ? u8(c + 0x368) : 0,
        circleFrame: c ? p.u16(c + 0x382) : 0, spriteFlags: c ? p.u32(c + 0x50) >>> 0 : 0,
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
    // Stand south of a circle and press A facing it (WarpCircle_TickIdle: nearby and A).
    function* useCircle(x, z, scene) {
      yield* p.navigate([x, z + 100], { frames: 1200, eventWait: 40 });
      yield* p.walkTo(x, z + 60, { frames: 120, tolerance: 12 });
      yield* p.hold('up', 2);
      yield* p.tap('a', 30);
      return yield* p.until(() => p.scene === scene, 400);
    }
    yield* p.continueSave();
    if (!(yield* waitForField(p, 80)) || p.scene !== 5111 || p.story !== 156) return false;
    p.beginSegment();
    yield* sample();
    const id = armors(p)[0]?.id;
    if (!id) return false;
    const armor = () => armors(p).find(a => a.id === id);
    p.caption('Earth Armor: swing only when the swing lands and nothing lands back');
    const fight = yield* breakArmor(p, armor, { watch: 300 });
    if (!fight.defeated) return false;
    yield* waitForField(p, 120);
    p.caption('The doors open: CD22 to the armor hub');
    for (let n = 0; n < 3 && p.scene !== 5082; n++) yield* p.navigate('CD22', { frames: 1500, eventWait: 40 });
    if (!(yield* waitForField(p, 60)) || p.scene !== 5082) return false;
    yield* sample();
    p.caption('The south-east warp circle');
    if (!(yield* useCircle(3200, 3200, 5279))) return false;
    yield* untilState('WarpCircle_TickIdle', 300);
    yield* waitForField(p, 60);
    yield* sample();
    p.caption('West to the last room');
    for (let n = 0; n < 3 && p.scene !== 5344; n++) yield* p.navigate('CD25', { frames: 1500, eventWait: 40 });
    if (!(yield* waitForField(p, 60)) || p.scene !== 5344) return false;
    yield* sample();
    p.caption('Its warp circle back to the hub');
    yield* p.navigate([2176, 2276], { frames: 1200, eventWait: 40 });
    yield* p.walkTo(2176, 2236, { frames: 120, tolerance: 12 });
    yield* p.hold('up', 2);
    yield* p.tap('a', 2);
    if (!(yield* untilState('WarpCircle_EmitScriptParticles', 200))) return false;
    yield* sample();
    if (!(yield* p.until(() => p.scene === 5082, 400))) return false;
    p.caption('The arrival circle lets Django go and disappears');
    if (!(yield* untilState('WarpCircle_WaitForPlayerRelease', 60))) return false;
    yield* p.wait(10);
    yield* sample();
    if (!(yield* untilState('WarpCircle_FinishPlayerInteraction', 300))) return false;
    yield* p.wait(2);
    yield* sample();
    if (!(yield* untilState('WarpCircle_Disappear', 60))) return false;
    yield* p.wait(30);
    yield* sample();
    for (let i = 0; i < 120 && states().includes('WarpCircle_Disappear'); i++) yield* p.wait(1);
    yield* p.wait(10);
    const after = yield* sample();
    if (after.circles !== 4) return false;
    yield* p.wait(60);
    yield* sample();
    return p.scene === 5082 && p.story === 156;
  },
};
