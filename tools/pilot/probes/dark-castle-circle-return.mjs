// Probe (play21): WarpCircle_Disappear. A kind-3 circle (procedure 961 [call id], `-f local1
// -s 1`) is built only when Django arrives at its point with r708[0x6e.0] set, which the warp
// circles' particle scripts 963/964 set before they run the destination script. Its
// FinishPlayerInteraction then picks Disappear (removeAfterUse). 5082 (the Dark Castle armor
// hub) has one at point 96 (proc_920 0xbb8d 4 96 0x675a 3); the four armor dungeons' last
// rooms (5152, 5205, 5259, 5344) have kind-2 circles back to it once r708[0x14e.1-4] are set
// (all four are set by story 155). Route: bank 0054 (5111, story 156; the Earth Armor, CD22 -> 5082), the kind-6 circle at
// point 95 (3200,3200) -> 5279, CD25 -> 5344, its kind-2 circle (2176,2176) -> 5082 point 96.
// node tools/pilot/probes/probe.mjs tools/pilot/probes/dark-castle-circle-return.mjs
import { armors, breakArmor } from '../tactics/armor-break.mjs';

export default {
  id: 'probe-dark-castle-circle-return',
  save: `build/saves/${process.env.BANK ?? '0054'}.sav`,
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    p.beginSegment();
    const g = p.lib.session.g;
    let seen = '';
    const show = tag => {
      // Every warp circle task (WarpCircle_Tick), not only gWarpCircle (the last one built).
      const all = p.tasks().filter(t => t.update === 'WarpCircle_Tick' && !t.dead)
        .map(t => g.name(p.u32(Number(t.task) + 0x384)).replace('WarpCircle_', '')).join(',');
      const s = `${p.scene} ${p.story} ${all || '-'}`;
      if (s !== seen || tag) { console.log('t', p.tick, tag ?? '', s, JSON.stringify(p.position), p.observe().dialogue.open ? 'dlg' : ''); seen = s; }
    };
    p.onSample = () => show();
    const settle = function* (n = 900) {
      for (let i = 0; i < n && (!p.position || p.observe().dialogue.open); i++) {
        if (p.observe().dialogue.open) yield* p.tap('a', 4); else yield* p.wait(1);
      }
      yield* p.wait(20);
    };
    const circle = function* (x, z, to) {
      yield* p.navigate([x, z + 100], { frames: 1200, eventWait: 40 });
      yield* p.walkTo(x, z + 60, { frames: 120, tolerance: 12 });
      show('circle');
      for (let k = 0; k < 5 && p.scene !== to; k++) {
        yield* p.hold('up', 2);
        yield* p.tap('a', 30);
        for (let i = 0; i < 400 && p.scene !== to; i++) yield* p.wait(1);
      }
      yield* settle();
      show('arrived');
      return p.scene === to;
    };
    yield* settle();
    show('start');
    // Bank 0053 continues with Django at the origin (no field control); bank 0054 starts in
    // 5111 with the Earth Armor, whose defeat opens CD22 to 5082 (dark-castle-destruction-demo).
    if (p.scene === 5111) {
      const id = armors(p)[0]?.id;
      if (id) {
        const armor = () => armors(p).find(a => a.id === id);
        const fight = yield* breakArmor(p, armor, { watch: 300 });
        show(`fight ${JSON.stringify(fight)}`);
        if (!fight.defeated) return false;
        yield* settle();
      }
      for (let n = 0; n < 3 && p.scene !== 5082; n++) yield* p.navigate('CD22', { frames: 1500, eventWait: 40 });
      yield* settle();
      show('hub');
    }
    if (!(yield* circle(3200, 3200, 5279))) return false;
    for (let n = 0; n < 3 && p.scene !== 5344; n++) yield* p.navigate('CD25', { frames: 1500, eventWait: 40 });
    yield* settle();
    show('room');
    if (!(yield* circle(2176, 2176, 5082))) return false;
    for (let i = 0; i < 900; i++) yield* p.wait(1);
    show('end');
    return true;
  },
};
