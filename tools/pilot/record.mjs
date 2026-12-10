import fs from 'node:fs';
import path from 'node:path';
import { openSession } from '../../port/agent/session.mjs';
import { clock, lux, holdTicks, root, runRom } from '../autopilot/lib/rom.mjs';
import { compareSamples, readPressedKeys } from '../autopilot/lib/tick-samples.mjs';

export const libraries = ['port/agent/lib', 'tools/autopilot/lib'].map(p => path.join(root, p));

// Bank conversion uses the -2 SessionSave sentinel. The game's default is 230.
// Only the unchecksummed sensor baseline changes. Both engines read this copy.
export function prepareBattery(save, out) {
  const bytes = fs.readFileSync(save);
  if (bytes.length < 8) throw new Error('Battery header is incomplete');
  const baseline = bytes.readInt32BE(0);
  if (baseline > 0 && baseline < 256) return path.relative(root, path.resolve(save));
  const copy = path.join(out, 'battery.sav');
  bytes.writeInt32BE(230, 0);
  fs.writeFileSync(copy, bytes);
  return path.relative(root, path.resolve(copy));
}

function field(types, name, symbol, type, member, size) {
  const address = types.globals[symbol]?.addr;
  const offset = type && types.types['struct ' + type]?.fields?.find(f => f.name === member)?.off;
  if (!address || (type && offset === undefined)) throw new Error('Missing replay field: ' + name);
  return type ? { name, address, offset, size } : { name, address, size };
}

function fields(types) {
  const f = (...args) => field(types, ...args);
  return [
    f('scene', 'gGameState', 'GameState', 'unk5A4', 4),
    { ...f('story', 'gGameVariables', null, null, 2), offset: 0x3c },
    f('position', 'gPlayers', 'Player', 'position', 6),
    f('life', 'gPlayers', 'Player', 'currentStatA', 2),
    f('energy', 'gPlayers', 'Player', 'currentStatB', 2),
    f('facing', 'gPlayers', 'Player', 'facing', 1),
    f('motion', 'gPlayers', 'Player', 'tetherMode', 2),
    f('sun', 'gGameState', 'GameState', 'unk876', 2),
  ];
}

function bytesAt(ram, address, size) {
  const inRam = (address >= 0x02000000 && address + size <= 0x02040000) ||
    (address >= 0x03000000 && address + size <= 0x03008000);
  return inRam ? Buffer.from(new Uint8Array(ram.buffer, address, size)) : Buffer.alloc(size);
}

// The harness script that replays `run` on the ROM and dumps the regions at each poll
// from `from`. With `resume` ({ state, poll, lux }) it starts from a savefull state taken
// after poll resume.poll - 1 instead of power-on (the harness's tick count restarts at 0
// there); with `saveEnd` it writes a savefull state after the last poll.
export const WARM_POLL = 60;

export function romScript(run, tick, regions, from, { resume = null, saveEnd = null } = {}) {
  const spec = regions.map(({ address, offset, size }) =>
    address.toString(16) + (offset === undefined ? '' : '+' + offset.toString(16)) + ':' + size.toString(16));
  const first = resume ? resume.poll : 0;
  if (from < first) throw new Error(`Cannot compare poll ${from} from a state at poll ${first}`);
  const lines = ['trace off', 'rtc ' + Date.parse(run.time ?? clock) / 1000, 'lux ' + (resume ? resume.lux : lux),
    'fasttick ' + tick.toString(16)];
  if (resume) lines.push('loadstate ' + path.resolve(resume.state));
  lines.push(`tickdump ticks ${from - first}:${run.readFrames.length - first} ${spec.join(',')},keyinput`);
  let start = first;
  for (const [frame, value] of run.solar) {
    const found = run.readFrames.findIndex(f => f >= frame);
    const at = found === -1 ? run.readFrames.length : found;
    if (at < first) continue;
    lines.push(...holdTicks(run.readFrames.slice(start, at).map(f => run.movie[f])), 'lux ' + value);
    start = at;
  }
  lines.push(...holdTicks(run.readFrames.slice(start).map(f => run.movie[f])));
  if (saveEnd) lines.push('savefull ' + path.resolve(saveEnd));
  return lines.join('\n') + '\n';
}

// Replay `run` on both engines and compare every input poll from frame run.start.
// options.checkpoint (tools/pilot/checkpoint.mjs findCheckpoint): start the ROM from its
// state and, when it carries one, the port from its snapshot; polls before its poll are not
// replayed (they were compared when that checkpoint was written). options.saveEnd: return
// both engines' end states (`endState`: { rom: path, port: snapshot }) for a new checkpoint.
export async function replay(run, out, { wasm, verify = true, checkpoint = null, saveEnd = false } = {}) {
  const readFrames = [], keys = [], samples = [];
  let regions, tick;
  const portResume = checkpoint?.portSnapshot ?? null;
  if (checkpoint && run.start < checkpoint.frame) throw new Error('The checkpoint is after the segment start');
  // A port snapshot restores memory, not the native wasm call stack: restore it where the
  // game waits for VBlank in its main loop, as the snapshot was taken. Boot frames wait
  // elsewhere, so a resumed replay first plays the movie to just after poll WARM_POLL.
  const warm = portResume ? run.readFrames[WARM_POLL] + 1 : 0;
  const session = await openSession({ save: path.resolve(root, run.save), movie: portResume ? run.movie.slice(0, warm) : run.movie,
    solarLog: run.solar, solar: lux, ...(run.solarIrqs && { solarIrqs: run.solarIrqs }), ...(run.vblanks && { vblanks: run.vblanks }), time: run.time ?? clock, wasm, coverage: true, print: () => {}, lib: [],
    onBoot(g, s) {
      tick = g.addr('Input_UpdatePadStates') & ~1;
      regions = fields(g.types).concat(run.witnesses ?? []);
      g.on(tick, () => {
        if (s.frame >= run.movie.length) return;
        const ram = new DataView(s.memory.buffer);
        readFrames.push(s.frame);
        keys.push(readPressedKeys(ram));
        if (s.frame >= run.start) samples.push(Buffer.concat(regions.map(({ address, offset, size }) =>
          bytesAt(ram, offset === undefined ? address : ram.getUint32(address, true) + offset, size))));
      });
    },
  });
  let portEnd = null;
  session.run(function* (g, s) {
    if (portResume) {
      // At the first frame boundary of a fresh boot: jump to the checkpoint, then play the
      // rest of the movie one frame at a time (the polls before it are the checkpoint's).
      s.restore({ ...portResume, keys: run.movie.slice(0, portResume.movie) });
      readFrames.length = keys.length = samples.length = 0;
      while (s.frame < run.movie.length) yield g.press(run.movie[s.frame], 1);
    }
    if (saveEnd) portEnd = s.snapshot();
  });
  // The polls this replay saw, as indices into the whole movie's polls.
  const firstPoll = portResume ? checkpoint.poll : 0;
  // Not unshift(...list): a spread of 200,000 arguments overflows the stack (story-51 head).
  if (portResume) {
    const before = run.readFrames.slice(0, firstPoll), now = readFrames.splice(0), pressed = keys.splice(0);
    for (const list of [before, now]) for (const f of list) readFrames.push(f);
    for (let i = 0; i < firstPoll; i++) keys.push(null);
    for (const k of pressed) keys.push(k);
  }
  const { functions } = session.types;
  const map = session.coverageMap();
  const coverage = Object.entries(functions).filter(([, addr]) => map[((addr & ~1) - 0x08000000) >> 1])
    .map(([name, address]) => ({ name, address: ((address & ~1) >>> 0).toString(16).padStart(8, '0').toUpperCase() }));
  fs.writeFileSync(path.join(out, 'coverage.json'), JSON.stringify({ save: run.save, movie: 'movie.json',
    from: portResume ? `checkpoint at frame ${checkpoint.frame}` : 'power-on', throughFrame: run.movie.length - 1, count: coverage.length, functions: coverage }, null, 2) + '\n');

  if (!verify) return { match: null, coverage: coverage.length, readFrames };
  if (JSON.stringify(run.readFrames) !== JSON.stringify(readFrames)) {
    return { match: false, difference: 'Port input poll schedule changed', coverage: coverage.length, readFrames };
  }
  const from = readFrames.findIndex(frame => frame >= run.start);
  if (from < 0) return { match: false, difference: 'Segment contains no input polls', coverage: coverage.length, readFrames };
  const romOut = path.join(out, 'rom');
  fs.mkdirSync(romOut, { recursive: true });
  const script = path.join(out, 'harness.txt');
  const resume = checkpoint && { state: checkpoint.romState, poll: checkpoint.poll, lux: checkpoint.lux };
  const romEnd = saveEnd ? path.join(romOut, 'end.ss') : null;
  fs.writeFileSync(script, romScript(run, tick, regions, from, { resume, saveEnd: romEnd }));
  const replayed = run.movie.length - (checkpoint ? checkpoint.frame : 0);
  runRom(script, romOut, { save: path.resolve(root, run.save), render: false, timeout: Math.max(90_000, replayed * 6) });
  const raw = fs.readFileSync(path.join(romOut, 'ticks.bin'));
  const size = regions.reduce((n, field) => n + field.size, 0);
  const recordSize = size + 2;
  if (raw.length % recordSize !== 0) {
    return { match: false, difference: 'ROM capture ends with a partial input sample', coverage: coverage.length, readFrames };
  }
  const bytes = Buffer.alloc(Math.floor(raw.length / recordSize) * size);
  const memory = new DataView(raw.buffer, raw.byteOffset, raw.byteLength);
  const romKeys = [];
  for (let offset = 0, i = 0; offset + recordSize <= raw.length; offset += recordSize, i++) {
    raw.copy(bytes, i * size, offset, offset + size);
    romKeys.push(readPressedKeys(memory, offset + size));
  }
  const difference = compareSamples(bytes, samples, regions, readFrames.slice(from), keys.slice(from), romKeys);
  if (difference?.frame !== undefined) difference.tick += from;
  const romPolls = Math.floor(raw.length / recordSize);
  if (!difference && romPolls !== samples.length)
    return { match: false, difference: `ROM sampled ${romPolls} polls, port ${samples.length}`, coverage: coverage.length, readFrames };
  return { match: !difference, difference, ticks: samples.length, coverage: coverage.length, readFrames,
    from: checkpoint ? { poll: checkpoint.poll, frame: checkpoint.frame, port: Boolean(portResume) } : 'power-on',
    ...(saveEnd && !difference && { endState: { rom: romEnd, port: portEnd } }) };
}
