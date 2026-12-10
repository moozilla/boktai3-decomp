// Probe (play27): cutscene 107 (proc_5015, Trinity and Ratatosk in 5934). Bank 0061 starts in 5994
// at story 167; 5994's CD23 leads to 5934 entrance 57 while progress < 168, whose entrance script
// (5936 -> 5041 -> 5015) starts the cutscene. The cutscene sends Ratatosk (cast proc_1687) the
// commands 38, 40, 44, 45, 46, 47, 48 and 49 (cutscenes.py 107), which no recipe plays.
// node tools/pilot/probes/probe.mjs tools/pilot/probes/ratatosk-cutscene.mjs
// Env: BANK (default 0061), LIMIT (frames after the door, default 12000), A (frames between A
// taps while a message window is open, default 12).
import { guardedNavigate } from '../story.mjs';

export default {
  id: 'probe-ratatosk-cutscene',
  save: `build/saves/${process.env.BANK ?? '0061'}.sav`,
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    p.beginSegment();
    yield* p.wait(30);
    console.log('t', p.tick, 'start', p.scene, 'story', p.story, 'life', p.life, JSON.stringify(p.position));
    const r = yield* guardedNavigate(p, 'CD23', { frames: 2400, eventWait: 40 });
    console.log('t', p.tick, 'door', p.scene, JSON.stringify(r?.reason ?? r));
    const name = v => (v ? p.lib.session.g.name(v >>> 0) : '-');
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const boss = () => p.u32(0x020000c8);
    const state = () => {
      const b = boss();
      if (!b || b < 0x02000000) return 'none';
      const pool = p.u32(0x020001e8);
      const shots = pool ? `pool ${pool.toString(16)} used ${p.u32(pool + 0x18).toString(16)} a0 ${p.u32(pool + 0x20) > 0 ? 1 : 0}` : 'pool 0';
      return `${shots} rat ${b.toString(16)} mode ${u8(b + 0xac)} idx ${u8(b + 0xad)} phase ${u8(b + 0xae)} anim ${u8(b + 0xaa)} st ${u8(b + 0xab)} fin ${u8(b + 0xaf)} rph ${u8(b + 0xa2)}`;
    };
    let last = '';
    const limit = Number(process.env.LIMIT ?? 12000), gap = Number(process.env.A ?? 12);
    const end = p.frame + limit;
    while (p.frame < end) {
      const s = state();
      if (s !== last) { console.log('t', p.tick, p.scene, 'story', p.story, 'life', p.life, s); last = s; }
      if (p.observe().dialogue.open) yield* p.tap('a', gap);
      else yield* p.wait(2);
      if (p.story >= 168 && p.position && !p.observe().dialogue.open && process.env.STOP_AT_STORY) break;
    }
    console.log('t', p.tick, 'end', p.scene, 'story', p.story, 'life', p.life, JSON.stringify(p.position));
    return true;
  },
};
