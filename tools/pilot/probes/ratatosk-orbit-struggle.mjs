// Probe (play27): Ratatosk's orbit attack (attack phase 5, Ratatosk_UpdatePlayerOrbitAttack) with
// Django caught. Bank 0065 (5965, story 170): the first-volley segment, then no attack. When a
// volley shot hits him (hitTimer +0xe74 > 0), the orbit pulls him to the midpoint in tether mode
// 0x19; turning the D-pad advances his facing-change counter (Player +0x4f4), and once it has
// moved more than angleLimit (+0xee6, 18) the orbit calls Player_EndState25 and sets `ended`
// (+0xe8c); otherwise sequence 2 lands Player_ApplyInterpolatedMovement's 42 damage.
// node tools/pilot/probes/probe.mjs tools/pilot/probes/ratatosk-orbit-struggle.mjs
// Env: FRAMES (after the volley, default 1500), MASH=0 to stand still when caught, WALK=x,z to
// stand at a spot after the volley.
import first from '../segments/ratatosk-first-volley.mjs';

export default {
  id: 'probe-ratatosk-orbit-struggle',
  save: first.save,
  rawBattery: true,
  *play(p) {
    if (!(yield* first.play(p))) { console.log('opening failed'); return false; }
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const s16 = a => (p.u16(a) << 16) >> 16;
    const pl = () => p.u32(0x02000580);
    const b = () => p.u32(0x020000c8);
    const state = () => {
      const r = b(), q = pl();
      return `phase ${u8(r + 0xae)} seq ${p.u32(r + 0x180)} hp ${s16(r + 0x94)} hph ${s16(r + 0xe96)} hit ${s16(r + 0xe74)} ended ${s16(r + 0xe8c)} ` +
        `tether ${u8(q + 0x457)} am ${u8(q + 0x418)} fc ${u8(q + 0x4f4)} prev ${s16(r + 0xe8a)} lim ${s16(r + 0xee6)} life ${p.life}`;
    };
    let last = '';
    const show = () => { const s = state(); if (s !== last) { console.log('t', p.tick, s); last = s; } };
    if (process.env.SURVEY) {
      // SURVEY=1: from each spot of a grid, stand until the orbit catches Django (tether 0x19)
      // or he loses life without being caught; rewind after each.
      p.checkpoint('survey');
      const start = p.life;
      for (const x of [1300, 1550, 1800, 2050, 2300, 2550, 2800, 3050])
        for (const z of [2200, 2500, 2800, 3100]) {
          yield* p.walkTo(x, z, { frames: 200, tolerance: 20 });
          const lost = [];
          let caught = 0, last = p.life;
          for (let n = 0; n < 500 && !caught; n++) {
            yield* p.wait(1);
            if (p.life !== last) { lost.push(`${last - p.life}@${p.tick}/t${u8(pl() + 0x457)}`); last = p.life; }
            if (u8(pl() + 0x457) === 0x19) caught = p.tick;
          }
          console.log('spot', x, z, 'caught', caught, 'lost', start - p.life, lost.join(' '));
          p.rewind('survey');
        }
      return true;
    }
    if (process.env.WALK) {
      const [x, z] = process.env.WALK.split(',').map(Number);
      yield* p.walkTo(x, z, { frames: 200, tolerance: 20 });
    }
    const end = p.frame + Number(process.env.FRAMES ?? 1500);
    const dirs = ['up', 'right', 'down', 'left'];
    let k = 0;
    while (p.frame < end) {
      show();
      const q = pl();
      if (u8(q + 0x457) === 0x19 && process.env.MASH !== '0' && !s16(b() + 0xe8c)) yield* p.tap(dirs[k++ % 4], 1);
      else yield* p.wait(1);
    }
    console.log('t', p.tick, 'end', p.scene, 'life', p.life);
    return true;
  },
};
