// portcov-v3, mirrored by tools/emu/portcov_projection.h.
export const PROJECTION = 'portcov-v3';
export const HEADER_BYTES = 24, ACTOR_BYTES = 48, KEYS_OFFSET = 16, ACTOR_HP_OFFSET = 24;
const MAX_ROOMS = 20, MAX_SCENE_ACTORS = 64, MAX_BOSSES = 16;
export const MAX_SAMPLE_BYTES = HEADER_BYTES + (MAX_ROOMS + MAX_SCENE_ACTORS + MAX_BOSSES) * ACTOR_BYTES;

const inRam = (address, size) => address >= 0x02000000 && address + size <= 0x02040000;
const commonBoss = [0x54, 0x94, 1];
const nidhoggr = [0x5404, 0x7276, 12]; // total life, nine part HP fields, two group HP fields
const bossLayouts = new Map([
  [0x08028f48, commonBoss], // Count
  [0x0802bf88, commonBoss], // Nidhoggr duel
  [0x081a2c3c, commonBoss], // Hresvelgr
  [0x081add9c, commonBoss], // Vanargand composite
  [0x0817fda0, commonBoss], // Sabata
  [0x081f1bf8, [0x268, 0x94, 1, true]], // Vanargand head's fixed-point motion and collision position
  [0x081fad74, commonBoss], // Ratatosk
  [0x0819744c, nidhoggr],
  [0x081975b0, nidhoggr], // Nidhoggr cutscene
  [0x0818adb4, [0xd4, 0xb1c, 1]], // Armor
]);

export function sampleSize(sample, start) {
  if (start + HEADER_BYTES > sample.length) return 0;
  const [rooms, scene, bosses] = [sample[start + 19], sample[start + 20], sample[start + 21]];
  if (rooms > MAX_ROOMS || scene > MAX_SCENE_ACTORS || bosses > MAX_BOSSES) return 0;
  const size = HEADER_BYTES + (rooms + scene + bosses) * ACTOR_BYTES;
  return start + size <= sample.length ? size : 0;
}

export function project(memory, sample) {
  sample.fill(0, 0, HEADER_BYTES);
  const u32 = a => memory.getUint32(a, true);
  const u16 = a => memory.getUint16(a, true);
  const game = u32(0x02000710), vars = u32(0x02000708), player = u32(0x02000580);
  if (game) {
    if (!inRam(game, 0x5a8)) return 0;
    sample.writeUInt32LE(u32(game + 0x5a4));
    sample.writeUInt16LE(u16(game + 0x28), 6);
    sample[18] |= 1;
  }
  if (vars) {
    if (!inRam(vars, 0x3e)) return 0;
    sample.writeUInt16LE(u16(vars + 0x3c), 4);
    sample[18] |= 2;
  }
  if (player) {
    if (!inRam(player, 0x426)) return 0;
    sample.writeUInt16LE(u16(player + 0x424), 8);
    for (let n = 0; n < 3; n++) sample.writeUInt16LE(u16(player + 0x30 + n * 2), 10 + n * 2);
    sample[18] |= 4;
  }
  sample.writeUInt16LE(~u16(0x04000130) & 0x3ff, KEYS_OFFSET);

  let row = HEADER_BYTES;
  function actor(type, id, position, hp, healthFields, family, position32 = false) {
    sample.fill(0, row, row + ACTOR_BYTES);
    sample.writeUInt32LE(type, row);
    sample.writeUInt32LE(id, row + 4);
    for (let n = 0; n < 3; n++) {
      const coordinate = position32 ? u32(position + n * 4) | 0 : (u16(position + n * 2) << 16) >> 16;
      sample.writeInt32LE(coordinate, row + 8 + n * 4);
    }
    for (let n = 0; n < healthFields; n++) sample.writeUInt16LE(u16(hp + n * 2), row + ACTOR_HP_OFFSET + n * 2);
    sample[row + 20] = family;
    sample[row + 21] = healthFields;
    row += ACTOR_BYTES;
  }
  const rooms = [];
  // DestroyManager clears the manager but leaves the freed list head.
  const head = u32(0x020004a8) ? u32(0x020004ac) : 0;
  for (let node = head; node; node = u32(node)) {
    if (!inRam(node, 8)) return 0;
    const p = u32(node + 4);
    if (!p && !u32(node)) break; // registry sentinel
    if (rooms.length === MAX_ROOMS || !inRam(p, 0x9e)) return 0;
    rooms.push(p);
  }
  sample[19] = rooms.length;
  for (const p of rooms.reverse())
    actor(memory.getUint8(p + 0x98), u32(p + 0x50), p + 0x5c, p + 0x9c, 1, 0);

  const manager = u32(0x02000480);
  if (manager) {
    if (!inRam(manager, 0x20)) return 0;
    const scene = [];
    for (let p = u32(manager + 0x1c); p; p = u32(p + 0x2ec)) {
      if (scene.length === MAX_SCENE_ACTORS || !inRam(p, 0x2f0)) return 0;
      scene.push(p);
    }
    for (const p of scene.reverse()) {
      if (!memory.getUint8(p)) continue;
      const resource = u32(p + 0x2bc);
      // A resource table the port compiles from C (scene_actor_lifecycle.c) lives in the
      // module's own data below GBA RAM, not at its ROM address; its bytes are the same.
      const portData = resource > 0x4000 && resource < 0x02000000 && resource + 3 <= memory.byteLength;
      const type = (resource >= 0x08000000 && resource <= 0x087ffffd) || portData
        ? u16(resource) * 256 + memory.getUint8(resource + 2) : u32(p + 0x2e0) & 0xfffffffe;
      actor(type, u32(p + 0x5c), p + 0x68, 0, 0, 1);
      sample[20]++;
    }
  }

  const bosses = [];
  const nextId = u16(0x03005240);
  for (let list = 8; list <= 9; list++) {
    let seen = 0;
    for (let task = u32(0x03005280 + list * 8); task; task = u32(task + 4)) {
      if (++seen > 1024 || !inRam(task, 0x14)) return 0;
      if (u16(task + 0x12) & 1) continue;
      const destroy = u32(task + 0xc) & 0xfffffffe;
      const layout = bossLayouts.get(destroy);
      if (!layout) continue;
      const [position, hp, healthFields, position32] = layout;
      if (bosses.length === MAX_BOSSES || !inRam(task, position + (position32 ? 12 : 6)) ||
          !inRam(task, hp + healthFields * 2)) return 0;
      let type = destroy;
      if (destroy === 0x0818adb4) {
        if (!inRam(task, 0xb39)) return 0;
        type = 0x80000000 + memory.getUint8(task + 0xb38);
      }
      const id = u16(task + 0x10);
      bosses.push({ type, id, age: (nextId - id) & 0xffff, position: task + position, hp: task + hp,
        healthFields, position32 });
    }
  }
  sample[21] = bosses.length;
  for (const boss of bosses.sort((a, b) => b.age - a.age))
    actor(boss.type, boss.id, boss.position, boss.hp, boss.healthFields, 2, boss.position32);
  return row;
}

export function describeSample(sample) {
  const actors = [];
  for (let off = HEADER_BYTES; off < sample.length; off += ACTOR_BYTES) {
    const fields = sample[off + 21];
    actors.push({ family: ['room', 'scene', 'boss'][sample[off + 20]], type: sample.readUInt32LE(off),
      id: sample.readUInt32LE(off + 4),
      position: [8, 12, 16].map(n => sample.readInt32LE(off + n)),
      hp: fields ? sample.readInt16LE(off + ACTOR_HP_OFFSET) : null,
      ...(fields > 1 ? { partHp: Array.from({ length: fields - 1 },
        (_, n) => sample.readInt16LE(off + ACTOR_HP_OFFSET + 2 * (n + 1))) } : {}) });
  }
  return {
    scene: sample.readUInt32LE(), story: sample.readInt16LE(4),
    life: sample.readInt16LE(6), playerLife: sample.readUInt16LE(8),
    position: [10, 12, 14].map(n => sample.readInt16LE(n)),
    keys: sample.readUInt16LE(KEYS_OFFSET), presence: sample[18], actors,
  };
}
