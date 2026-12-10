// Read a scene observer's fields (tools/portcov/scene_observers.mjs) from the pilot's game the
// way the ledger reads them, so a segment's p.review('observer', ...) samples hold exactly the
// observer's values (play25). Fields with `base` hang off a pointer variable (GAME_STATE when
// absent); `chain` and `at` fields follow readCustomField (zero for a link outside RAM). Task
// fields are not supported here (play24's segment reads them itself).
import { GAME_STATE, sceneObservers } from '../portcov/scene_observers.mjs';

const inRam = (a, n) => (a >= 0x02000000 && a + n <= 0x02040000) || (a >= 0x03000000 && a + n <= 0x03008000);

export function readObserver(p, name) {
  const layout = sceneObservers[name];
  if (!layout) throw new Error(`unknown observer ${name}`);
  const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
  const get = (a, bytes) => (bytes === 4 ? p.u32(a) >>> 0 : bytes === 2 ? p.u16(a) : u8(a));
  const out = { observer: name };
  for (const f of layout) {
    if (f.task || f.taskCount) throw new Error(`readObserver: task field ${f.name}`);
    let raw;
    if (f.at !== undefined) raw = get(f.at, f.bytes);
    else if (f.chain) {
      let pointer = p.u32(f.chain[0]) >>> 0, ok = true;
      for (const o of f.chain.slice(1, -1)) {
        const at = pointer + o;
        if (!inRam(pointer, 1) || !inRam(at, 4) || at & 3) { ok = false; break; }
        pointer = p.u32(at) >>> 0;
      }
      const address = pointer + f.chain[f.chain.length - 1];
      raw = ok && inRam(pointer, 1) && inRam(address, f.bytes) ? get(address, f.bytes) : 0;
    } else raw = get((p.u32(f.base ?? GAME_STATE) >>> 0) + f.offset, f.bytes);
    if (f.mask !== undefined) raw &= f.mask;
    const signed = /Int/.test(f.read) && !/UInt/.test(f.read);
    out[f.name] = signed ? (raw << (32 - 8 * f.bytes)) >> (32 - 8 * f.bytes) : raw;
  }
  return out;
}
