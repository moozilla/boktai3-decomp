// Probe: pirate-flame-armor's opening (three counters), then OPS after it, logging the Flame
// Armor's behavior/action changes, Django's life and position, and the sprite-effect pool's used
// mask. OPS: comma list of `hold:DIR:N`, `wait:N`, `strike` (p.strike on the Armor when
// vulnerable), `away:N` (N frames stepping directly away from the Armor while within 600).
//   OPS='wait:600' node tools/pilot/probes/probe.mjs tools/pilot/probes/flame-armor-after.mjs
import { counterFlameArmor, enterFlameArmorRoom } from '../tactics/flame-armor.mjs';

const flameArmor = p => p.observe().enemies.find(e => e.kind === 'Armor' && e.type === 6);
const ops = (process.env.OPS ?? 'wait:600').split(',').filter(Boolean);
export default {
  save: 'build/saves/0039.sav',
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(16);
    p.beginSegment();
    if (!(yield* enterFlameArmorRoom(p))) return 'no room';
    if (!(yield* counterFlameArmor(p))) return 'no counter';
    let last = '';
    const log = why => {
      const a = flameArmor(p), pos = p.position;
      const used = p.u32(0x02000178) ? p.u32(p.u32(0x02000178) + 0x18) : 0;
      const key = a ? `${a.mode}/${a.phase} ${a.action}` : 'none';
      if (key === last && !why) return;
      last = key;
      console.log(`tick ${p.tick} ${why ?? ''} armor ${key} hp ${a?.life} at ${a?.x},${a?.z} | life ${p.life} at ${pos.x},${pos.z} | used ${used.toString(16)}`);
    };
    const frame = function* (dir) { if (dir) yield* p.hold(dir, 1); else yield* p.wait(1); log(); };
    log('start');
    for (const op of ops) {
      const [verb, a, b] = op.split(':');
      if (verb === 'wait') for (let i = 0; i < +a; i++) yield* frame();
      else if (verb === 'hold') for (let i = 0; i < +b; i++) yield* frame(a);
      else if (verb === 'strike') { const t = flameArmor(p); if (t?.vulnerable) yield* p.strike(t); log('struck'); }
      else if (verb === 'away' || verb === 'dodge') {
        for (let i = 0; i < +a; i++) {
          const t = flameArmor(p), pos = p.position;
          const dx = pos.x - (t?.x ?? pos.x), dz = pos.z - (t?.z ?? pos.z);
          if (!t || Math.hypot(dx, dz) > (+b || 600) || (verb === 'dodge' && t.mode !== 3)) { yield* frame(); continue; }
          const dir = [dz < -60 ? 'up' : dz > 60 ? 'down' : '', dx < -60 ? 'left' : dx > 60 ? 'right' : ''].filter(Boolean).join('+');
          yield* frame(dir || 'up');
        }
      }
    }
    log('end');
    return 'ok';
  },
};
