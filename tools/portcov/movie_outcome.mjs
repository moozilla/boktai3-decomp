// Reviewed end-state checks for recorded movies. Each field is read from the
// same game struct on the port and through the ROM harness's tick observer.
//
// Two recipe shapes declare the same thing:
//   {"name": "...", "checks": [{"tick": T, "state": {"scene": 3955}}]}
//   {"observer": "solar-bank-v1", "samples": [{"tick": T, "scene": 2147, ...}]}
// The second names a field layout in scene_observers.mjs and must list every
// field of that layout in each sample.
import fs from 'node:fs';
import path from 'node:path';
import { GAME_STATE, customRegion, isCustomField, readCustomField, sceneObservers } from './scene_observers.mjs';

const game = 0x02000710, variables = 0x02000708, player = 0x02000580, hud = 0x02000214;
const DUMP = 'movie-outcome';
// The harness's script line buffer (tools/emu/harness.c `static char line[16384]`).
export const HARNESS_LINE = 16384;
const field = (owner, offset, bytes, signed = false) => ({ owner, offset, bytes, signed });
const fields = {
  scene: field(game, 0x5a4, 4),
  story: field(variables, 0x3c, 2, true),
  life: field(game, 0x28, 2, true),
  itemSlot: field(game, 0x50, 2, true),
  playerLife: field(player, 0x424, 2),
  playerEnergy: field(player, 0x428, 2),
  playerX: field(player, 0x30, 2, true),
  playerY: field(player, 0x32, 2, true),
  playerZ: field(player, 0x34, 2, true),
  hudUpdate: field(hud, 0xa50, 4),
  hudPageInput: field(hud, 0xa54, 4),
  hudPage: field(hud, 0x1414, 1),
  hudCursor: field(hud, 0x4387, 1),
  hudSelection: field(hud, 0x438a, 1),
};

// A scene observer field either reads through a base pointer or, for
// `pointer` fields, reports whether a singleton pointer is set.
function observerField(spec) {
  const { base = GAME_STATE, offset, bytes, read, mask, pointer } = spec;
  // Chained-pointer and task fields: one region of their own, zeros when absent on both engines.
  if (isCustomField(spec))
    return { custom: spec, region: customRegion(spec), bytes, signed: /Int/.test(read) && !/UInt/.test(read), mask };
  if (pointer) return { owner: pointer, offset: 0, bytes, signed: false, direct: true };
  return { owner: base, offset, bytes, signed: /Int/.test(read) && !/UInt/.test(read), mask };
}

function readable(pointer, offset, bytes) {
  return pointer >= 0x02000000 && pointer + offset + bytes <= 0x02040000;
}

function validTask(value) {
  return value === 0 || (value >= 0x02000000 && value <= 0x0203ffe8 && value % 4 === 0);
}

function normalize(spec, polls) {
  if (typeof spec?.observer === 'string') {
    const layout = sceneObservers[spec.observer];
    if (!layout) throw new Error(`Unknown scene observer ${spec.observer}`);
    if (!Array.isArray(spec.samples) || spec.samples.length < 2)
      throw new Error('A scene observer outcome needs an initial and a final sample');
    const names = layout.map(f => f.name).sort();
    const defs = Object.fromEntries(layout.map(f => [f.name, observerField(f)]));
    const checks = spec.samples.map(({ tick, ...state }) => {
      if (JSON.stringify(Object.keys(state).sort()) !== JSON.stringify(names))
        throw new Error(`${spec.observer} samples must list exactly ${names.join(', ')}`);
      return { tick, state };
    });
    return { name: spec.observer, checks, defs };
  }
  if (typeof spec?.name !== 'string' || !spec.name.trim() || !Array.isArray(spec.checks) || !spec.checks.length)
    throw new Error('Movie outcome needs a name and checks, or a scene observer and samples');
  return { name: spec.name, checks: spec.checks, defs: fields };
}

export function movieOutcome(spec, polls) {
  if (spec === undefined) return;
  if (!Number.isSafeInteger(polls) || polls < 2)
    throw new Error('Movie outcome needs a recorded input-poll schedule');
  const { name, checks: list, defs } = normalize(spec, polls);

  const checks = new Map();
  const used = new Map();
  let previous = -1;
  for (const { tick, state } of list) {
    if (!Number.isSafeInteger(tick) || tick <= previous || tick >= polls ||
        !state || Array.isArray(state) || typeof state !== 'object' || !Object.keys(state).length)
      throw new Error('Movie outcome checks need increasing recorded polls and nonempty state');
    const check = Object.entries(state);
    for (const [key, value] of check) {
      if (!Object.hasOwn(defs, key)) throw new Error(`Unknown movie outcome field ${key}`);
      const { bytes, signed } = defs[key];
      const limit = 2 ** (bytes * 8 - (signed ? 1 : 0));
      if (!Number.isSafeInteger(value) || value < (signed ? -limit : 0) || value >= limit)
        throw new Error(`Out-of-range movie outcome value for ${key}`);
      used.set(key, defs[key]);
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
  for (const { owner, direct, custom } of used.values()) {
    if (direct || custom || owners.has(owner)) continue;
    regions.push(`${owner.toString(16)}:4`);
    owners.set(owner, rowBytes);
    rowBytes += 4;
  }
  for (const [key, { owner, offset, bytes, direct, region }] of used) {
    regions.push(region ?? (direct ? `${owner.toString(16)}:${bytes.toString(16)}`
      : `${owner.toString(16)}+${offset.toString(16)}:${bytes.toString(16)}`));
    offsets.set(key, rowBytes);
    rowBytes += bytes;
  }
  // The harness's tickdump takes at most 32 regions (tools/emu/harness.c) and otherwise fails
  // with only "invalid tickdump region" (play25).
  if (regions.length > 32) throw new Error(`Movie outcome reads ${regions.length} regions; the harness takes at most 32`);
  const regionList = regions.join(',');
  const sparseCommand = `tickdump ${DUMP} ${[...checks.keys()].join(',')} ${regionList}`;
  // The harness consumes one line at a time in a 512-byte buffer.
  const sparse = sparseCommand.length < 511;
  // The dense form goes on one script line, which the harness reads into a 16384-byte buffer
  // (tools/emu/harness.c `static char line[16384]`). Ledger 21: a 512-byte limit here failed 15
  // recipes whose dense commands the harness had always taken.
  if (!sparse && `tickdump ${DUMP} ${start}:${polls} ${regionList}`.length >= HARNESS_LINE - 1)
    throw new Error(`Movie outcome regions do not fit the harness's ${HARNESS_LINE}-byte script line`);

  // Raw words as each engine stored them, then the reviewed interpretation.
  function interpret({ direct, mask, custom }, value) {
    if (value === undefined) return undefined;
    if (custom) return mask === undefined ? value : value & mask;
    if (direct) return validTask(value >>> 0) ? Number(value !== 0) : undefined;
    return mask === undefined ? value : value & mask;
  }

  const port = new Map();
  function result(engine, read) {
    let index = 0;
    for (const [tick, check] of checks) {
      for (const [key, expected] of check) {
        const observed = interpret(used.get(key), read(tick, key, index));
        if (observed !== expected)
          return { status: 'outcome-failed', through: -1, outcome: name,
            engine, tick, field: key, expected, observed: observed ?? null };
      }
      index++;
    }
    return { outcome: name };
  }

  return {
    name,
    command: sparse ? sparseCommand : `tickdump ${DUMP} ${start}:${polls} ${regionList}`,
    clearRom(out) {
      fs.rmSync(path.join(out, `${DUMP}.bin`), { force: true });
    },
    capture(memory, tick) {
      const check = checks.get(tick);
      if (!check) return;
      const state = new Map();
      for (const [key] of check) {
        const { owner, offset, bytes, signed, direct, custom } = used.get(key);
        if (custom) {
          const raw = readCustomField(memory, custom);
          state.set(key, signed ? (raw << (32 - 8 * bytes)) >> (32 - 8 * bytes) : raw);
          continue;
        }
        const pointer = direct ? owner : memory.getUint32(owner, true);
        if (!direct && !readable(pointer, offset, bytes)) continue;
        const a = pointer + offset;
        const read = bytes === 4 ? (signed ? 'getInt32' : 'getUint32')
          : bytes === 2 ? (signed ? 'getInt16' : 'getUint16') : (signed ? 'getInt8' : 'getUint8');
        state.set(key, memory[read](a, true));
      }
      port.set(tick, state);
    },
    verify(out) {
      const onPort = result('port', (tick, key) => port.get(tick)?.get(key));
      if (onPort.status) return onPort;
      const rom = fs.readFileSync(path.join(out, `${DUMP}.bin`));
      if (rom.length !== (sparse ? checks.size : polls - start) * rowBytes)
        throw new Error('Missing ROM movie-outcome observations');
      return result('ROM', (tick, key, index) => {
        const row = (sparse ? index : tick - start) * rowBytes;
        const { owner, offset, bytes, signed, direct, custom } = used.get(key);
        if (!direct && !custom) {
          const pointer = rom.readUInt32LE(row + owners.get(owner));
          if (!readable(pointer, offset, bytes)) return;
        }
        const at = row + offsets.get(key);
        return signed ? rom.readIntLE(at, bytes) : rom.readUIntLE(at, bytes);
      });
    },
  };
}
