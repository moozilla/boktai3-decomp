// Probe (play27): the cost flags of the deck Nidhoggr's weak points (colliders[0..1], +0x66d8,
// stride 0x54, costFlags +0x43, cost +0x3e) on each hit during nidhoggr-deck-flyby-parts.
// Collision_CalculateDamageResponse sets costFlags 4 when the attack's element bits meet the
// target's statRewardFlags (16 for every Nidhoggr part); only then does a hit call
// Nidhoggr_EmitSparks. Bank 0045.
// node tools/pilot/probes/probe.mjs tools/pilot/probes/nidhoggr-hit-cost.mjs
import seg from '../segments/nidhoggr-deck-flyby-parts.mjs';

const boss = 0x0200e9d4;

export default {
  id: 'probe-nidhoggr-hit-cost',
  save: seg.save,
  rawBattery: true,
  *play(p) {
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    let last = '';
    const log = () => {
      const parts = [0, 1].map(i => {
        const c = boss + 0x66d8 + 0x54 * i;
        return `${i}:cost ${p.u16(c + 0x3e)} flags ${u8(c + 0x43)} rf ${p.u32(c + 0x38).toString(16)} srf ${p.u32(c + 0x34).toString(16)}`;
      }).join(' | ');
      if (parts !== last) { console.log('t', p.tick, parts); last = parts; }
    };
    let inner = null;
    const proxy = new Proxy(p, {
      set(target, key, value) {
        if (key === 'onSample') { inner = value; target.onSample = () => { log(); inner?.(); }; return true; }
        target[key] = value; return true;
      },
      get(target, key) {
        const v = target[key];
        return typeof v === 'function' ? v.bind(target) : v;
      },
    });
    proxy.onSample = null;
    return yield* seg.play(proxy);
  },
};
