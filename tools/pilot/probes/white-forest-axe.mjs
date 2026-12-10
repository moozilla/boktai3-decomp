// Probe (play22): the Axe mini-boss (registry key 2D30, the "living sword" `proc_1625 0xccfe`),
// made only in White Forest scene 3998 while r708[0x148.5] = 0 (listing 4000 sets it when it is
// beaten). 25 functions of targets.py's Axe group. Route from bank 0030 (4006, story 101):
// CD22 3960, CD23 3967, CD23 3972, CD24 3992, CD23 3998 (entrance 97 while 0x148.5 != 1 and
// procedure 1200 < 0). Bank 0030 has 0x148.5 = 1 already (the Axe was beaten before story 101);
// bank 0029 (3865, story 95) has it 0: CD23 3874, CD24 3931, CD24 3938, CD23 3960, then as above. Logs rooms, the flag and the enemies, then fights with clearRoom.
// node tools/pilot/probes/probe.mjs tools/pilot/probes/white-forest-axe.mjs
// Env: BANK (default 0029), FIGHT=0 to stop on arrival.
import { guardedNavigate, clearRoom, foes } from '../story.mjs';

export default {
  id: 'probe-white-forest-axe',
  save: `build/saves/${process.env.BANK ?? '0029'}.sav`,
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    p.beginSegment();
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const flag = () => { const r = p.u32(0x02000708); return r ? (u8(r + 0x148) >> 5) & 1 : -1; };
    const show = tag => console.log('t', p.tick, tag, p.scene, p.story, 'flag', flag(), 'life', p.life,
      JSON.stringify(p.position), foes(p).map(e => `${e.kind}:${e.life}`).join(','));
    yield* p.wait(60);
    show('start');
    const head = p.scene === 3865 ? [['CD23', 3874], ['CD24', 3931], ['CD24', 3938], ['CD23', 3960]] : [['CD22', 3960]];
    for (const [door, to] of [...head, ['CD23', 3967], ['CD23', 3972], ['CD24', 3992], ['CD23', 3998]]) {
      const from = p.scene;
      for (let n = 0; n < 4 && p.scene === from; n++) {
        const r = yield* guardedNavigate(p, door, { frames: 2400, eventWait: 40 });
        if (p.scene === from && foes(p).length) yield* clearRoom(p, { frames: 2400 });
        show(`nav ${door} ${r.reason ?? ''}`);
      }
      for (let i = 0; i < 600 && (!p.position || p.observe().dialogue.open); i++) {
        if (p.observe().dialogue.open) yield* p.tap('a', 4); else yield* p.wait(1);
      }
      yield* p.wait(30);
      show('room');
      if (p.scene !== to) return false;
    }
    if (process.env.FIGHT === '0') return true;
    const c = yield* clearRoom(p, { frames: 6000 });
    show(`fight ${JSON.stringify(c)}`);
    yield* p.wait(120);
    show('end');
    return true;
  },
};
