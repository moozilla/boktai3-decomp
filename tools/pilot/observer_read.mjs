// Read a scene observer's fields (tools/portcov/scene_observers.mjs) from the pilot's game the
// way the ledger reads them, so a segment's p.review('observer', ...) samples hold exactly the
// observer's values (play25). Fields with `base` hang off a pointer variable (GAME_STATE when
// absent); `chain`, `at`, `task` and `taskCount` fields go through readCustomField itself, on a
// DataView-shaped view of the pilot's memory reads.
import { GAME_STATE, isCustomField, readCustomField, sceneObservers } from '../portcov/scene_observers.mjs';

export function readObserver(p, name) {
  const layout = sceneObservers[name];
  if (!layout) throw new Error(`unknown observer ${name}`);
  const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
  const memory = { getUint32: a => p.u32(a) >>> 0, getUint16: a => p.u16(a), getUint8: u8 };
  const get = (a, bytes) => (bytes === 4 ? memory.getUint32(a) : bytes === 2 ? memory.getUint16(a) : u8(a));
  const out = { observer: name };
  for (const f of layout) {
    let raw = isCustomField(f) ? readCustomField(memory, f) : get(memory.getUint32(f.base ?? GAME_STATE) + f.offset, f.bytes);
    if (f.mask !== undefined) raw &= f.mask;
    const signed = /Int/.test(f.read) && !/UInt/.test(f.read);
    out[f.name] = signed ? (raw << (32 - 8 * f.bytes)) >> (32 - 8 * f.bytes) : raw >>> 0;
  }
  return out;
}
