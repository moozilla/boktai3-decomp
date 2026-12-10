import { guardedNavigate } from '../story.mjs';
import { openShop, stall, waitForField } from '../tactics/white-forest-merchant.mjs';

// Bank 0013 (story 53, scene 3238) on the unchanged battery with the cartridge clock at 21:00.
// * The Redshroom (item 0x17) is sold only by the traveling merchant in Lifeless Town (ST01):
//   procedure 1792 puts him in the merchant room 3227 in unlit phases (procedure 1783 reads
//   SunClock's light phase; daytime gives GariGari-kun), and procedure 1810 gives his ST01
//   stock `-T 23 -R 9`. No chest, script item or shop catalog places item 23 otherwise (the
//   item shop lists it only after a sale, gGameState->unlockedItems).
// * Route: 3238 CD22 -> 3232 CD22 -> 3199 (around the floor switches that drop rocks: the one
//   in (4,5) is crossed at its north edge) CD22 -> 3192 (two Black Wings and a Mummy: the
//   continuous playthrough's guarded walk) CD24 -> 3219 CD24 -> 3227: buy the Redshroom (50),
//   then 3227 CD22 -> 3219 CD23 -> 3148 (the block in the corridor is pushed west) CD22 ->
//   3141 -> 3124 -> 3112 -> 3107 -> 3095 -> 3091 -> 3035 CD24 -> 3073 CD23 -> 3078.
// * 3078 ("Spike Floors") has two cell gates (procedure 1070, `-t 9`: PassageBarrier,
//   UpdatePassageBarrier, flag 8 tests x) in the walkway column x 768-1023 at cells (3,7) and
//   (3,8): registered floors at height 4 over a pit. PassageBarrier_TestPassage lets Django
//   stand on one only when PassageBarrier_IsSpecialMode (gPlayerPassageState and
//   gPlayerInteractionMode 5, the Redshroom's 15-second scene mode from
//   SceneHud_ApplyTimedSceneMode) and PassageBarrier_TestPlayerEdge(gate, 40): x & 0xFF <= 40,
//   the west edge. Otherwise the floor is unregistered under him and he falls
//   (Player_BeginTerrainInteraction; 30 damage without the Redshroom, probe).
// Django eats the Redshroom at the entrance and walks north along the west edge (x 799, against the wall) over
// both gates to (3,6).
// Probe: tools/pilot/probes/redshroom-merchant.mjs.
// Reviewed: observer cell-gates-v1 at the segment start, after the purchase, on arrival in
// 3078, after eating the Redshroom, on each gate, past them and at the close.
const OBSERVER = 'cell-gates-v1';

export default {
  id: 'lifeless-town-redshroom-cell-gates',
  title: 'Lifeless Town - a Redshroom from the night merchant carries Django over the cell gates',
  save: 'build/saves/0013.sav',
  rawBattery: true,
  time: '2025-11-13T21:00:00Z',
  *play(p) {
    const L = p.lib;
    const g = p.lib.session.g;
    const s16 = v => (v << 16) >> 16;
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    // The gates' tasks (list 8, PassageBarrier_Tick), in list order as the observer finds them.
    const gateTasks = () => p.tasks().filter(t => t.list === 8 && t.update === 'PassageBarrier_Tick' && !t.dead)
      .map(t => Number(t.task));
    const fields = () => {
      const P = p.u32(0x02000580), gs = p.u32(0x02000710), gates = gateTasks();
      const f = { observer: OBSERVER, scene: p.scene, story: p.story };
      for (const off of [0, 4, 8, 12, 16, 20]) f[`bag${off}`] = gs ? p.u32(gs + 0xa0 + off) >>> 0 : 0;
      Object.assign(f, { funds: gs ? s16(p.u16(gs + 0x7b0)) : 0,
        passageState: p.u16(0x02000534), interactionMode: p.u16(0x02000500),
        sceneMode: P ? p.u16(P + 0x534) : 0, active: P ? p.u16(P + 0x538) : 0,
        life: P ? p.u16(P + 0x424) : 0,
        playerX: P ? s16(p.u16(P + 0x30)) : 0, playerY: P ? s16(p.u16(P + 0x32)) : 0,
        playerZ: P ? s16(p.u16(P + 0x34)) : 0,
        gates: gates.length, gateCell: gates.length ? p.u16(gates[0] + 0x1e) : 0,
        gateRegistered: gates.length ? u8(gates[0] + 0x1d) : 0 });
      return f;
    };
    const registered = () => gateTasks().map(a => u8(a + 0x1d));
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      return f;
    }
    function* cross(door, scene) {
      yield* p.navigate(door, { frames: 1500, eventWait: 40, allowPush: true, allowBreak: true });
      yield* waitForField(p, 25);
      return p.scene === scene;
    }
    function* walk(points) {
      for (const [x, z] of points) yield* p.walkTo(x, z, { frames: 300, tolerance: 16 });
    }
    yield* p.continueSave();
    if (p.scene !== 3238 || p.story !== 53) return false;
    p.beginSegment();
    if (!(yield* p.until(() => p.position && !p.observe().dialogue.open, 600))) return false;
    yield* p.wait(30);
    yield* sample();
    p.caption('To the merchant room after dark');
    if (!(yield* cross('CD22', 3232)) || !(yield* cross('CD22', 3199))) return false;
    p.caption('Around the floor switches ("Look out above!")');
    yield* walk([[900, 1408], [1060, 1330], [1100, 1150], [1400, 1150], [1400, 900], [2176, 900]]);
    if (!(yield* cross('CD22', 3192))) return false;
    p.caption('Past the Black Wings and the Mummy');
    yield* guardedNavigate(p, 'CD24', { frames: 2400, eventWait: 40 });
    yield* waitForField(p, 25);
    if (p.scene !== 3219 || !(yield* cross('CD24', 3227))) return false;
    yield* p.wait(30);
    if (stall(p) !== 23) return false;
    p.caption('The traveling merchant: buy a Redshroom');
    if (!(yield* openShop(p)) || p.scene !== 1811) return false;
    yield* p.wait(20);
    const count = L.bags().items.length;
    for (let i = 0; i < 4 && L.bags().items.length === count; i++) {
      yield* p.hold('a', 2);
      yield* p.wait(50);
    }
    if (!L.bags().items.includes(23)) return false;
    yield* L.leaveShop();
    if (!(yield* waitForField(p, 40)) || p.scene !== 3227) return false;
    yield* p.wait(30);
    yield* sample();
    p.caption('Back to the Spike Floors room');
    for (const [door, scene] of [['CD22', 3219], ['CD23', 3148], ['CD22', 3141], ['CD22', 3124],
      ['CD22', 3112], ['CD22', 3107], ['CD22', 3095], ['CD22', 3091], ['CD22', 3035], ['CD24', 3073],
      ['CD23', 3078]])
      if (!(yield* cross(door, scene))) return false;
    yield* p.wait(30);
    const arrived = yield* sample();
    if (arrived.gates !== 2 || registered().join('') !== '11') return false;
    p.caption('Eat the Redshroom');
    if (!(yield* p.useItem(23))) return false;
    yield* p.wait(10);
    const eaten = yield* sample();
    if (eaten.interactionMode !== 5 || !eaten.passageState) return false;
    p.caption('Along the west edge of the walkway, over the gates');
    yield* walk([[790, 2560], [790, 2350]]);
    yield* p.walkTo(790, 2160, { frames: 120, tolerance: 12 });
    const onFirst = yield* sample();
    if (onFirst.playerZ >= 2304 || onFirst.playerZ < 2048 || onFirst.playerY !== 1024) return false;
    yield* p.walkTo(790, 1900, { frames: 120, tolerance: 12 });
    const onSecond = yield* sample();
    if (onSecond.playerZ >= 2048 || onSecond.playerZ < 1792 || onSecond.playerY !== 1024) return false;
    yield* p.walkTo(790, 1700, { frames: 120, tolerance: 12 });
    yield* p.wait(20);
    const past = yield* sample();
    if (past.playerZ >= 1792 || past.playerY !== 1024) return false;
    yield* p.wait(30);
    yield* sample();
    return p.scene === 3078 && p.life === past.life;
  },
};
