// One recipe of the reviewed-outcome audit (notes/outcome-audit_2026-12-06.md).
//
//   node tools/portcov/tests/outcome_audit.mjs OUT [--rom] < job.json
//
// job.json is a ledger movie recipe as tools/portcov/rebuild.py builds it ({id, movie,
// save, ...}) plus `portcov` ({wasm, functions}). The script evaluates the recipe's
// closing predicate (the conjunction of the closing observations of its reviewed
// sources) at poll 0 and at the closing poll of the recipe, and at the same closing
// poll of three controls:
// It also evaluates the predicate at the load poll (see loadPoll; `port.load`).
//   B0  no controller input at all, no stage commands
//   B1  the recipe's input up to the load poll (see loadPoll), then none; no commands
//   B2  the recipe's input, no commands (recipes with commands only)
// With --rom each run is repeated on mGBA: the harness compares the whole portcov-v3
// projection with the port's at every poll, and dumps the non-projection fields at
// poll 0 and at the closing poll. The ledger code is only imported, never changed.
import fs from 'node:fs';
import path from 'node:path';
import { setFlagsFromString } from 'node:v8';
import { cablePeerLine, openSession } from '../../../port/agent/session.mjs';
import { holdTicks, runRom, clock, lux } from '../../autopilot/lib/rom.mjs';
import { monitor, witnessValue } from '../measure.mjs';
import { describeSample, sampleSize, PROJECTION } from '../projection.mjs';
import { GAME_STATE, customRegion, isCustomField, readCustomField, sceneObservers } from '../scene_observers.mjs';

setFlagsFromString('--wasm-enforce-bounds-checks');

// Named outcome fields, as tools/portcov/movie_outcome.mjs defines them.
const GAME = 0x02000710, VARIABLES = 0x02000708, PLAYER = 0x02000580, HUD = 0x02000214;
const field = (owner, offset, bytes, signed = false) => ({ owner, offset, bytes, signed });
const NAMED = {
  scene: field(GAME, 0x5a4, 4), story: field(VARIABLES, 0x3c, 2, true), life: field(GAME, 0x28, 2, true),
  itemSlot: field(GAME, 0x50, 2, true), playerLife: field(PLAYER, 0x424, 2), playerEnergy: field(PLAYER, 0x428, 2),
  playerX: field(PLAYER, 0x30, 2, true), playerY: field(PLAYER, 0x32, 2, true), playerZ: field(PLAYER, 0x34, 2, true),
  hudUpdate: field(HUD, 0xa50, 4), hudPageInput: field(HUD, 0xa54, 4), hudPage: field(HUD, 0x1414, 1),
  hudCursor: field(HUD, 0x4387, 1), hudSelection: field(HUD, 0x438a, 1),
};
const BG_FADE_LEVEL = 0x03004da0, OBJ_FADE_LEVEL = 0x030051d4;
const readable = (pointer, offset, bytes) => pointer >= 0x02000000 && pointer + offset + bytes <= 0x02040000;

function observerDef(spec) {
  const { base = GAME_STATE, offset, bytes, read, mask, pointer } = spec;
  // Chained-pointer and task fields (scene_observers.mjs): zeros when absent on both engines.
  if (isCustomField(spec))
    return { custom: spec, region: customRegion(spec), bytes, signed: /Int/.test(read) && !/UInt/.test(read), mask };
  if (pointer) return { owner: pointer, offset: 0, bytes, signed: false, direct: true };
  return { owner: base, offset, bytes, signed: /Int/.test(read) && !/UInt/.test(read), mask };
}

const canonical = v => Array.isArray(v) ? v.map(canonical)
  : v && typeof v === 'object' ? Object.fromEntries(Object.keys(v).sort().map(k => [k, canonical(v[k])])) : v;
const same = (a, b) => JSON.stringify(canonical(a)) === JSON.stringify(canonical(b));

// The closing predicate: a list of terms, each read from one source.
export function closingPredicate(movie) {
  const terms = [];
  if (movie.expectedOutcome) {
    const { tick, ...fields } = movie.expectedOutcome.at(-1);
    terms.push({ source: 'expectedOutcome', kind: 'projection', fields });
  }
  const outcome = movie.outcome;
  if (outcome?.observer === PROJECTION) {
    const { tick, ...fields } = outcome.samples.at(-1);
    terms.push({ source: `outcome:${PROJECTION}`, kind: 'actor', fields });
  } else if (outcome?.observer) {
    const layout = sceneObservers[outcome.observer];
    const { tick, ...fields } = outcome.samples.at(-1);
    const defs = Object.fromEntries(layout.map(f => [f.name, observerDef(f)]));
    terms.push({ source: `outcome:${outcome.observer}`, kind: 'memory', fields, defs });
  } else if (outcome?.checks) {
    const { state } = outcome.checks.at(-1);
    terms.push({ source: `outcome:${outcome.name}`, kind: 'memory', fields: state, defs: NAMED });
  }
  if (movie.stageWitness) {
    const fields = { ...movie.stageWitness.after };
    const memory = {};
    for (const key of ['fadeLevels', 'resultMenu', ...OBJECT_FIELDS]) if (key in fields) { memory[key] = fields[key]; delete fields[key]; }
    const unsupported = Object.keys(fields).filter(k => !['scene', 'story', 'life', 'playerLife', 'position'].includes(k));
    if (unsupported.length) throw new Error(`Unsupported witness fields ${unsupported}`);
    terms.push({ source: 'stageWitness', kind: 'witness', fields, special: memory, before: movie.stageWitness.before });
  }
  if (!terms.length) throw new Error('No reviewed source');
  return terms;
}

// Witness fields read from one game object (measure.mjs witnessValue). The port reads
// them at poll 0 and at the close; the --rom check does not dump them, so a ROM
// evaluation of a predicate with one of them reports it missing.
const OBJECT_FIELDS = ['storedEnergy', 'stageIcon', 'sceneBody', 'warpCircleLift', 'headForeground', 'pileDriverSprite'];

const witnessPresence = { scene: 1, story: 2, life: 1, playerLife: 4, position: 4 };

function actorMismatch(seen, { scene, playerLife, position, boss, roomActor }) {
  if (!(seen.presence & 1)) return ['presence', 'game state', seen.presence];
  if (seen.scene !== scene) return ['scene', scene, seen.scene];
  const life = seen.presence & 4 ? seen.playerLife : null;
  if (life !== playerLife) return ['playerLife', playerLife, life];
  if (position && !same(seen.position, position)) return ['position', position, seen.position];
  const target = boss ?? roomActor, family = boss ? 'boss' : 'room';
  const actors = seen.actors.filter(a => a.family === family && a.type === target.type && (boss || a.id === target.id));
  if (target.absent) return actors.length ? [family, 'absent', actors.length] : null;
  if (actors.length !== 1) return [family, 'one actor', actors.length];
  if (actors[0].hp !== target.hp) return [`${family}.hp`, target.hp, actors[0].hp];
  if (target.partHp && !same(actors[0].partHp, target.partHp)) return [`${family}.partHp`, target.partHp, actors[0].partHp];
  return null;
}

// Evaluate the predicate on one engine at one poll. `sample` is the described
// projection, `memory` maps a memory term field to its interpreted value, `special`
// maps fadeLevels / resultMenu to their values.
export function evaluate(terms, { sample, memory = {}, special = {} }) {
  if (!sample) return { value: false, why: 'no observation at this poll' };
  for (const term of terms) {
    if (term.kind === 'projection') {
      for (const [key, value] of Object.entries(term.fields))
        if (!same(sample[key], value)) return { value: false, why: `${term.source}: ${key}`, got: sample[key] };
    } else if (term.kind === 'actor') {
      const failed = actorMismatch(sample, term.fields);
      if (failed) return { value: false, why: `${term.source}: ${failed[0]}`, got: failed[2] };
    } else if (term.kind === 'memory') {
      for (const [key, value] of Object.entries(term.fields))
        if (memory[`${term.source}/${key}`] !== value)
          return { value: false, why: `${term.source}: ${key}`, got: memory[`${term.source}/${key}`] ?? null };
    } else {
      for (const [key, value] of Object.entries(term.fields)) {
        const actual = sample.presence & witnessPresence[key] ? sample[key] : 'absent';
        if (!same(actual, value)) return { value: false, why: `${term.source}: ${key}`, got: actual };
      }
      for (const [key, value] of Object.entries(term.special))
        if (!same(special[key], value)) return { value: false, why: `${term.source}: ${key}`, got: special[key] ?? null };
    }
  }
  return { value: true };
}

function memoryDefs(terms) {
  const defs = [];
  for (const term of terms) if (term.kind === 'memory')
    for (const key of Object.keys(term.fields)) defs.push({ name: `${term.source}/${key}`, ...term.defs[key] });
  return defs;
}

function interpret({ direct, mask }, value) {
  if (value === undefined) return undefined;
  if (direct) return value === 0 || (value >= 0x02000000 && value <= 0x0203ffe8 && value % 4 === 0)
    ? Number(value !== 0) : undefined;
  return mask === undefined ? value : value & mask;
}

function readDef(memory, { owner, offset, bytes, signed, direct, custom }) {
  if (custom) {
    const raw = readCustomField(memory, custom);
    return signed ? (raw << (32 - 8 * bytes)) >> (32 - 8 * bytes) : raw;
  }
  const pointer = direct ? owner : memory.getUint32(owner, true);
  if (!direct && !readable(pointer, offset, bytes)) return undefined;
  const a = pointer + offset;
  return bytes === 4 ? (signed ? memory.getInt32(a, true) : memory.getUint32(a, true))
    : bytes === 2 ? (signed ? memory.getInt16(a, true) : memory.getUint16(a, true))
      : (signed ? memory.getInt8(a) : memory.getUint8(a));
}

const expand = runs => runs.flatMap(([key, count]) => Array(count).fill(key));

// Index the samples buffer by poll.
function offsets(samples) {
  const list = [];
  for (let at = 0; at < samples.length;) {
    const size = sampleSize(samples, at);
    if (!size) break;
    list.push([at, size]);
    at += size;
  }
  return list;
}

async function runPort(job, variant, terms, close) {
  const defs = memoryDefs(terms);
  const witness = terms.find(t => t.kind === 'witness');
  const special = witness?.special ?? {};
  const objects = OBJECT_FIELDS.filter(key => key in special);
  const captured = new Map();
  // With an unknown close (the recipe itself), keep every poll whose values differ from
  // the previous poll's, so any poll (the load poll, the close) can be looked up.
  const changes = [];
  const capture = {
    capture(memory, tick) {
      if (tick !== 0 && tick !== close && close !== Infinity) return;
      const values = {};
      for (const def of defs) values[def.name] = interpret(def, readDef(memory, def));
      if ('fadeLevels' in special)
        values.fadeLevels = [memory.getInt32(BG_FADE_LEVEL, true), memory.getInt32(OBJ_FADE_LEVEL, true)];
      for (const key of objects) values[key] = witnessValue(memory, key, witness.before);
      if (close === Infinity) {
        if (changes.length && same(captured.get(changes.at(-1)), values)) return;
        changes.push(tick);
      }
      captured.set(tick, values);
    },
  };
  const valuesAt = tick => {
    if (close !== Infinity) return captured.get(tick);
    let lo = 0, hi = changes.length - 1, found = -1;
    while (lo <= hi) {
      const mid = (lo + hi) >> 1;
      if (changes[mid] <= tick) { found = mid; lo = mid + 1; } else hi = mid - 1;
    }
    return found < 0 ? undefined : captured.get(changes[found]);
  };
  // The witness monitor records the Result Menu on every poll of its range.
  const review = 'resultMenu' in special
    ? { beforeTick: 0, closeTick: 1 << 30, before: {}, after: { resultMenu: special.resultMenu } } : undefined;
  const functions = JSON.parse(fs.readFileSync(job.portcov.functions));
  let observer, fault;
  const session = await openSession({
    wasm: job.portcov.wasm, save: job.save, time: job.movie.time ?? clock, solar: job.movie.initialSolar ?? lux,
    // Input and command controls keep the recipe's cable connection.
    cablePeer: job.movie.cablePeer,
    // A running clock is part of the recipe's setup, so every control has it too. The recorded
    // lag VBlanks and solar timer interrupts belong to the recipe's own program on the ROM: only
    // the recipe run replays them.
    runClock: job.movie.clock === 'running', vblanks: variant.vblanks, solarIrqs: variant.solarIrqs,
    solarLog: variant.solarLog, movie: variant.movie,
    print: line => { if (line.startsWith('[fatal]')) fault ??= line; },
    onBoot: () => { observer = monitor(session, functions, variant.movie.length, null, variant.commands, capture, review); },
  });
  try { session.run(function* () {}); } catch (error) { fault = String(error.stack || error); }
  if (!observer) throw new Error(fault ?? 'The game did not boot');
  const obs = observer.observations();
  const index = offsets(obs.samples);
  const at = tick => {
    if (tick >= index.length) return {};
    const [start, size] = index[tick];
    const values = valuesAt(tick) ?? {};
    const memory = Object.fromEntries(Object.entries(values).filter(([k]) => k.includes('/')));
    const specialValues = {};
    for (const key of ['fadeLevels', ...objects]) if (key in values) specialValues[key] = values[key];
    if (obs.resultMenu) {
      const o = tick * 8, b = obs.resultMenu;
      specialValues.resultMenu = o + 8 <= b.length ? (b[o] ? [b[o + 1], b[o + 2], b.readUInt32LE(o + 4)] : null) : undefined;
    }
    return { sample: describeSample(obs.samples.subarray(start, start + size)), memory, special: specialValues };
  };
  const timeline = index.map(([start]) => [obs.samples.readUInt32LE(start), obs.samples.readInt16LE(start + 4),
    obs.samples[start + 18]]);
  return { obs, index, at, timeline, fault, error: obs.error, polls: index.length, staged: obs.applied };
}

// The ROM half: compare every poll of the port run, dump the memory fields at 0 and close.
function runRomCheck(job, variant, port, terms, close, out) {
  fs.mkdirSync(out, { recursive: true });
  const polls = port.polls;
  const keys = port.index.map(([start]) => port.obs.samples.readUInt16LE(start + 16));
  const defs = memoryDefs(terms);
  const special = terms.find(t => t.kind === 'witness')?.special ?? {};
  const time = job.movie.time ?? clock;
  const lines = ['trace off',
    ...(job.movie.cablePeer === undefined ? [] : [cablePeerLine(job.movie.cablePeer)]),
    `${job.movie.clock === 'running' ? 'rtcrun' : 'rtc'} ${Math.floor(Date.parse(time) / 1000)}`,
    `lux ${job.movie.initialSolar ?? lux}`,
    `fasttick ${port.obs.input.toString(16)}`, `${PROJECTION} ${polls} check`,
    ...variant.commands.map(({ afterTick, op, procedure, args = [], address, bytes }) => (op === 'runblock'
      ? ['covblock', afterTick, address.toString(16), bytes] : ['covcall', afterTick, procedure, ...args]).join(' '))];
  const regions = [], layout = [];
  let row = 0;
  const owners = new Map();
  for (const def of defs) {
    if (def.direct || def.custom || owners.has(def.owner)) continue;
    regions.push(`${def.owner.toString(16)}:4`); owners.set(def.owner, row); row += 4;
  }
  for (const def of defs) {
    regions.push(def.region ?? (def.direct ? `${def.owner.toString(16)}:${def.bytes.toString(16)}`
      : `${def.owner.toString(16)}+${def.offset.toString(16)}:${def.bytes.toString(16)}`));
    layout.push([def, row]); row += def.bytes;
  }
  if ('fadeLevels' in special) {
    regions.push(`${BG_FADE_LEVEL.toString(16)}:4`, `${OBJ_FADE_LEVEL.toString(16)}:4`);
    layout.push(['fadeLevels', row]); row += 8;
  }
  const dumpTicks = close < polls ? [0, close] : [0];
  if (regions.length) lines.push(`tickdump audit ${dumpTicks.join(',')} ${regions.join(',')}`);
  if ('resultMenu' in special) lines.push(`covresult 0 ${Math.min(close, polls - 1)}`);
  let start = 0;
  const frames = port.obs.frames;
  for (const [frame, value] of variant.solarLog) {
    let stop = start;
    while (stop < keys.length && frames[stop] < frame) stop++;
    if (stop === keys.length) break;
    lines.push(...holdTicks(keys.slice(start, stop)), `lux ${value}`);
    start = stop;
  }
  lines.push(...holdTicks(keys.slice(start)), '');
  for (const name of [`${PROJECTION}.bin`, 'audit.bin', 'result-menu.bin']) fs.rmSync(path.join(out, name), { force: true });
  fs.writeFileSync(path.join(out, 'portcov-expected.bin'), port.obs.samples);
  fs.writeFileSync(path.join(out, 'harness.txt'), lines.join('\n'));
  runRom(path.join(out, 'harness.txt'), out, { save: job.save, render: false, coverage: false,
    timeout: Math.max(120_000, polls * 20) });
  const log = fs.readFileSync(path.join(out, 'harness.log'), 'utf8');
  const footer = new RegExp(`^${PROJECTION} (\\w+) (\\d+) (\\d+)$`, 'm').exec(log);
  const romSamples = fs.existsSync(path.join(out, `${PROJECTION}.bin`)) ? fs.readFileSync(path.join(out, `${PROJECTION}.bin`)) : Buffer.alloc(0);
  const romIndex = offsets(romSamples);
  const agree = footer?.[1] === 'complete' && Number(footer[2]) === polls && romSamples.equals(port.obs.samples);
  const dump = fs.existsSync(path.join(out, 'audit.bin')) ? fs.readFileSync(path.join(out, 'audit.bin')) : Buffer.alloc(0);
  const menu = fs.existsSync(path.join(out, 'result-menu.bin')) ? fs.readFileSync(path.join(out, 'result-menu.bin')) : null;
  const at = tick => {
    if (tick >= romIndex.length) return {};
    const [s, size] = romIndex[tick];
    const memory = {}, specialValues = {};
    const which = dumpTicks.indexOf(tick);
    if (which >= 0 && row && dump.length >= (which + 1) * row) {
      const base = which * row;
      for (const [def, offset] of layout) {
        if (def === 'fadeLevels') { specialValues.fadeLevels = [dump.readInt32LE(base + offset), dump.readInt32LE(base + offset + 4)]; continue; }
        if (!def.direct && !def.custom && !readable(dump.readUInt32LE(base + owners.get(def.owner)), def.offset, def.bytes)) continue;
        const raw = def.signed ? dump.readIntLE(base + offset, def.bytes) : dump.readUIntLE(base + offset, def.bytes);
        memory[def.name] = interpret(def, raw);
      }
    }
    if (menu) {
      const o = tick * 8;
      specialValues.resultMenu = o + 8 <= menu.length ? (menu[o] ? [menu[o + 1], menu[o + 2], menu.readUInt32LE(o + 4)] : null) : undefined;
    }
    return { sample: describeSample(romSamples.subarray(s, s + size)), memory, special: specialValues };
  };
  return { agree, footer: footer ? footer.slice(1).join(' ') : 'none', at };
}

// Polls where scene, story or presence change (the first 60).
function transitions(timeline) {
  const list = [];
  let last = '';
  timeline.forEach((row, tick) => {
    const key = row.join(',');
    if (key !== last && list.length < 60) list.push([tick, ...row]);
    last = key;
  });
  return list;
}

// The load poll: the first poll at which the variable bank holds a story value other
// than the title screen's (poll 1), i.e. the battery's state (or a new game) is loaded.
// When the player record then appears in the same scene, the load poll moves to that
// poll: the Continue sequence ends with an A press that places the player.
function loadPoll(timeline) {
  const title = timeline[1]?.[1];
  for (let tick = 2; tick < timeline.length; tick++) {
    const [scene, story, presence] = timeline[tick];
    if (!(presence & 2) || story === title) continue;
    for (let later = tick; later < timeline.length && timeline[later][0] === scene; later++)
      if (timeline[later][2] & 4) return later;
    return tick;
  }
  return -1;
}

async function main() {
  const [out, ...flags] = process.argv.slice(2);
  const rom = flags.includes('--rom');
  const only = flags.find(flag => flag.startsWith('--only='))?.slice(7).split(',');
  const job = JSON.parse(fs.readFileSync(0, 'utf8'));
  const source = job.movie;
  const terms = closingPredicate(source);
  const movie = expand(source.keyRuns);
  const solarLog = source.solar ?? [];
  const commands = source.commands ?? [];
  const result = { id: job.id, sources: terms.map(t => t.source), commands: commands.length,
    batteryStaged: Boolean(job.batteryStaged) };

  const vblanks = source.vblanks?.waits;
  const solarIrqs = source.solarIrqs;
  const full = await runPort(job, { movie, solarLog, commands, vblanks, solarIrqs }, terms, Infinity);
  const close = full.polls - 1;
  result.polls = full.polls;
  result.portFault = full.fault ?? full.error ?? null;
  result.port = { first: evaluate(terms, full.at(0)), close: evaluate(terms, full.at(close)) };
  const load = loadPoll(full.timeline);
  // The predicate at the load poll: the first poll with the battery's state loaded and
  // the field (or the menu that follows the load) live. Poll 0 is the title screen, where
  // an observer field reads zeros or garbage, so "false at poll 0" alone cannot fail.
  if (load >= 0 && load < close) {
    result.port.load = { poll: load, ...evaluate(terms, full.at(load)) };
    // For review, not a control: the observer fields other than where the player is
    // (scene, story, entrance) at the load poll. True means the observed state held
    // before the play and the predicate tells only that the player moved.
    const place = new Set(['scene', 'story', 'entrance']);
    const own = terms.filter(t => t.kind === 'memory').map(t => ({ ...t,
      fields: Object.fromEntries(Object.entries(t.fields).filter(([k]) => !place.has(k))) }))
      .filter(t => Object.keys(t.fields).length);
    if (own.length) result.port.loadObserverFields = evaluate(own, full.at(load));
  }
  result.transitions = transitions(full.timeline);
  result.loadPoll = load;
  result.loadScene = load >= 0 ? full.timeline[load][0] : null;
  result.closeScene = full.timeline[close]?.[0] ?? null;

  const extra = Math.ceil(movie.length * 0.1) + 600;
  const variants = { B0: { movie: Array(movie.length + extra).fill(0), solarLog, commands: [] } };
  if (load >= 0 && load < close) {
    const cut = full.obs.frames[load];
    variants.B1 = { movie: [...movie.slice(0, cut + 1), ...Array(movie.length - cut - 1 + extra).fill(0)], solarLog, commands: [] };
  }
  if (commands.length) variants.B2 = { movie: [...movie, ...Array(extra).fill(0)], solarLog, commands: [] };
  if (only) for (const name of Object.keys(variants)) if (!only.includes(name)) delete variants[name];
  result.controls = {};
  const runs = only ? {} : { recipe: [full, { movie, solarLog, commands, vblanks, solarIrqs }] };
  for (const [name, variant] of Object.entries(variants)) {
    const run = await runPort(job, variant, terms, close);
    result.controls[name] = { polls: run.polls, fault: run.fault ?? run.error ?? null,
      reached: run.polls > close, close: evaluate(terms, run.at(close)),
      closeScene: run.timeline[close]?.[0] ?? null };
    runs[name] = [run, variant];
  }
  if (rom) {
    result.rom = {};
    for (const [name, [run, variant]] of Object.entries(runs)) {
      try {
        const check = runRomCheck(job, variant, run, terms, close, path.join(out, name));
        const entry = { agree: check.agree, footer: check.footer, close: evaluate(terms, check.at(close)) };
        if (name === 'recipe') entry.first = evaluate(terms, check.at(0));
        result.rom[name] = entry;
      } catch (error) {
        result.rom[name] = { error: String(error.message || error) };
      }
    }
  }
  fs.mkdirSync(out, { recursive: true });
  fs.writeFileSync(path.join(out, 'audit.json'), JSON.stringify(result, null, 1) + '\n');
  console.log(JSON.stringify(result));
}

if (import.meta.url === `file://${process.argv[1]}`) await main();
