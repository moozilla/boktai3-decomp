// Probe (play25): let an Ivy of 3377 grab Django (bank 0019, ancient-tree-ivy's route) and log every
// change of each Ivy's control callback, state word, capture flags (+0x62c) and Django's life.
// node tools/pilot/probes/probe.mjs tools/pilot/probes/ivy-grab.mjs
// Env: MASH=N (tap the D-pad N times once held; 0 = wait the hold out), STAND=frames (default 600),
// AFTER=clear (clearIvy afterwards).
import { clearIvy, ivies, nearestIvy, takeControl } from '../tactics/ivy.mjs';
import { clearRoom, foes, guardedNavigate, untilControl } from '../story.mjs';

export default {
  id: 'probe-ivy-grab',
  save: `build/saves/${process.env.BANK ?? '0019'}.sav`,
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    if (process.env.DOORS) {
      // BANK=0024 DOORS="CD23 CD23 CD24 CD23 CD23 CD42 CD23" (to 3665): doors by guardedNavigate.
      yield* untilControl(p, { limit: 600 });
      p.beginSegment();
      for (const name of process.env.DOORS.split(/\s+/)) {
        const from = p.scene;
        for (let n = 0; n < 4 && p.scene === from; n++) {
          yield* guardedNavigate(p, name, { frames: 2400, eventWait: 40 });
          if (p.scene === from && foes(p).length) yield* clearRoom(p, { frames: 2400 });
        }
        yield* untilControl(p, { limit: 600 });
        yield* p.wait(10);
        console.log('door', p.tick, name, p.scene, p.life);
        if (p.scene === from) return false;
      }
      if (!ivies(p).length) return false;
    } else {
      if (!(yield* takeControl(p, q => q.scene === 3363))) return false;
      p.beginSegment();
      yield* p.walkTo(1664, 1400, { frames: 400 });
      if (!(yield* takeControl(p, q => q.scene === 3373))) return false;
      const route = yield* p.navigate('CD23', { frames: 1500, eventWait: 40 });
      if (!route.reached || !(yield* takeControl(p, q => q.scene === 3377 && ivies(q).length === 3))) return false;
    }
    const events = [];
    const log = () => {
      while (events.length && events[events.length - 1].tick >= p.tick) events.pop();
      for (const e of ivies(p)) {
        const st = `${e.tell} m${e.mode}/${e.phase}/${e.behavior} c${e.control} cap ${p.u16(e.id + 0x62c) & 0xff} hp ${e.life} L${p.life} k${p.u16(0x0 + p.u32(0x02000580) + 0x4f4) & 0xff} iv${p.u16(e.id + 0x63c).toString(16)}/${p.u16(e.id + 0x63e).toString(16)}`;
        const last = events.findLast(v => v.id === e.id);
        if (!last || last.st !== st) events.push({ tick: p.tick, id: e.id, st, text: `ivy ${p.tick} ${e.id.toString(16)} (${e.x >> 8},${e.z >> 8}) ${st} life ${p.life} at (${p.position.x >> 8},${p.position.z >> 8})` });
      }
    };
    p.onSample = () => log();
    p.beginFight('Ivy grab');
    const ivy = nearestIvy(p);
    console.log('target', ivy.id.toString(16), ivy.x, ivy.z, 'me', p.position.x, p.position.z);
    // Walk to the cell next to it (same height), then stand.
    yield* p.navigate([ivy.x + 256, ivy.z], { frames: 600, tolerance: 64 });
    const held = () => ivies(p).some(e => /UpdateHold/.test(e.tell ?? ''));
    const stand = Number(process.env.STAND ?? 600), mash = Number(process.env.MASH ?? 0);
    for (let i = 0; i < stand; i += 2) {
      if (held() && mash) {
        const tap = Number(process.env.TAP ?? 2), gap = Number(process.env.GAP ?? 2);
        const dirs = process.env.ROT ? ['up', 'right', 'down', 'left'] : ['right', 'left'];
        for (let k = 0; k < mash && held(); k++) { yield* p.tap(dirs[k % dirs.length], tap); if (gap) yield* p.wait(gap); }
        break;
      }
      yield* p.wait(2);
    }
    yield* p.wait(300);
    p.endFight(true);
    if (process.env.AFTER === 'clear') console.log('clear', yield* clearIvy(p));
    p.onSample = null;
    for (const v of events) console.log(v.text);
    console.log('life', p.life);
    return true;
  },
};
