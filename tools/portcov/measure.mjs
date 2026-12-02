// Compare the same observable state at each input poll on wasm and the ROM.
import fs from 'node:fs';
import path from 'node:path';
import { holdTicks, runRom } from '../autopilot/lib/rom.mjs';

const ROM = 0x08000000;
const EWRAM = 0x02000000;
const EWRAM_END = EWRAM + 0x40000;
const KEYINPUT = 0x04000130;

function fieldsFrom(types) {
  const global = name => {
    if (!(name in types.globals)) throw new Error(`Missing typed global ${name}`);
    return types.globals[name].addr;
  };
  const offset = (type, name) => {
    const field = types.types[`struct ${type}`]?.fields.find(f => f.name === name);
    if (!field) throw new Error(`Missing field ${type}.${name}`);
    return field.off;
  };
  return [
    { name: 'scene', address: global('gGameState'), offset: offset('GameState', 'unk5A4'), size: 4 },
    { name: 'story', address: global('gGameVariables'), offset: 0x3c, size: 2 },
    { name: 'life', address: global('gGameState'), offset: offset('GameState', 'life'), size: 2 },
    { name: 'position', address: global('gPlayers'), offset: offset('Player', 'position'), size: 6 },
    { name: 'keys', address: KEYINPUT, offset: 0, size: 2 },
  ];
}

export function monitor(session, functions, maxPolls, blocks) {
  session.setCoverage(true, { firstTicks: true });
  const fields = fieldsFrom(session.types);
  const size = fields.reduce((n, f) => n + f.size, 0);
  let samples = Buffer.alloc(maxPolls * size);
  const frames = [];
  const memory = new DataView(session.memory.buffer);
  const bytes = new Uint8Array(session.memory.buffer);
  const scenes = new Map();
  const input = session.g.addr('Input_UpdatePadStates') & ~1;
  const hex = n => n.toString(16);
  const spec = fields.map(f => f.address === KEYINPUT ? 'keyinput' : `${hex(f.address)}+${hex(f.offset)}:${hex(f.size)}`).join(',');
  session.g.on(input, () => {
    if (frames.length * size >= samples.length) {
      const larger = Buffer.alloc(Math.max(1, frames.length * 2) * size);
      samples.copy(larger);
      samples = larger;
    }
    let out = frames.length * size;
    for (const f of fields) {
      if (f.address === KEYINPUT) {
        samples.writeUInt16LE(memory.getUint16(KEYINPUT, true) & 0x3ff, out);
      } else {
        const pointer = memory.getUint32(f.address, true);
        const start = pointer + f.offset;
        if (pointer >= EWRAM && start + f.size <= EWRAM_END)
          samples.set(bytes.subarray(start, start + f.size), out);
      }
      out += f.size;
    }
    const scene = samples.readUInt32LE(frames.length * size);
    if (scene && !scenes.has(scene)) scenes.set(scene, frames.length);
    frames.push(session.frame);
    session.setCoverageTick(frames.length);
  });
  return {
    observations() { return { fields, size, input, spec, frames, samples: samples.subarray(0, frames.length * size) }; },
    coverage() {
      const hits = session.coverageTicks();
      const firstTicks = functions.flatMap(a => hits[(a - ROM) >>> 1] ? [[a, hits[(a - ROM) >>> 1] - 1]] : []);
      let blockHits;
      if (blocks) {
        const map = new Uint8Array(session.memory.buffer, blocks.base, blocks.count);
        const packed = Buffer.alloc(Math.ceil(map.length / 8));
        for (let i = 0; i < map.length; i++) if (map[i]) packed[i >> 3] |= 1 << (i & 7);
        blockHits = packed.toString('base64');
      }
      return { firstTicks, blockHits, scenes: [...scenes] };
    },
  };
}

export function comparePolls(port, rom, { size, fields, frames }) {
  const count = Math.min(Math.floor(rom.length / size), frames.length);
  for (let tick = 0; tick < count; tick++) {
    let offset = tick * size;
    if (port.subarray(offset, offset + size).equals(rom.subarray(offset, offset + size))) continue;
    const changes = {};
    for (const { name, size: length } of fields) {
      const read = bytes => bytes.toString('hex', offset, offset + length);
      if (read(port) !== read(rom)) changes[name] = { port: read(port), rom: read(rom) };
      offset += length;
    }
    return { status: 'different', through: tick - 1, tick, frame: frames[tick], changes };
  }
  return { status: count ? 'match' : 'unavailable', through: count - 1 };
}

export function verifyPolls(observations, { movie, ticks, save, time, solar, solarLog, expected }, out, timeout) {
  const { spec, input, size, frames, samples } = observations;
  const keys = expected ?? ticks.map(f => movie[f] ?? 0);
  if (!keys.length || !frames.length) return { status: 'unavailable', through: -1, reason: 'No input polls' };
  const romOut = path.join(out, 'rom');
  fs.mkdirSync(romOut, { recursive: true });
  const script = path.join(out, 'harness.txt');
  const dump = path.join(romOut, 'polls.bin');
  fs.rmSync(dump, { force: true });
  const scriptLines = ['trace off', `rtc ${Math.floor(Date.parse(time) / 1000)}`, `lux ${solar}`,
    `fasttick ${input.toString(16)}`, `tickdump polls 0:${keys.length} ${spec}`];
  let start = 0;
  for (const [frame, value] of solarLog) {
    let stop = start;
    while (stop < keys.length && ticks[stop] < frame) stop++;
    scriptLines.push(...holdTicks(keys.slice(start, stop)), `lux ${value}`);
    start = stop;
  }
  scriptLines.push(...holdTicks(keys.slice(start)));
  fs.writeFileSync(script, scriptLines.join('\n') + '\n');
  try {
    runRom(script, romOut, { save, render: false, timeout });
  } catch (error) {
    return { status: 'error', through: -1, reason: error.message };
  }
  const bytes = fs.readFileSync(dump);
  if (bytes.length !== keys.length * size)
    return { status: 'error', through: -1, reason: `Expected ${keys.length} ROM polls, found ${bytes.length / size}` };
  // The game observes ten active-low key bits. mGBA may set the reserved bits.
  for (let i = size - 1; i < bytes.length; i += size) bytes[i] &= 3;
  const comparison = comparePolls(samples, bytes, observations);
  if (comparison.status === 'match' && frames.length !== keys.length)
    return { ...comparison, status: 'different', portPolls: frames.length, romPolls: keys.length };
  return comparison;
}
