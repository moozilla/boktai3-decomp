// One strict interval runs from boot through the final observed input poll.
import fs from 'node:fs';
import path from 'node:path';
import { holdTicks } from '../autopilot/lib/rom.mjs';
import { runRomCached } from './romcache.mjs';
import { compareSchedule, HARNESS_LINE as VBLANKS_LINE, parseLog as parseVBlanks } from './vblank_log.mjs';
import { cablePeerLine, decodeSolarSchedule, rtcFaultLine } from '../../port/agent/session.mjs';
import { compareSchedule as compareSolar, HARNESS_LINE as SOLAR_LINE, parseLog as parseSolar } from './solar_log.mjs';
import { describeSample, HEADER_BYTES, KEYS_OFFSET, MAX_SAMPLE_BYTES, project, PROJECTION, sampleSize } from './projection.mjs';

const ROM = 0x08000000;
const SCRIPT_TABLE = 0x02000438, SCRIPT_VM = 0x02000610;
const ARGUMENTS = 0x02880000; // Testbench argument scratch, outside GBA game RAM.
const GAME_STATE_PTR = 0x02000710;
const STORED_ENERGY_OFFSET = 0x618, STORED_ENERGY_BYTES = 8;
const BG_FADE_LEVEL = 0x03004da0, OBJ_FADE_LEVEL = 0x030051d4;
const FADE_LEVEL_BYTES = 8;
const SCENE_BODY_REGISTRY = 0x030025f8, SCENE_BODY_BYTES = 8;
const WARP_CIRCLE_PTR = 0x02000118, WARP_CIRCLE_LIFT = 0x368, WARP_CIRCLE_ABSENT = 255;
const RESULT_TASK_LIST = 0x03005280 + 11 * 8, RESULT_MENU_BYTES = 8;
const RESULT_UPDATE = 0x0801cf31, RESULT_DESTROY = 0x0801cf61;
const HEAD_SLOT = 0x020000d4, HEAD_UPDATE = 0x081f1b15, HEAD_DESTROY = 0x081f1bf9;
const HEAD_FOREGROUND = 0x2c0, HEAD_FOREGROUND_BYTES = 8;
const PILE_DRIVER = 0x020004a4, PILE_UPDATE = 0x0805c8d9, PILE_DESTROY = 0x0805ca21;
const PILE_SPRITE = 0x254, PILE_SPRITE_BYTES = 10;
const STAGE_ICON = 0x0200011c, STAGE_ICON_UPDATE = 0x08055d75, STAGE_ICON_DESTROY = 0x08055da1;
// Registration, display flags, reveal frame, revealed indicators and native callbacks.
const STAGE_ICON_REGIONS = [[0x3c, 1], [0x40, 1], [0x1ba, 2], [0x1c0, 4], [8, 8]];
const STAGE_ICON_BYTES = 16;
const inEwram = (addr, size) => addr >= 0x02000000 && addr + size <= 0x02040000;
const TASK_LISTS = 0x03005280, TASK_BYTES = 32;
const taskRam = task => inEwram(task, 0x18) || task >= 0x03000000 && task + 0x18 <= 0x03008000;

function observes(review, field) {
  return review && (Object.hasOwn(review.before, field) || Object.hasOwn(review.after, field));
}

function signedPairAt(bytes, offset) {
  return [bytes.readInt32LE(offset), bytes.readInt32LE(offset + 4)];
}

function stageIconAt(bytes, offset) {
  if (!bytes[offset] || (bytes[offset + 1] & 1)) return null;
  return [bytes.readUInt16LE(offset + 2), bytes.readInt32LE(offset + 4)];
}

function projectStageIcon(memory) {
  const icon = memory.getUint32(STAGE_ICON, true);
  const sample = Buffer.alloc(STAGE_ICON_BYTES);
  if (!icon) return sample;
  if (!inEwram(icon, 0x1c4) || memory.getUint32(icon + 8, true) !== STAGE_ICON_UPDATE ||
      memory.getUint32(icon + 12, true) !== STAGE_ICON_DESTROY) return null;
  let at = 0;
  for (const [offset, size] of STAGE_ICON_REGIONS) {
    sample.set(new Uint8Array(memory.buffer, icon + offset, size), at);
    at += size;
  }
  return sample;
}

function sceneBodyAt(bytes, offset) {
  return bytes[offset] ? [2, 4, 6].map(n => bytes.readInt16LE(offset + n)) : null;
}

function warpCircleLiftAt(bytes, offset) {
  const lift = bytes.readUInt8(offset);
  return lift === WARP_CIRCLE_ABSENT ? null : lift;
}

function resultMenuAt(bytes, offset) {
  return bytes[offset] ? [bytes[offset + 1], bytes[offset + 2], bytes.readUInt32LE(offset + 4)] : null;
}

function headForegroundAt(bytes, offset) {
  if (!bytes[offset]) return null;
  return [Boolean(bytes[offset + 1]), bytes.readInt16LE(offset + 2), bytes.readInt16LE(offset + 4)];
}

function projectHeadForeground(memory) {
  const head = memory.getUint32(HEAD_SLOT, true);
  const sample = Buffer.alloc(HEAD_FOREGROUND_BYTES);
  if (!head) return sample;
  if (!inEwram(head, HEAD_FOREGROUND + 0x20) || memory.getUint32(head + 8, true) !== HEAD_UPDATE ||
      memory.getUint32(head + 12, true) !== HEAD_DESTROY) return null;
  sample[0] = 1;
  sample[1] = Number(!(memory.getUint32(head + HEAD_FOREGROUND, true) & 1));
  for (let i = 0; i < 2; i++)
    sample.writeInt16LE(memory.getInt16(head + HEAD_FOREGROUND + 0x1c + i * 2, true), 2 + i * 2);
  return sample;
}

function pileDriverSpriteAt(bytes, offset) {
  return bytes[offset] ? [bytes.readUInt16LE(offset + 2),
    ...[4, 6, 8].map(n => bytes.readInt16LE(offset + n))] : null;
}

function projectPileDriverSprite(memory) {
  const panel = memory.getUint32(PILE_DRIVER, true);
  const sample = Buffer.alloc(PILE_SPRITE_BYTES);
  if (!panel) return sample;
  if (!inEwram(panel, PILE_SPRITE + 0x6a) || memory.getUint32(panel + 8, true) !== PILE_UPDATE ||
      memory.getUint32(panel + 12, true) !== PILE_DESTROY) return null;
  const sprite = panel + PILE_SPRITE;
  if (memory.getUint16(panel + 0x1a, true) || !memory.getUint16(sprite + 0x68, true) ||
      (memory.getUint32(sprite, true) & 1)) return sample;
  sample[0] = 1;
  sample.writeUInt16LE(memory.getUint16(sprite + 0x10, true), 2);
  for (let i = 0; i < 3; i++)
    sample.writeInt16LE(memory.getInt16(sprite + 0x1c + i * 2, true), 4 + i * 2);
  return sample;
}

// One stage-witness field read from port memory at one poll, in the form checkWitness
// compares (`before` supplies the scene body's id and mode). 'invalid' when the object
// is present but fails its integrity checks; 'absent' when its owner does not exist.
// Every linked task by ID: present, priority list, flags, update, destroy,
// address, and with `fields` its position (3 x s32) and health (s16)
// (tools/emu/harness.c cov_task). Null when a list is broken.
function taskCensus(memory, fields = {}) {
  const { pos = 0, width = 2, hp = 0 } = fields;
  const word = address => memory.getUint32(address, true);
  const census = new Map();
  for (let list = 0; list < 14; list++) {
    let previous = 0;
    for (let task = word(TASK_LISTS + list * 8), length = 0; task; length++) {
      // Static tasks live in IWRAM; a relinked head can keep a stale prev.
      if (length === 1024 || !taskRam(task) || previous && word(task) !== previous) return null;
      const id = memory.getUint16(task + 0x10, true);
      const sample = Buffer.alloc(TASK_BYTES);
      sample[0] = 1;
      sample[1] = list;
      sample.writeUInt16LE(memory.getUint16(task + 0x12, true), 2);
      sample.writeUInt32LE(word(task + 8), 4);
      sample.writeUInt32LE(word(task + 12), 8);
      sample.writeUInt32LE(task, 12);
      if (pos) {
        if (!taskRam(task + pos + 3 * width - 0x18)) return null;
        for (let i = 0; i < 3; i++)
          sample.writeInt32LE(width === 4 ? memory.getInt32(task + pos + 4 * i, true)
            : memory.getInt16(task + pos + 2 * i, true), 16 + 4 * i);
      }
      if (hp) sample.writeUInt16LE(memory.getUint16(task + hp, true), 28);
      census.set(id, census.has(id) ? null : sample);
      previous = task;
      task = word(task + 4);
    }
  }
  return census;
}

function censusSample(census, id) {
  const sample = census?.get(id);
  return sample === undefined ? Buffer.alloc(TASK_BYTES) : sample;
}

export function describeTask(bytes, offset = 0) {
  if (!bytes[offset]) return { present: 0 };
  return { present: 1, list: bytes[offset + 1], flags: bytes.readUInt16LE(offset + 2),
    update: bytes.readUInt32LE(offset + 4), destroy: bytes.readUInt32LE(offset + 8),
    address: bytes.readUInt32LE(offset + 12),
    position: [16, 20, 24].map(n => bytes.readInt32LE(offset + n)), hp: bytes.readInt16LE(offset + 28) };
}

export function witnessValue(memory, key, before = {}) {
  if (key === 'storedEnergy') {
    const state = memory.getUint32(GAME_STATE_PTR, true);
    if (!inEwram(state, STORED_ENERGY_OFFSET + STORED_ENERGY_BYTES)) return 'absent';
    return [memory.getInt32(state + STORED_ENERGY_OFFSET, true), memory.getInt32(state + STORED_ENERGY_OFFSET + 4, true)];
  }
  if (key === 'warpCircleLift') {
    const circle = memory.getUint32(WARP_CIRCLE_PTR, true);
    if (!circle) return null;
    return inEwram(circle, WARP_CIRCLE_LIFT + 1) ? memory.getUint8(circle + WARP_CIRCLE_LIFT) : 'invalid';
  }
  const project = { stageIcon: [projectStageIcon, stageIconAt], headForeground: [projectHeadForeground, headForegroundAt],
    pileDriverSprite: [projectPileDriverSprite, pileDriverSpriteAt] }[key];
  if (project) {
    const sample = project[0](memory);
    return sample ? project[1](sample, 0) : 'invalid';
  }
  if (key === 'sceneBody') {
    const [id, mode] = before.sceneBody;
    if (!inEwram(memory.getUint32(SCENE_BODY_REGISTRY, true), 0x20)) return 'absent';
    const sample = projectSceneBody(memory, [id, mode]);
    return sample ? [id, mode, sceneBodyAt(sample, 0)] : 'invalid';
  }
  throw new Error(`Unknown witness field ${key}`);
}

// Follow priority list 11 in scheduler order. Both engines store the original
// Thumb callbacks in the task header. Exact callback identity selects this menu.
function projectResultMenu(memory) {
  const word = a => memory.getUint32(a, true);
  const sample = Buffer.alloc(RESULT_MENU_BYTES);
  let previous = 0, length = 0;
  for (let task = word(RESULT_TASK_LIST); task; task = word(task + 4)) {
    if (++length > 512 || !inEwram(task, 0x18) || word(task) !== previous) return null;
    if (word(task + 8) === RESULT_UPDATE && word(task + 12) === RESULT_DESTROY &&
        !(memory.getUint16(task + 0x12, true) & 1)) {
      if (sample[0] || !inEwram(task, 0xbc)) return null;
      sample[0] = 1;
      sample[1] = memory.getUint8(task + 0xba);
      sample[2] = memory.getUint8(task + 0xbb);
      sample.writeUInt32LE(word(task + 0x3c), 4);
    }
    previous = task;
  }
  return sample;
}

// Mirrors cov_body in the ROM harness. The selected body can be absent
// when the registry is present and intact.
function projectSceneBody(memory, [id, mode]) {
  const word = a => memory.getUint32(a, true);
  const registry = word(SCENE_BODY_REGISTRY);
  if (!inEwram(registry, 0x20)) return null;
  const sample = Buffer.alloc(SCENE_BODY_BYTES);
  let previous = 0, length = 0;
  for (let body = word(registry + 0x18); body; body = word(body + 0x44)) {
    if (++length > 256 || !inEwram(body, 0x48) || word(body + 0x40) !== previous) return null;
    if (word(body) === id && memory.getUint8(body + 8) === mode) {
      if (sample[0]) return null;
      sample[0] = 1;
      for (let i = 0; i < 3; i++) sample.writeInt16LE(memory.getInt16(body + 0xc + i * 2, true), 2 + i * 2);
    }
    previous = body;
  }
  return previous === word(registry + 0x1c) ? sample : null;
}

function dispatchProcedure(session, memory, { afterTick, procedure, args = [] }) {
  const word = address => memory.getUint32(address, true);
  const table = word(SCRIPT_TABLE), count = word(SCRIPT_TABLE + 4), body = word(SCRIPT_TABLE + 8);
  const game = word(GAME_STATE_PTR);
  const inRom = (addr, size) => addr >= ROM && addr + size <= ROM + 0x1000000;
  if (!Number.isInteger(procedure) || procedure < 1 || procedure > count || count > 65535 ||
      (table & 3) || !inRom(table, count * 4) || !inRom(body, 1) ||
      !inEwram(game, 0x5a8))
    throw new Error(`Procedure ${procedure} unavailable at scheduler entry`);
  const packet = body + (word(table + (procedure - 1) * 4) & 0xffffff);
  if (!inRom(packet, 1)) throw new Error(`Procedure ${procedure} has an invalid packet`);
  const scene = word(game + 0x5a4);
  const cursor = word(SCRIPT_VM), previousResult = word(SCRIPT_VM + 4);
  const keywordSp = word(SCRIPT_VM + 8), argSp = word(SCRIPT_VM + 0x6c);
  const scratch = new Uint8Array(memory.buffer, ARGUMENTS, (2 + args.length) * 4);
  const saved = scratch.slice();
  const argumentPointer = args.length ? ARGUMENTS : 0;
  const write = (address, value) => memory.setUint32(address, value, true);
  if (argumentPointer) {
    write(ARGUMENTS, args.length);
    write(ARGUMENTS + 4, ARGUMENTS + 8);
    args.forEach((value, i) => write(ARGUMENTS + 8 + 4 * i, value));
  }
  const calls = [];
  let entries = 0, returns = 0, result, observedArgs;
  const g = session.g;
  const enter = g.on('Script_Call', ([id, pointer]) => {
    calls.push(id);
    if (id !== procedure) return;
    entries++;
    if (pointer === argumentPointer && (!pointer ||
        (word(pointer) === args.length && word(pointer + 4) === pointer + 8)))
      observedArgs = args.map((_, i) => memory.getInt32(pointer + 8 + 4 * i, true));
  });
  const exit = g.on('Script_Call', ([value]) => {
    if (calls.pop() === procedure) {
      returns++;
      result = value | 0;
    }
  }, { exit: true });
  try {
    const returned = g.fn.Script_Call(procedure, argumentPointer);
    if (entries !== 1 || returns !== 1 || returned !== result || calls.length ||
        !observedArgs || observedArgs.some((word, i) => word !== args[i]) ||
        word(SCRIPT_VM + 8) !== keywordSp || word(SCRIPT_VM + 0x6c) !== argSp)
      throw new Error(`Procedure ${procedure} failed to return with the staged arguments and VM stacks intact`);
    return { afterTick, procedure, scene, table, count, body, packet, scheduler: 1, entries, result, args: observedArgs };
  } finally {
    g.off(exit);
    g.off(enter);
    write(SCRIPT_VM, cursor);
    write(SCRIPT_VM + 4, previousResult);
    scratch.set(saved);
  }
}

// A synthesized GCL block is written to the same EWRAM bytes on both engines
// and run by the original Script_RunBlock(block, 0) at a scheduler entry.
// The region between gRandomTable (0203B400 + 0x800) and gGameStateStorage
// (0203C400) has no ROM reference; tools/emu/harness.c covblock checks it
// is still zero before the first block is written.
export const STAGE_BLOCKS = 0x0203bc00, STAGE_BLOCKS_END = 0x0203c400;

export function validBlock({ address, bytes }) {
  return Number.isInteger(address) && !(address & 3) && address >= STAGE_BLOCKS &&
    typeof bytes === 'string' && /^([0-9a-f]{2})+$/.test(bytes) &&
    address + bytes.length / 2 <= STAGE_BLOCKS_END;
}

function dispatchBlock(session, memory, command) {
  const { afterTick, address, bytes } = command;
  if (!validBlock(command)) throw new Error('A staged block needs a 4-aligned address and hex bytes inside the stage region');
  const word = a => memory.getUint32(a, true);
  const game = word(GAME_STATE_PTR);
  if (!inEwram(game, 0x5a8)) throw new Error('Staged block: no game state at scheduler entry');
  const data = Buffer.from(bytes, 'hex');
  const target = new Uint8Array(memory.buffer, address, data.length);
  // Matches the harness: blocks never overlap, and their bytes start zero.
  if (target.some(byte => byte)) throw new Error(`Staged block region ${address.toString(16)} is not clear`);
  const scene = word(game + 0x5a4);
  const cursor = word(SCRIPT_VM), previousResult = word(SCRIPT_VM + 4);
  const keywordSp = word(SCRIPT_VM + 8), argSp = word(SCRIPT_VM + 0x6c);
  target.set(data);
  const g = session.g;
  let entries = 0;
  const enter = g.on('Script_RunBlock', ([block, args]) => {
    if (block === address && !args) entries++;
  });
  try {
    const result = g.fn.Script_RunBlock(address, 0) | 0;
    if (entries !== 1 || word(SCRIPT_VM + 8) !== keywordSp || word(SCRIPT_VM + 0x6c) !== argSp)
      throw new Error(`Staged block at ${address.toString(16)} failed to return with the VM stacks intact`);
    return { afterTick, op: 'runblock', address, length: data.length, scene, entries, result };
  } finally {
    g.off(enter);
    memory.setUint32(SCRIPT_VM, cursor, true);
    memory.setUint32(SCRIPT_VM + 4, previousResult, true);
  }
}

function dispatch(session, memory, command) {
  return command.op === 'runblock' ? dispatchBlock(session, memory, command)
    : dispatchProcedure(session, memory, command);
}

// options.tasks keeps each poll's task census so that `watchTask` can observe
// a task from the poll before the block that created it; options.watch
// observes a known task ID from a given poll (the command-omitted control).
export function monitor(session, functions, maxPolls, blocks, commands = [], outcome, review, options = {}) {
  session.setCoverage(true, { firstTicks: true });
  let samples = Buffer.alloc(Math.min(maxPolls, 2048) * HEADER_BYTES), used = 0;
  const frames = [], scenes = new Map();
  const memory = new DataView(session.memory.buffer);
  const input = session.g.addr('Input_UpdatePadStates') & ~1;
  let applied = 0, executing = false, error;
  // The first scheduler entry after each poll, for commands staged at run time.
  let schedulerPoll = -1, pollPending = false;
  const staged = [];
  const gauge = observes(review, 'storedEnergy') ? [] : undefined;
  const fade = observes(review, 'fadeLevels') ? [] : undefined;
  const icons = observes(review, 'stageIcon') ? [] : undefined;
  const bodies = review?.before.sceneBody ? [] : undefined;
  const warp = observes(review, 'warpCircleLift') ? [] : undefined;
  const resultMenu = observes(review, 'resultMenu') ? [] : undefined;
  const head = observes(review, 'headForeground') ? [] : undefined;
  const pileSprite = observes(review, 'pileDriverSprite') ? [] : undefined;
  let taskWatch = options.watch ? { ...options.watch, samples: [] } : null;
  let lastCensus = null;
  session.g.on('TaskSystem_RunFrame', () => {
    schedulerPoll = pollPending ? frames.length : -1;
    pollPending = false;
    while (!error && applied < commands.length && commands[applied].afterTick < frames.length) {
      const { afterTick } = commands[applied];
      if (executing || afterTick + 1 !== frames.length) {
        error = `Missed scheduler boundary after poll ${afterTick}`;
        break;
      }
      executing = true;
      try {
        staged.push(dispatch(session, memory, commands[applied]));
        applied++;
      } catch (failure) {
        error = failure.message;
      } finally {
        executing = false;
      }
    }
  });
  session.g.on(input, () => {
    outcome?.capture(memory, frames.length);
    if (executing) error = 'A staged procedure crossed an input boundary';
    if (used + MAX_SAMPLE_BYTES > samples.length) {
      const larger = Buffer.alloc(Math.max(used + MAX_SAMPLE_BYTES, samples.length * 2));
      samples.copy(larger, 0, 0, used);
      samples = larger;
    }
    const sample = samples.subarray(used, used + MAX_SAMPLE_BYTES);
    const size = project(memory, sample);
    if (size) {
      used += size;
      const scene = sample.readUInt32LE();
      if (scene && !scenes.has(scene)) scenes.set(scene, frames.length);
    } else {
      error ??= `Invalid live projection at input poll ${frames.length}`;
    }
    if (review && frames.length >= review.beforeTick && frames.length <= review.closeTick) {
      if (gauge) {
        const state = memory.getUint32(GAME_STATE_PTR, true);
        if (!(sample[18] & 1) || !inEwram(state, STORED_ENERGY_OFFSET + STORED_ENERGY_BYTES))
          error ??= `Missing stored energy gauge at input poll ${frames.length}`;
        else gauge.push(Buffer.from(new Uint8Array(memory.buffer, state + STORED_ENERGY_OFFSET, STORED_ENERGY_BYTES)));
      }
      if (fade) {
        const levels = Buffer.alloc(FADE_LEVEL_BYTES);
        levels.writeInt32LE(memory.getInt32(BG_FADE_LEVEL, true), 0);
        levels.writeInt32LE(memory.getInt32(OBJ_FADE_LEVEL, true), 4);
        fade.push(levels);
      }
      if (icons) {
        const icon = projectStageIcon(memory);
        if (icon) icons.push(icon);
        else error ??= `Invalid stage icon projection at input poll ${frames.length}`;
      }
      if (bodies) {
        const body = projectSceneBody(memory, review.before.sceneBody);
        if (body) bodies.push(body);
        else error ??= `Invalid or ambiguous scene body projection at input poll ${frames.length}`;
      }
      if (warp) {
        const circle = memory.getUint32(WARP_CIRCLE_PTR, true);
        if (!circle) warp.push(WARP_CIRCLE_ABSENT);
        else if (inEwram(circle, WARP_CIRCLE_LIFT + 1) && memory.getUint8(circle + WARP_CIRCLE_LIFT) <= 24)
          warp.push(memory.getUint8(circle + WARP_CIRCLE_LIFT));
        else error ??= `Invalid Warp Circle lift at input poll ${frames.length}`;
      }
      if (resultMenu) {
        const menu = projectResultMenu(memory);
        if (menu) resultMenu.push(menu);
        else error ??= `Invalid or ambiguous Result Menu projection at input poll ${frames.length}`;
      }
      if (head) {
        const foreground = projectHeadForeground(memory);
        if (foreground) head.push(foreground);
        else error ??= `Invalid Vanargand Head projection at input poll ${frames.length}`;
      }
      if (pileSprite) {
        const sprite = projectPileDriverSprite(memory);
        if (sprite) pileSprite.push(sprite);
        else error ??= `Invalid Pile Driver projection at input poll ${frames.length}`;
      }
    }
    const tick = frames.length;
    if (options.tasks && !taskWatch) lastCensus = taskCensus(memory);
    if (taskWatch && tick >= taskWatch.first) {
      const census = taskCensus(memory, taskWatch.fields);
      const task = census && censusSample(census, taskWatch.id);
      if (task) taskWatch.samples.push(task);
      else error ??= `Invalid task lists or duplicate task ID at input poll ${tick}`;
    }
    frames.push(session.frame);
    pollPending = true;
    schedulerPoll = -1;
    session.setCoverageTick(frames.length);
  });
  return {
    get dispatching() { return executing; },
    // Observe the task with this ID from the poll before the current block on.
    // `fields` names the position and health offsets within the task.
    watchTask(id, fields = {}) {
      if (taskWatch || !options.tasks || !frames.length) throw new Error('Task watch needs options.tasks, once');
      // The block has not run at that poll: the ID must be free (its fields
      // unread). Otherwise nothing is watched; the interval itself stands.
      const before = lastCensus && censusSample(lastCensus, id);
      const refused = !before ? `invalid task lists at input poll ${frames.length - 1}`
        : before[0] ? `a task with ID ${id} exists before the block` : null;
      if (refused) return refused;
      taskWatch = { id, fields, first: frames.length - 1, samples: [before] };
      return null;
    },
    // Stage a block now, from a hook on the first scheduler entry after a poll.
    // The command joins the list the ROM replays, with the observed poll.
    stage(command) {
      if (error) throw new Error(error);
      if (executing || !frames.length || schedulerPoll !== frames.length || applied !== commands.length)
        throw new Error('A staged command must run at the first scheduler entry after an input poll');
      const entry = { afterTick: frames.length - 1, ...command };
      executing = true;
      try {
        const proof = dispatch(session, memory, entry);
        commands.push(entry);
        staged.push(proof);
        applied++;
        return proof;
      } finally {
        executing = false;
      }
    },
    observations() {
      return { input, frames, samples: samples.subarray(0, used),
        applied, staged, commands, error, gauge: gauge && Buffer.concat(gauge), fade: fade && Buffer.concat(fade),
        bodies: bodies && Buffer.concat(bodies), icons: icons && Buffer.concat(icons),
        warp: warp && Buffer.from(warp), resultMenu: resultMenu && Buffer.concat(resultMenu),
        head: head && Buffer.concat(head), pileSprite: pileSprite && Buffer.concat(pileSprite),
        task: taskWatch && { id: taskWatch.id, first: taskWatch.first, fields: taskWatch.fields ?? {},
          samples: Buffer.concat(taskWatch.samples) } };
    },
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

function reject(status, reason, details = {}) {
  return { projection: PROJECTION, status, through: -1, reason, ...details };
}

export function validatePort(observations, keys, commands, completed) {
  const { samples, frames, error, applied } = observations;
  if (!completed || error) return reject('incomplete', error ?? 'Port playback did not complete');
  if (keys.length < 2 || frames.length !== keys.length)
    return reject('incomplete', `Expected ${keys.length} complete polls, observed ${frames.length}`);
  if (applied !== commands.length) return reject('incomplete', 'A staged command did not run');
  let offset = 0;
  for (let tick = 0; tick < keys.length; tick++) {
    const size = sampleSize(samples, offset);
    if (!size) return reject('incomplete', `Missing port observation at input poll ${tick}`);
    const actual = samples.readUInt16LE(offset + KEYS_OFFSET);
    if (actual !== keys[tick])
      return reject('different', 'Port input disagreed with the recipe',
        { tick, frame: frames[tick], changes: { keys: { port: actual, expected: keys[tick] } } });
    offset += size;
  }
  if (offset !== samples.length) return reject('incomplete', 'Extra bytes after the final port observation');
  return null;
}

export function validateRom(observations, romSamples, footer, polls, stageCount) {
  const { frames, samples } = observations;
  if (!footer || footer.polls > polls)
    return reject('incomplete', 'Missing ROM observations or staged commands');
  if (footer.status === 'different' && footer.polls > 0) {
    const tick = footer.polls - 1;
    let start = 0;
    for (let earlier = 0; earlier < tick; earlier++) {
      const size = sampleSize(samples, start);
      if (!size) return reject('incomplete', 'Missing observations before the divergent poll');
      start += size;
    }
    const portSize = sampleSize(samples, start), romSize = sampleSize(romSamples, start);
    if (!portSize || !romSize || start + romSize !== romSamples.length ||
        !samples.subarray(0, start).equals(romSamples.subarray(0, start)))
      return reject('incomplete', 'Missing or inconsistent ROM observations');
    const port = describeSample(samples.subarray(start, start + portSize));
    const rom = describeSample(romSamples.subarray(start, start + romSize));
    const changes = Object.fromEntries(Object.keys(port).filter(key => JSON.stringify(port[key]) !== JSON.stringify(rom[key]))
      .map(key => [key, { port: port[key], rom: rom[key] }]));
    return reject('different', 'Projection differs', { tick, frame: frames[tick], changes });
  }
  if (footer.status !== 'complete' || footer.polls !== polls || footer.commands !== stageCount ||
      samples.length !== romSamples.length || !samples.equals(romSamples))
    return reject('incomplete', 'ROM interval did not complete with every observation equal');
  return { projection: PROJECTION, status: 'match', through: polls - 1 };
}

const observationPresence = { scene: 1, story: 2, life: 1, playerLife: 4, position: 4 };

// Reviewed outcomes read from the projection stream itself. A bank recipe's
// `expectedOutcome` lists projection fields at chosen polls; an `outcome` with
// observer `portcov-v3` names a boss or room actor by type (and ID) with its HP.
// The last entry must be the closing poll. Each engine's own stream is read.
const EXPECTED_FIELDS = new Set(['scene', 'story', 'life', 'playerLife', 'position', 'keys', 'presence', 'actors']);
const ACTOR_OUTCOME_FIELDS = new Set(['scene', 'playerLife', 'position', 'boss', 'roomActor']);

function canonical(value) {
  if (Array.isArray(value)) return value.map(canonical);
  if (value && typeof value === 'object')
    return Object.fromEntries(Object.keys(value).sort().map(key => [key, canonical(value[key])]));
  return value;
}
const same = (a, b) => JSON.stringify(canonical(a)) === JSON.stringify(canonical(b));

function validateList(list, polls, allowed, label) {
  if (!Array.isArray(list) || list.length < 2) return `${label} needs pre- and postconditions`;
  let previous = -1;
  for (const { tick, ...fields } of list) {
    if (!Number.isSafeInteger(tick) || tick <= previous || tick >= polls)
      return `${label} polls must increase within the recording`;
    if (!Object.keys(fields).length || Object.keys(fields).some(key => !allowed.has(key)))
      return `${label} at poll ${tick} needs documented projection fields`;
    previous = tick;
  }
  return previous === polls - 1 ? null : `${label} must check the closing input poll`;
}

export function validateExpectedOutcome(list, polls) {
  return validateList(list, polls, EXPECTED_FIELDS, 'expectedOutcome');
}

export function validateActorOutcome(list, polls) {
  const invalid = validateList(list, polls, ACTOR_OUTCOME_FIELDS, 'portcov-v3 outcome');
  if (invalid) return invalid;
  for (const { tick, boss, roomActor } of list) {
    const target = boss ?? roomActor;
    if (Boolean(boss) === Boolean(roomActor) || !Number.isSafeInteger(target.type) ||
        (roomActor && !Number.isSafeInteger(roomActor.id)) ||
        (target.absent && (target.hp !== undefined || target.partHp !== undefined)))
      return `portcov-v3 outcome at poll ${tick} must identify one boss or room actor`;
  }
  return null;
}

function expectedMismatch(seen, { tick: _, ...fields }) {
  for (const [field, value] of Object.entries(fields))
    if (!same(seen[field], value)) return [field, value, seen[field]];
  return null;
}

// Mirrors check-projection-outcome.mjs.
function actorMismatch(seen, { scene, playerLife, position, boss, roomActor }) {
  if (!(seen.presence & 1)) return ['presence', 'game state', seen.presence];
  if (seen.scene !== scene) return ['scene', scene, seen.scene];
  const life = seen.presence & 4 ? seen.playerLife : null;
  if (life !== playerLife) return ['playerLife', playerLife, life];
  if (position && !same(seen.position, position)) return ['position', position, seen.position];
  const target = boss ?? roomActor, family = boss ? 'boss' : 'room';
  const actors = seen.actors.filter(actor => actor.family === family && actor.type === target.type &&
    (boss || actor.id === target.id));
  if (target.absent) return actors.length ? [family, 'absent', actors.length] : null;
  if (actors.length !== 1) return [family, 'one actor', actors.length];
  if (actors[0].hp !== target.hp) return [`${family}.hp`, target.hp, actors[0].hp];
  if (target.partHp && !same(actors[0].partHp, target.partHp)) return [`${family}.partHp`, target.partHp, actors[0].partHp];
  return null;
}

function checkProjectionOutcome(engine, samples, list, polls, name, mismatch) {
  let offset = 0, next = 0;
  for (let tick = 0; tick < polls && next < list.length; tick++) {
    const size = sampleSize(samples, offset);
    if (!size) return reject('incomplete', `${engine}: missing observation at poll ${tick}`);
    if (tick === list[next].tick) {
      const failed = mismatch(describeSample(samples.subarray(offset, offset + size)), list[next++]);
      if (failed) {
        const [field, expected, observed] = failed;
        return { projection: PROJECTION, status: 'outcome-failed', through: -1, outcome: name,
          engine, tick, field, expected, observed: observed ?? null };
      }
    }
    offset += size;
  }
  return null;
}

function checkWitness(observations, { beforeTick, closeTick, before, after }) {
  const { samples, frames, gauge, fade, icons, bodies, warp, resultMenu, head, pileSprite } = observations;
  const outcome = {};
  if (closeTick !== frames.length - 1) throw new Error(`Expected closing poll ${closeTick}, got ${frames.length - 1}`);
  for (const [phase, tick, expected] of [['before', beforeTick, before], ['after', closeTick, after]]) {
    if (tick < 0 || tick >= frames.length) throw new Error(`Missing ${phase} outcome poll ${tick}`);
    let start = 0;
    for (let earlier = 0; earlier < tick; earlier++) start += sampleSize(samples, start);
    const sample = describeSample(samples.subarray(start, start + sampleSize(samples, start)));
    outcome[phase] = { tick };
    for (const [key, value] of Object.entries(expected)) {
      let actual;
      if (key === 'storedEnergy') actual = signedPairAt(gauge, (tick - beforeTick) * STORED_ENERGY_BYTES);
      else if (key === 'fadeLevels') actual = signedPairAt(fade, (tick - beforeTick) * FADE_LEVEL_BYTES);
      else if (key === 'stageIcon') actual = stageIconAt(icons, (tick - beforeTick) * STAGE_ICON_BYTES);
      else if (key === 'warpCircleLift') actual = warpCircleLiftAt(warp, tick - beforeTick);
      else if (key === 'resultMenu') actual = resultMenuAt(resultMenu, (tick - beforeTick) * RESULT_MENU_BYTES);
      else if (key === 'headForeground') actual = headForegroundAt(head, (tick - beforeTick) * HEAD_FOREGROUND_BYTES);
      else if (key === 'pileDriverSprite') actual = pileDriverSpriteAt(pileSprite, (tick - beforeTick) * PILE_SPRITE_BYTES);
      else if (key === 'sceneBody') {
        const [id, mode] = before.sceneBody;
        actual = [id, mode, sceneBodyAt(bodies, (tick - beforeTick) * SCENE_BODY_BYTES)];
      } else actual = sample.presence & observationPresence[key] ? sample[key] : 'absent';
      if (JSON.stringify(actual) !== JSON.stringify(value))
        throw new Error(`${phase} outcome at poll ${tick}: expected ${key}=${value}, got ${actual}`);
      outcome[phase][key] = actual;
    }
  }
  return outcome;
}

export function scriptFor({ ticks, time, clock, rtcFault, cablePeer, vblanks, solarIrqs, solar, solarLog, outcome, review, taskWatch }, commands, input, keys, mode) {
  // A recipe with "clock": "running" runs the RTC from `time` with emulated time on both engines.
  // One with "vblanks" (recorded lag VBlanks, tools/portcov/vblanks.mjs) has the ROM record them again.
  const lines = ['trace off', `${clock === 'running' ? 'rtcrun' : 'rtc'} ${Math.floor(Date.parse(time) / 1000)}`,
    ...(cablePeer === undefined ? [] : [cablePeerLine(cablePeer)]),
    ...(rtcFault ? [rtcFaultLine(rtcFault)] : []), `lux ${solar}`,
    `fasttick ${input.toString(16)}`, ...(vblanks ? [VBLANKS_LINE] : []), ...(solarIrqs ? [SOLAR_LINE] : []),
    `${PROJECTION} ${keys.length} ${mode}`,
    ...commands.map(({ afterTick, op, procedure, args = [], address, bytes }) => (op === 'runblock'
      ? ['covblock', afterTick, address.toString(16), bytes] : ['covcall', afterTick, procedure, ...args]).join(' '))];
  if (outcome && mode === 'trace') lines.push(outcome.command);
  const regions = [];
  if (observes(review, 'storedEnergy'))
    regions.push(`${GAME_STATE_PTR.toString(16)}+${STORED_ENERGY_OFFSET.toString(16)}:${STORED_ENERGY_BYTES}`);
  if (observes(review, 'fadeLevels'))
    regions.push(`${BG_FADE_LEVEL.toString(16)}:4`, `${OBJ_FADE_LEVEL.toString(16)}:4`);
  if (observes(review, 'stageIcon'))
    regions.push(...STAGE_ICON_REGIONS.map(([offset, size]) =>
      `${STAGE_ICON.toString(16)}+${offset.toString(16)}:${size}`));
  if (regions.length)
    lines.push(`tickdump values ${review.beforeTick}:${review.closeTick + 1} ${regions.join(',')}`);
  if (review?.before.sceneBody) {
    const [id, mode] = review.before.sceneBody;
    lines.push(`covbody ${review.beforeTick} ${review.closeTick} ${id} ${mode}`);
  }
  if (observes(review, 'warpCircleLift'))
    lines.push(`covwarp ${review.beforeTick} ${review.closeTick}`);
  if (observes(review, 'resultMenu'))
    lines.push(`covresult ${review.beforeTick} ${review.closeTick}`);
  if (observes(review, 'headForeground'))
    lines.push(`covhead ${review.beforeTick} ${review.closeTick}`);
  if (observes(review, 'pileDriverSprite'))
    lines.push(`covpile ${review.beforeTick} ${review.closeTick}`);
  if (taskWatch) {
    const { pos = 0, width = 2, hp = 0 } = taskWatch.fields ?? {};
    lines.push(`covtask ${taskWatch.first} ${keys.length - 1} ${taskWatch.id} ${pos.toString(16)} ${width} ${hp.toString(16)}`);
  }
  let start = 0;
  for (const [frame, value] of solarLog) {
    let stop = start;
    while (stop < keys.length && ticks[stop] < frame) stop++;
    if (stop === keys.length) break;
    lines.push(...holdTicks(keys.slice(start, stop)), `lux ${value}`);
    start = stop;
  }
  return [...lines, ...holdTicks(keys.slice(start)), ''].join('\n');
}

function romProjection(observations, replay, commands, keys, out, timeout, mode) {
  fs.mkdirSync(out, { recursive: true });
  const script = path.join(out, 'harness.txt');
  const dump = path.join(out, `${PROJECTION}.bin`);
  fs.rmSync(dump, { force: true });
  fs.rmSync(path.join(out, 'staged-task.bin'), { force: true });
  if (mode === 'trace') replay.outcome?.clearRom(out);
  fs.writeFileSync(path.join(out, 'portcov-expected.bin'), observations.samples);
  fs.writeFileSync(script, scriptFor(replay, commands, observations.input, keys, mode));
  try {
    runRomCached(script, out, { save: replay.save, render: false, timeout, coverage: mode === 'trace' ? 'exec' : false });
    const log = fs.readFileSync(path.join(out, 'harness.log'), 'utf8');
    const match = new RegExp(`^${PROJECTION} (\\w+) (\\d+) (\\d+)$`, 'm').exec(log);
    const footer = match && { status: match[1], polls: Number(match[2]), commands: Number(match[3]) };
    const samples = fs.readFileSync(dump);
    let result = validateRom(observations, samples, footer, keys.length, commands.length);
    if (replay.vblanks) {
      // The replayed lag VBlanks must be the ROM's own, measured again in this run.
      const log = parseVBlanks(fs.readFileSync(path.join(out, 'vblanks.tsv'), 'utf8'));
      const differs = compareSchedule(replay.vblanks.waits, log);
      if (differs) return reject('different', differs);
      const { lag } = replay;
      if (lag?.ahead || lag?.stalled)
        return reject('different', `The port could not follow the VBlank schedule (${JSON.stringify(lag)})`);
      result = { ...result, vblanks: { pairs: replay.vblanks.waits.length, extra: lag?.extra ?? 0 } };
    }
    if (replay.solarIrqs) {
      // The replayed solar interrupts must be the ROM's own, measured again in this run.
      const log = parseSolar(fs.readFileSync(path.join(out, 'solarirqs.tsv'), 'utf8'));
      const prefix = Boolean(replay.solarPrefix);
      const differs = compareSolar(replay.solarIrqs, log, { prefix });
      if (differs) return reject('different', differs);
      const stats = replay.solarStats;
      if (!stats || stats.ahead || stats.stalled || stats.overrun || stats.nestMissed)
        return reject('different', `The port could not follow the solar interrupt schedule (${JSON.stringify(stats)})`);
      // Running short: a port that makes fewer solar calls than the ROM reaches each next sync
      // early and never runs ahead; the syncs it leaves unused are the evidence.
      const schedule = decodeSolarSchedule(replay.solarIrqs);
      const total = schedule.syncs.reduce((sum, d) => sum + d, 0);
      const nests = (schedule.nested ?? []).filter(([n]) => n < total).length;
      // A depth-0 nest at the end count interrupts the solar function entered at the last sync
      // (after K of its data accesses), which the port runs, so it may deliver it too
      // (nidhoggr-form-two-effects: 32298 of 32298 handler calls, the 45th nest at depth 0).
      const tail = (schedule.nested ?? []).filter(([n, , , depth = 1]) => n === total && depth === 0).length;
      const delivered = stats.nested + stats.nestMissed;
      if (!prefix && (stats.syncs !== schedule.syncs.length || delivered < nests || delivered > nests + tail))
        return reject('different', `The port ended with unused solar syncs or nested calls (${stats.syncs} of ` +
          `${schedule.syncs.length} syncs, ${stats.nested + stats.nestMissed} of ${nests} nested calls)`);
      result = { ...result, solarIrqs: { syncs: decodeSolarSchedule(replay.solarIrqs).syncs.length, driven: stats.driven } };
    }
    if (result.status !== 'match') return result;
    const values = [
      [observations.gauge, 'storedEnergy', STORED_ENERGY_BYTES, signedPairAt],
      [observations.fade, 'fadeLevels', FADE_LEVEL_BYTES, signedPairAt],
      [observations.icons, 'stageIcon', STAGE_ICON_BYTES, stageIconAt],
    ].filter(([bytes]) => bytes);
    const stride = values.reduce((size, [, , bytes]) => size + bytes, 0);
    let column = 0;
    const supplemental = values.map(([bytes, field, size, describe]) => {
      const measurement = [bytes, 'values.bin', field, size, describe, stride, column];
      column += size;
      return measurement;
    });
    supplemental.push(
      [observations.bodies, 'scene-body.bin', 'sceneBody', SCENE_BODY_BYTES, sceneBodyAt],
      [observations.warp, 'warp-circle-lift.bin', 'warpCircleLift', 1, warpCircleLiftAt],
      [observations.resultMenu, 'result-menu.bin', 'resultMenu', RESULT_MENU_BYTES, resultMenuAt],
      [observations.head, 'head-foreground.bin', 'headForeground', HEAD_FOREGROUND_BYTES, headForegroundAt],
      [observations.pileSprite, 'pile-driver-sprite.bin', 'pileDriverSprite', PILE_SPRITE_BYTES, pileDriverSpriteAt],
    );
    if (replay.taskWatch) {
      const { task } = observations;
      if (!task || task.id !== replay.taskWatch.id || task.first !== replay.taskWatch.first ||
          JSON.stringify(task.fields ?? {}) !== JSON.stringify(replay.taskWatch.fields ?? {}) ||
          task.samples.length !== (keys.length - task.first) * TASK_BYTES)
        return reject('incomplete', 'Missing port task observations');
      supplemental.push([task.samples, 'staged-task.bin', 'stagedTask', TASK_BYTES, describeTask, TASK_BYTES, 0,
        task.first]);
    }
    for (const [bytes, filename, field, size, describe, rowSize = size, rowOffset = 0,
      firstTick = replay.review?.beforeTick] of supplemental) {
      if (!bytes) continue;
      const observed = fs.readFileSync(path.join(out, filename));
      const rows = bytes.length / size;
      if (observed.length !== rows * rowSize) return reject('incomplete', `Missing ${field} observations`);
      for (let row = 0; row < rows; row++) {
        const offset = row * size, romOffset = row * rowSize + rowOffset;
        if (bytes.subarray(offset, offset + size).equals(observed.subarray(romOffset, romOffset + size))) continue;
        const tick = firstTick + row;
        return reject('different', `${field} differs`, { tick, frame: observations.frames[tick],
          changes: { [field]: { port: describe(bytes, offset), rom: describe(observed, romOffset) } } });
      }
    }
    if (!commands.length) return result;
    const staged = [...log.matchAll(/^cov(call|block)-return ([\d -]+)$/gm)].map(([, kind, row]) => {
      if (kind === 'block') {
        const [afterTick, address, length, scene, entries, result] = row.split(' ').map(Number);
        return { afterTick, op: 'runblock', address, length, scene, entries, result };
      }
      const [afterTick, procedure, scene, table, count, body, packet, scheduler, entries, result, ...args] =
        row.split(' ').map(Number);
      return { afterTick, procedure, scene, table, count, body, packet, scheduler, entries, result, args };
    });
    if (JSON.stringify(staged) !== JSON.stringify(observations.staged))
      return reject('different', 'Scheduler dispatch proof differs', { port: observations.staged, rom: staged });
    return { ...result, staged };
  } catch (failure) {
    return reject('error', failure.message);
  }
}

export function verifyStrict(observations, replay, entries, coverage, completed, out, timeout) {
  const commands = replay.commands ?? [];
  const expected = replay.expected ?? replay.ticks.map(f => replay.movie[f] ?? 0);
  const invalid = validatePort(observations, expected, commands, completed);
  if (invalid) return invalid;
  let witness;
  if (replay.review) {
    // The harness keeps one tick dump, which the movie outcome already uses.
    if (replay.outcome && ['storedEnergy', 'fadeLevels', 'stageIcon'].some(field => observes(replay.review, field)))
      return reject('error', 'A movie outcome cannot be combined with a stage witness memory field');
    try {
      witness = checkWitness(observations, replay.review);
      if (commands.length && observations.staged[0]?.scene !== replay.review.before.scene)
        throw new Error('Scheduler scene differs from the declared home scene');
    } catch (failure) {
      return reject('different', failure.message);
    }
  }
  // The command-omitted control only witnesses an outcome. It takes the fast
  // frame loop and contributes no coverage.
  if (replay.controlOnly) {
    const check = romProjection(observations, replay, commands, expected, path.join(out, 'rom-check'), timeout, 'check');
    return check.status === 'match' ? { ...check, witness } : check;
  }
  // The trace checks the projection online, so a divergent movie stops at
  // its first bad poll and a passing movie needs only one ROM run.
  const romOut = path.join(out, 'rom');
  const result = romProjection(observations, replay, commands, expected, romOut, timeout, 'trace');
  if (result.status !== 'match') return result;
  try {
    const outcome = replay.outcome?.verify(romOut);
    if (outcome?.status) return { projection: PROJECTION, ...outcome };
    const rom = fs.readFileSync(path.join(romOut, 'total.exec'));
    const iwram = fs.readFileSync(path.join(romOut, 'total.iwram_exec'));
    if (rom.length !== 0x800000 || iwram.length !== 0x4000) throw new Error('Incomplete ROM execution map');
    const byTrace = new Map(entries.filter(e => e.original).map(e => [e.trace, e]));
    const strict = [];
    for (const [trace, first] of coverage.firstTicks) {
      const entry = byTrace.get(trace);
      if (!entry || first > result.through) continue;
      const mode = entry.thumb ? 1 : 2;
      const relocated = entry.rom >= 0x08000350 && entry.rom < 0x0800145c;
      if (rom[(entry.rom - ROM) >>> 1] & mode ||
          relocated && iwram[(entry.rom - 0x08000350) >>> 1] & mode)
        strict.push(entry.rom);
    }
    const romSamples = fs.readFileSync(path.join(romOut, `${PROJECTION}.bin`));
    const reviewed = [];
    for (const [list, name, validate, mismatch] of [
      [replay.expectedOutcome, 'expectedOutcome', validateExpectedOutcome, expectedMismatch],
      [replay.actorOutcome, `outcome:${PROJECTION}`, validateActorOutcome, actorMismatch],
    ]) {
      if (!list) continue;
      const invalid = validate(list, expected.length);
      if (invalid) return reject('error', invalid);
      const failed = checkProjectionOutcome('port', observations.samples, list, expected.length, name, mismatch) ??
        checkProjectionOutcome('ROM', romSamples, list, expected.length, name, mismatch);
      if (failed) return failed;
      reviewed.push(name);
    }
    // Sources of a reviewed closing observation that both engines satisfied.
    if (outcome?.outcome) reviewed.push(`outcome:${outcome.outcome}`);
    if (witness) reviewed.push('stageWitness');
    return { ...result, ...outcome, entries: strict, reviewed, ...(witness && { witness }) };
  } catch (failure) {
    return reject('error', failure.message);
  }
}
