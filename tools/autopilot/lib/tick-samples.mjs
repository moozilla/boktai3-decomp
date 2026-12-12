// KEYINPUT stores the ten controller bits active-low in little-endian I/O.
export function readPressedKeys(memory, offset = 0x04000130) {
  return ~memory.getUint16(offset, true) & 0x03ff;
}

// Align snapshots at input polls and report the earliest differing sample.
export function compareSamples(rom, port, fields, frames, reads, expectedReads) {
  const size = fields.reduce((n, field) => n + field.size, 0);
  for (let tick = 0; tick < port.length; tick++) {
    const record = rom.subarray(tick * size, (tick + 1) * size);
    const inputDiffers = reads[tick] !== expectedReads[tick];
    const complete = record.length === size;
    if (!complete && !inputDiffers) break;
    if (record.equals(port[tick]) && !inputDiffers) continue;
    const changes = {};
    if (inputDiffers) changes.input = { port: reads[tick], rom: expectedReads[tick] ?? null };
    if (complete) {
      let offset = 0;
      for (const { name, size } of fields) {
        const a = port[tick].subarray(offset, offset + size);
        const b = record.subarray(offset, offset + size);
        if (!a.equals(b)) changes[name] = { port: a.toString('hex'), rom: b.toString('hex') };
        offset += size;
      }
    }
    return { tick, frame: frames[tick], changes };
  }
  if (rom.length !== port.length * size) return { portTicks: port.length, romTicks: rom.length / size };
  if (!port.length) return { error: 'No input ticks sampled' };
  return null;
}

// Shared by the checkpoint stress runs and Studio room trials. Use the
// C layout and return zero for a missing indirection, as tickdump does.
export function sampleRegions(types) {
  const addr = (name) => {
    const a = types.globals[name]?.addr;
    if (!a) throw new Error(`Missing typed global ${name}. Run port/agent/gametypes.py`);
    return a;
  };
  const member = (type, name) => {
    const f = types.types[`struct ${type}`]?.fields.find((x) => x.name === name);
    if (!f) throw new Error(`Missing ${type}.${name} in the game type map`);
    return f.off;
  };
  return [
    { name: 'scene', address: addr('gGameState'), offset: member('GameState', 'unk5A4'), size: 4 },
    { name: 'position', address: addr('gPlayers'), offset: member('Player', 'position'), size: 6 },
    { name: 'life', address: addr('gPlayers'), offset: member('Player', 'currentStatA'), size: 2 },
    { name: 'energy', address: addr('gPlayers'), offset: member('Player', 'currentStatB'), size: 2 },
    { name: 'hudCallbacks', address: addr('gFieldHud'), offset: member('SceneHudState', 'updateCallback'), size: 8 },
    { name: 'hudPage', address: addr('gFieldHud'), offset: member('SceneHudState', 'mode'), size: 1 },
    { name: 'previousInput', address: addr('gPadState'), size: 6 },
    { name: 'randomIndex', address: addr('gRandomIndex'), size: 4 },
  ];
}

function inRam(a, n) {
  return (a >= 0x02000000 && a + n <= 0x02040000) || (a >= 0x03000000 && a + n <= 0x03008000);
}

export function sample(ram, fields) {
  return Buffer.concat(fields.map(({ address, offset, size }) => {
    const base = offset === undefined ? address : ram.getUint32(address, true);
    const start = base + (offset ?? 0);
    if (!inRam(base, 1) || !inRam(start, size)) return Buffer.alloc(size);
    return Buffer.from(new Uint8Array(ram.buffer, start, size));
  }));
}
