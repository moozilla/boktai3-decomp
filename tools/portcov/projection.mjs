// portcov-v1, mirrored by tools/emu/portcov_projection.h.
export const PROJECTION = 'portcov-v1';
const HEADER = 20, ACTOR_BYTES = 14, MAX_ACTORS = 20;
export const SAMPLE_BYTES = HEADER + MAX_ACTORS * ACTOR_BYTES;
export const KEYS_OFFSET = 16;

const inRam = (address, size) => address >= 0x02000000 && address + size <= 0x02040000;

export function project(memory, sample) {
  sample.fill(0);
  const u32 = a => memory.getUint32(a, true);
  const u16 = a => memory.getUint16(a, true);
  const game = u32(0x02000710), vars = u32(0x02000708), player = u32(0x02000580);
  if (game) {
    if (!inRam(game, 0x5a8)) return false;
    sample.writeUInt32LE(u32(game + 0x5a4));
    sample.writeUInt16LE(u16(game + 0x28), 6);
    sample[18] |= 1;
  }
  if (vars) {
    if (!inRam(vars, 0x3e)) return false;
    sample.writeUInt16LE(u16(vars + 0x3c), 4);
    sample[18] |= 2;
  }
  if (player) {
    if (!inRam(player, 0x426)) return false;
    sample.writeUInt16LE(u16(player + 0x424), 8);
    for (let n = 0; n < 3; n++) sample.writeUInt16LE(u16(player + 0x30 + n * 2), 10 + n * 2);
    sample[18] |= 4;
  }
  sample.writeUInt16LE(~u16(0x04000130) & 0x3ff, KEYS_OFFSET);
  // The manager destructor frees the list and only clears the manager global.
  let node = u32(0x020004a8) ? u32(0x020004ac) : 0;
  let count = 0;
  while (node) {
    if (!inRam(node, 8)) return false;
    const actor = u32(node + 4);
    const next = u32(node);
    if (!actor && !next) break; // registry sentinel
    if (count === MAX_ACTORS || !inRam(actor, 0x9e)) return false;
    const row = HEADER + (MAX_ACTORS - ++count) * ACTOR_BYTES;
    sample[row] = memory.getUint8(actor + 0x98);
    sample.writeUInt16LE(u16(actor + 0x9c), row + 2);
    for (let n = 0; n < 3; n++) sample.writeUInt16LE(u16(actor + 0x5c + n * 2), row + 4 + n * 2);
    sample.writeUInt32LE(u32(actor + 0x50), row + 10);
    node = next;
  }
  const start = HEADER + (MAX_ACTORS - count) * ACTOR_BYTES;
  sample.copyWithin(HEADER, start);
  sample.fill(0, HEADER + count * ACTOR_BYTES);
  sample[19] = count;
  return true;
}

export function describeSample(sample) {
  const actors = [];
  for (let i = 0; i < sample[19]; i++) {
    const off = HEADER + i * ACTOR_BYTES;
    actors.push({ type: sample[off], id: sample.readUInt32LE(off + 10),
      hp: sample.readInt16LE(off + 2),
      position: [4, 6, 8].map(n => sample.readInt16LE(off + n)) });
  }
  return {
    scene: sample.readUInt32LE(), story: sample.readInt16LE(4),
    life: sample.readInt16LE(6), playerLife: sample.readUInt16LE(8),
    position: [10, 12, 14].map(n => sample.readInt16LE(n)),
    keys: sample.readUInt16LE(KEYS_OFFSET), presence: sample[18], actors,
  };
}
