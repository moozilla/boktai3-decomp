// Reviewed end-state checks for recorded movies. Each field is read from the
// same game struct on the port and through the ROM harness's tick observer.
import fs from 'node:fs';
import path from 'node:path';

const game = 0x02000710, variables = 0x02000708, player = 0x02000580, hud = 0x02000214;
const DUMP = 'movie-outcome';
const fields = {
  scene: [game, 0x5a4, 4],
  story: [variables, 0x3c, 2, true],
  life: [game, 0x28, 2, true],
  itemSlot: [game, 0x50, 2, true],
  playerLife: [player, 0x424, 2],
  playerEnergy: [player, 0x428, 2],
  playerX: [player, 0x30, 2, true],
  playerY: [player, 0x32, 2, true],
  playerZ: [player, 0x34, 2, true],
  hudUpdate: [hud, 0xa50, 4],
  hudPageInput: [hud, 0xa54, 4],
  hudPage: [hud, 0x1414, 1],
  hudCursor: [hud, 0x4387, 1],
  hudSelection: [hud, 0x438a, 1],
};

function readable(pointer, offset, bytes) {
  return pointer >= 0x02000000 && pointer + offset + bytes <= 0x02040000;
}

export function movieOutcome(spec, polls) {
  if (spec === undefined) return;
  if (typeof spec?.name !== 'string' || !spec.name.trim() || !Array.isArray(spec.checks) ||
      !spec.checks.length || !Number.isSafeInteger(polls) || polls < 2)
    throw new Error('Movie outcome needs a name, checks and a recorded input-poll schedule');

  const checks = new Map();
  const used = new Map();
  let previous = -1;
  for (const { tick, state } of spec.checks) {
    if (!Number.isSafeInteger(tick) || tick <= previous || tick >= polls ||
        !state || Array.isArray(state) || typeof state !== 'object' || !Object.keys(state).length)
      throw new Error('Movie outcome checks need increasing recorded polls and nonempty state');
    const check = Object.entries(state);
    for (const [name, value] of check) {
      if (!Object.hasOwn(fields, name)) throw new Error(`Unknown movie outcome field ${name}`);
      const [, , bytes, signed] = fields[name];
      const limit = 2 ** (bytes * 8 - (signed ? 1 : 0));
      if (!Number.isSafeInteger(value) || value < (signed ? -limit : 0) || value >= limit)
        throw new Error(`Out-of-range movie outcome value for ${name}`);
      used.set(name, fields[name]);
    }
    checks.set(tick, check);
    previous = tick;
  }
  if (previous !== polls - 1) throw new Error('Movie outcome must check the closing input poll');

  const start = checks.keys().next().value;
  const owners = new Map();
  const offsets = new Map();
  const regions = [];
  let rowBytes = 0;
  for (const [owner] of used.values()) {
    if (owners.has(owner)) continue;
    regions.push(`${owner.toString(16)}:4`);
    owners.set(owner, rowBytes);
    rowBytes += 4;
  }
  for (const [name, [owner, offset, bytes]] of used) {
    regions.push(`${owner.toString(16)}+${offset.toString(16)}:${bytes.toString(16)}`);
    offsets.set(name, rowBytes);
    rowBytes += bytes;
  }
  const regionList = regions.join(',');
  const sparseCommand = `tickdump ${DUMP} ${[...checks.keys()].join(',')} ${regionList}`;
  // The harness consumes one line at a time in a 512-byte buffer.
  const sparse = sparseCommand.length < 511;

  const port = new Map();
  function result(engine, read) {
    let index = 0;
    for (const [tick, check] of checks) {
      for (const [field, expected] of check) {
        const observed = read(tick, field, index);
        if (observed !== expected)
          return { status: 'outcome-failed', through: -1, outcome: spec.name,
            engine, tick, field, expected, observed: observed ?? null };
      }
      index++;
    }
    return { outcome: spec.name };
  }

  return {
    command: sparse ? sparseCommand : `tickdump ${DUMP} ${start}:${polls} ${regionList}`,
    clearRom(out) {
      fs.rmSync(path.join(out, `${DUMP}.bin`), { force: true });
    },
    capture(memory, tick) {
      const check = checks.get(tick);
      if (!check) return;
      const state = new Map();
      for (const [field] of check) {
        const [owner, offset, bytes, signed] = fields[field];
        const pointer = memory.getUint32(owner, true);
        if (!readable(pointer, offset, bytes)) continue;
        const a = pointer + offset;
        const read = bytes === 4 ? 'getUint32'
          : bytes === 2 ? (signed ? 'getInt16' : 'getUint16') : 'getUint8';
        state.set(field, memory[read](a, true));
      }
      port.set(tick, state);
    },
    verify(out) {
      const onPort = result('port', (tick, field) => port.get(tick)?.get(field));
      if (onPort.status) return onPort;
      const rom = fs.readFileSync(path.join(out, `${DUMP}.bin`));
      if (rom.length !== (sparse ? checks.size : polls - start) * rowBytes)
        throw new Error('Missing ROM movie-outcome observations');
      return result('ROM', (tick, field, index) => {
        const row = (sparse ? index : tick - start) * rowBytes;
        const [owner, offset, bytes, signed] = fields[field];
        const pointer = rom.readUInt32LE(row + owners.get(owner));
        if (!readable(pointer, offset, bytes)) return;
        const at = row + offsets.get(field);
        return signed ? rom.readIntLE(at, bytes) : rom.readUIntLE(at, bytes);
      });
    },
  };
}
