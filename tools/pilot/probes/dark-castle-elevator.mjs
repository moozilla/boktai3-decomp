// Probe (play20, fixed in play21): bank 0060 (Dark Castle after the Cloud Armor, 5524, story 165)
// to Trinity's scene 93 in 5056 (WarpCircle_LowerLift and on).
// * Story 166 (play21): scene 5514 (5524 CD23) holds, while story < 166, a breakable seal
//   (procedure 4973 [call id]: DungeonProp `-t 14 -l 3` at (2048,256,1792), pendingScript 4974,
//   three hits). Breaking it runs 4974's demo, which calls the callback 5514's door procedure
//   registered (proc_956 0x158c: call 5516 = proc_940 0x13ce 62 307, a warp to 5070 entrance
//   62). 5070's entrance 62 runs 0x13d6 = 5078: proc_5079 0x9868 1536 1536 0x158a 426 166, the
//   floor-24 panel demo, whose last state runs proc_875 166 (story = 166) and warps back to
//   5514 entrance 47. story.json lists no setter because the value is the argument arg6.
// * Then 5514 CD22 -> 5524 CD22 -> 5378 CD22 -> 5070 (entrance 8, floor 18). Procedure 5063 puts
//   five floor buttons (procedure 5065, InteractionPrompt) at x 1792, z 2560/2304/2048/1792/1536
//   for floors 0/6/12/18/24, enabled from story 1/157/162/164/166; r708[0x17b] (a byte,
//   gGameVariables + 0x17b; the old read combined it with 0x17c) is the elevator's floor. On
//   floor 24 (story < 167) 5070's CD23 leads to 5056 entrance 58: cutscene 93 (Trinity: "Huh?
//   Where am I?", sets story 167) sends warp circle 0x1acf a kind-6 scene message.
// node tools/pilot/probes/probe.mjs tools/pilot/probes/dark-castle-elevator.mjs
// Env: STOP=seal|ride|all (default all), FRAMES after the last door (default 4000).
import { armors, breakArmor } from '../tactics/armor-break.mjs';

export default {
  id: 'probe-dark-castle-elevator',
  save: `build/saves/${process.env.BANK ?? '0060'}.sav`,
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    p.beginSegment();
    const g = p.lib.session.g;
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const floor = () => { const r = p.u32(0x02000708); return r ? u8(r + 0x17b) : -1; };
    let seen = '';
    const show = tag => {
      const c = g.$.gWarpCircle;
      const s = `${p.scene} ${p.story} ${floor()} ${c && c.update ? g.name(c.update) : '-'}`;
      if (s !== seen || tag) { console.log('t', p.tick, tag ?? '', s, JSON.stringify(p.position), p.observe().dialogue.open ? 'dlg' : ''); seen = s; }
    };
    p.onSample = () => show();
    show('start');
    const settle = function* (n = 900) {
      for (let i = 0; i < n && (!p.position || p.observe().dialogue.open); i++) {
        if (p.observe().dialogue.open) yield* p.tap('a', 4); else yield* p.wait(1);
      }
      yield* p.wait(20);
    };
    const go = function* (door, to) {
      for (let n = 0; n < 3 && p.scene !== to; n++) {
        const r = yield* p.navigate(door, { frames: 1500, eventWait: 40 });
        show(`nav ${door} ${r.reason ?? ''} ${r.frames ?? ''}`);
      }
      yield* p.until(() => p.scene === to, 300);
      yield* settle();
      show('room');
      return p.scene === to;
    };
    yield* settle();
    // 5524's doors stay barred until the Armor at (1664,1920) (procedure 1632, woken by the
    // entrance-97 pan) is defeated, as in dark-castle-destruction-demo (story 156).
    const id = armors(p)[0]?.id;
    show(`armor ${id}`);
    if (id) {
      const armor = () => armors(p).find(a => a.id === id);
      const fight = yield* breakArmor(p, armor, { watch: 300 });
      show(`fight ${JSON.stringify(fight)} life ${p.status().player?.life}`);
      if (!fight.defeated) return false;
      yield* settle();
    }
    if (!(yield* go('CD23', 5514))) return false;
    // The seal: three sword hits on the prop in cell (8,7).
    const r = yield* p.lib.hitAt(8, 7, { hits: 12, done: () => p.scene !== 5514 || p.story >= 166 || !p.position });
    show(`seal ${JSON.stringify(r)}`);
    for (let i = 0; i < 3000 && !(p.scene === 5514 && p.story >= 166 && p.position && !p.observe().dialogue.open); i += 4) {
      if (p.observe().dialogue.open) yield* p.tap('a', 4); else yield* p.wait(4);
    }
    yield* settle();
    show('back');
    if (process.env.STOP === 'seal') return p.story === 166;
    for (const [door, to] of [['CD22', 5524], ['CD22', 5378], ['CD22', 5070]])
      if (!(yield* go(door, to))) return false;
    // The floor-24 prompt (InteractionPrompt_ScriptCreate, orientation 0) sits at
    // (1792, 1536 + 0x80): A works within 164 of it with Django east of it, facing west.
    yield* p.navigate([Number(process.env.BX ?? 1900), Number(process.env.BZ ?? 1664)], { frames: 900, eventWait: 40 });
    yield* p.walkTo(Number(process.env.BX ?? 1900), Number(process.env.BZ ?? 1664), { frames: 120, tolerance: 8 });
    show('button');
    p.checkpoint('button');
    for (const key of (process.env.KEYS ?? 'left,up left,down left,up,down').split(',')) {
      p.rewind('button');
      yield* p.hold(key.split(' '), 2);
      yield* p.tap('a', 20);
      for (let i = 0; i < 900 && floor() !== 24; i += 4) { if (p.observe().dialogue.open) yield* p.tap('a', 4); else yield* p.wait(4); }
      show(`a ${key}`);
      if (floor() === 24) break;
    }
    yield* settle();
    yield* p.wait(300);
    show('ride');
    if (process.env.STOP === 'ride') return floor() === 24;
    for (let n = 0; n < 3 && p.scene === 5070; n++) yield* p.navigate('CD23', { frames: 1500, eventWait: 40 });
    for (let i = 0; i < Number(process.env.FRAMES ?? 4000); i += 4) {
      if (p.observe().dialogue.open) yield* p.tap('a', 4); else yield* p.wait(4);
    }
    show('end');
    return true;
  },
};
