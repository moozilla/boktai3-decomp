// Headless in-process sessions of the full-game module, for programs that play the
// game (tools/autopilot/): no daemon, no HTTP, no pacing, no screen posts.
//
//   import { openSession } from './session.mjs';
//   const s = await openSession({ save: 'build/saves/0002.sav' });
//   const result = s.run(function* (g, s) {        // g: gameapi.mjs (typed $, hooks, press)
//     yield g.press('start', 6);
//     const snap = s.snapshot();                   // cheap: the live parts of memory
//     yield 120;
//     s.restore(snap);                             // back to that frame, movie truncated
//     return g.$.gPlayers[0];
//   });
//   s.movie                                         // key mask of every frame played
//   openSession({ movie })                          // start from a recorded movie (replayed by the first run)
//   openSession({ movie, onBoot: (g) => g.on(...) }) // hooks installed at boot see the replay too
//
// The PPU is off unless opts.render (or s.setRender(true) before a frame you want to
// see): the game never reads the screen, and skipping it is most of a frame's cost.
//
// The game runs as native wasm calls; the script runs inside the per-frame import,
// at the VBlank wait. A snapshot is the shadow stack in use, the module's data and the
// GBA regions; restoring it is only valid at a frame boundary with the same wasm stack
// pointer (checked), which holds at the game's main-loop VBlank wait. `run` returns
// when the script finishes (the game's native stack is unwound; the next `run` boots
// again and replays the movie, so it stays deterministic).
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import * as zlibModule from 'node:zlib';
import { createGame, keyMask } from './gameapi.mjs';
import { runGame } from '../web/run-game.mjs';

const ROOT = fileURLToPath(new URL('../..', import.meta.url));
const REGIONS = [[0x02000000, 0x40000], [0x03000000, 0x8000], [0x04000000, 0x400], [0x05000000, 0x400],
  [0x06000000, 0x18000], [0x07000000, 0x400]];
const STACK_TOP = 4194304; // -z stack-size, --stack-first (port/build_game.py)
const COVERAGE_TICKS_BASE = 0x03800000; // port/game/hooks.c

class Stop extends Error {}

// The same peer selector drives the port and the ROM harness script.
export function cablePeerLine(peer) {
  if (peer !== 'bike-lobby' && peer !== 'bike-race' && peer !== 'data-distribution' &&
      peer !== 'rfu-adapter' && peer !== 'rfu-crossover' &&
      peer !== 'rfu-crossover-win' && peer !== 'rfu-crossover-timeout' &&
      peer !== 'rfu-crossover-four-timeouts' && peer !== 'rfu-crossover-fruit' &&
      peer !== 'rfu-crossover-signal-loss' && peer !== 'rfu-crossover-recovery' &&
      peer !== 'rfu-crossover-request-error' && peer !== 'rfu-crossover-wrong-serial' &&
      peer !== 'rfu-crossover-oversize-status')
    throw new Error(`Unknown cable peer: ${peer}`);
  return `cable ${peer}`;
}

// A movie's "rtcFault" field: {"status": N} (the status register the game reads at boot) or
// {"absent": true} (no clock chip), as port_game_set_rtc_fault takes it (HW_RTC_STATUS = 1,
// HW_RTC_ABSENT = 2) and the harness's "rtcfault" command.
export function rtcFaultArgs(fault) {
  if (fault.absent === true && Object.keys(fault).length === 1) return [2, 0];
  if (Number.isInteger(fault.status) && fault.status >= 0 && fault.status < 256 && Object.keys(fault).length === 1)
    return [1, fault.status];
  throw new Error(`Invalid rtcFault ${JSON.stringify(fault)}`);
}
export function rtcFaultLine(fault) {
  const [kind, value] = rtcFaultArgs(fault);
  return kind === 2 ? 'rtcfault absent' : `rtcfault status ${value.toString(16)}`;
}

// A movie's "solarIrqs" field: handler-count deltas per sync, [count, value] sensor changes and
// [call, accesses, address, depth, sync] nested handler calls (port/game/game.c; depth 1, the
// outermost call, when absent; sync, the syncs the ROM had made, which places a depth-0 call).
// Written compactly ("format": "varint-brotli-2"): "syncs" is the deltas as unsigned LEB128
// varints, "nested" the quintuples [call - previous call, accesses, address, depth, sync -
// previous sync] the same way, each Brotli-compressed and base64-encoded (a 198,000-poll
// schedule: 1.5 MB of JSON, 30 KB this way). "varint-brotli-1" (quadruples, no sync) still reads.
const SOLAR_FORMAT = 'varint-brotli-2';

function varints(values) {
  const bytes = [];
  for (let v of values) {
    if (!Number.isSafeInteger(v) || v < 0) throw new RangeError(`solar schedule value ${v} is not a count`);
    while (v >= 128) { bytes.push((v % 128) | 128); v = Math.floor(v / 128); }
    bytes.push(v);
  }
  return Buffer.from(bytes);
}

function unvarints(buffer) {
  const values = [];
  let v = 0, scale = 1;
  for (const b of buffer) {
    v += (b & 127) * scale;
    if (b & 128) scale *= 128;
    else { values.push(v); v = 0; scale = 1; }
  }
  if (scale !== 1) throw new Error('truncated solar schedule');
  return values;
}

const pack = (values) => zlibModule.brotliCompressSync(varints(values), {
  params: { [zlibModule.constants.BROTLI_PARAM_QUALITY]: 11, [zlibModule.constants.BROTLI_PARAM_LGWIN]: 24 },
}).toString('base64');
const unpack = (text) => unvarints(zlibModule.brotliDecompressSync(Buffer.from(text, 'base64')));

// The committed form of a schedule ({syncs, lux, nested} as arrays).
export function encodeSolarSchedule({ recorded, syncs, lux = [], nested = [] }) {
  let previous = 0, previousSync = 0;
  return {
    ...(recorded && { recorded }), format: SOLAR_FORMAT, syncs: pack(syncs), lux,
    ...(nested.length && { nested: pack(nested.flatMap(([n, k, a, depth = 1, sync = 0]) => {
      const d = n - previous, ds = sync - previousSync;
      previous = n;
      previousSync = sync;
      return [d, k, a, depth, ds];
    })) }),
  };
}

// The arrays of a committed schedule, in either form.
export function decodeSolarSchedule(field) {
  if (!field || field.format === undefined) return field;
  const width = { 'varint-brotli-1': 4, [SOLAR_FORMAT]: 5 }[field.format];
  if (!width) throw new Error(`unknown solar schedule format ${field.format}`);
  const flat = field.nested ? unpack(field.nested) : [];
  const nested = [];
  let n = 0, sync = 0;
  for (let i = 0; i < flat.length; i += width)
    nested.push(width === 5 ? [n += flat[i], flat[i + 1], flat[i + 2], flat[i + 3], sync += flat[i + 4]] : [n += flat[i], flat[i + 1], flat[i + 2], flat[i + 3]]);
  const { format: _, ...rest } = field;
  return { ...rest, syncs: unpack(field.syncs), lux: field.lux ?? [], ...(nested.length && { nested }) };
}

export function solarSchedule(field) {
  const { syncs, lux = [], nested = [] } = decodeSolarSchedule(field);
  const counts = [];
  let n = 0;
  for (const d of syncs) counts.push(n += d);
  return { counts, changes: lux, nested };
}

export async function openSession(opts = {}) {
  const wasmPath = opts.wasm || path.join(ROOT, 'build/port/game/game.wasm');
  const rom = fs.readFileSync(opts.rom || path.join(ROOT, 'baserom.gba'));
  const typesPath = opts.typesPath || path.join(ROOT, 'build/port/agent/types.json');
  const types = fs.existsSync(typesPath) ? JSON.parse(fs.readFileSync(typesPath, 'utf8')) : { types: {}, globals: {}, functions: {}, data: {} };
  const libDir = opts.lib === undefined ? [path.join(ROOT, 'port/agent/lib')] : [].concat(opts.lib || []);
  const save = opts.save ? fs.readFileSync(opts.save) : null;
  const time = Math.floor(Date.parse(opts.time || '2025-11-13T12:00:00Z') / 1000);
  const solar0 = opts.solar ?? 232;
  let solar = solar0;
  // solar sensor changes by frame ([frame, value]): opts.solarLog replays an earlier run's;
  // setSolar adds to it. Applied at the frame boundary, in replays too.
  const solarAt = new Map((opts.solarLog || []).map(([f, v]) => [f, v]));
  let render = !!opts.render;
  const out = opts.print || ((s) => process.stderr.write(s + '\n'));

  let ex = null, memory = null, g = null, frameNo = 0, lastPixels = 0, sound = null;
  let script = null, replay = null, stopped = null, pending = null, stepping = false;
  let resumeAtBoundary = false;
  const movie = (opts.movie || []).slice();  // movie[n] = keys returned for frame n; opts.movie replays first
  const session = {};
  // SWI 0 traps to unwind the game's native stack (port/web/run-game.mjs). When the trap
  // came from a call the host made into the game (a hook callback or a script staging a
  // command) and a JS layer caught it, the game would continue in the middle of the
  // reset; rethrow so the whole stack unwinds as the hardware reset does.
  const unwindReset = () => {
    if (ex && ex.port_game_reset_pending?.()) throw new WebAssembly.RuntimeError('soft reset (SWI 0) from a host call');
  };

  const imports = { env: {
    frame(ptr, n) {
      frameNo = n;
      g.syncFrame(n);
      lastPixels = ptr;
      if (sound) { opts.onAudio(sound.samples, sound.rate, n); sound = null; }
      if (opts.onFrame) opts.onFrame(n);
      // With a recorded solar interrupt schedule the port applies each change at the ROM's handler count.
      if (!opts.solarIrqs && solarAt.has(n) && solarAt.get(n) !== solar) { solar = solarAt.get(n); ex.port_game_set_solar(solar); }
      else if (opts.solarIrqs && solarAt.has(n)) solar = solarAt.get(n);
      let keys;
      if (stepping) {
        // Calls made by a scenario can themselves wait for VBlank. The running
        // generator cannot be resumed from inside its own call into the game.
        keys = g.currentKeys();
      } else if (replay && n < replay.length) {
        keys = replay[n] | 0;
      } else {
        replay = null;
        stepping = true;
        try {
          if (!script) {
            if (!pending) throw new Stop();
            const gen = pending;
            pending = null;
            script = g.spawn(() => gen(g, session), { name: opts.name || 'autopilot' });
            // The new script yielded before this poll. Its first hold needs
            // this frame before the scheduler consumes a frame of the wait.
            if (resumeAtBoundary) keys = g.currentKeys();
          }
          if (!script.done && keys === undefined) keys = g.frame(frameNo);
          if (script.done) { stopped = script; throw new Stop(); }
        } finally {
          stepping = false;
        }
      }
      // frameNo, not n: a restore inside this call moved the game back to snap.frame,
      // and these keys are what that frame runs with
      movie.length = frameNo + 1;
      movie[frameNo] = keys;
      unwindReset();
      return keys;
    },
    audio(ptr, frames, rate) {
      if (opts.onAudio) sound = { samples: new Int16Array(memory.buffer, ptr, frames * 2).slice(), rate };
    },
    hook(kind, address) {
      if (g) g.dispatch(kind, address);
      unwindReset();
    },
    log(msg, value) { out(`[game] ${cstr(msg)} 0x${(value >>> 0).toString(16)}`); },
    fatal(msg, value) { out(`[fatal] ${cstr(msg)} 0x${(value >>> 0).toString(16)}`); },
  } };
  const cstr = (p) => { const b = new Uint8Array(memory.buffer, p); let e = 0; while (b[e]) e++; return Buffer.from(b.slice(0, e)).toString(); };
  const module = await WebAssembly.compile(fs.readFileSync(wasmPath));
  const libSources = {};
  for (const dir of libDir) {
    if (!fs.existsSync(dir)) continue;
    for (const f of fs.readdirSync(dir).sort()) if (f.endsWith('.js')) libSources[path.join(dir, f)] = fs.readFileSync(path.join(dir, f), 'utf8');
  }

  function boot() {
    frameNo = 0;
    sound = null;
    const instance = new WebAssembly.Instance(module, imports);
    ex = instance.exports;
    memory = ex.memory;
    if (ex.port_memory_init() !== 0) throw new Error('memory init failed');
    new Uint8Array(memory.buffer, 0x08000000, rom.length).set(rom);
    if (ex.port_load_rom(0x08000000, rom.length) !== 0) throw new Error('ROM load failed');
    ex.port_game_set_time(time);
    solar = solarAt.has(0) ? solarAt.get(0) : solar0;
    ex.port_game_set_solar(solar);
    if (opts.cablePeer !== undefined) {
      cablePeerLine(opts.cablePeer);
      if (opts.cablePeer === 'bike-race') ex.port_game_attach_bike_race_peer();
      else if (opts.cablePeer === 'data-distribution') ex.port_game_attach_distribution_peer();
      else if (opts.cablePeer === 'rfu-adapter') ex.port_game_attach_rfu_adapter();
      else if (opts.cablePeer === 'rfu-crossover-fruit') ex.port_game_attach_rfu_crossover_fruit();
      else if (opts.cablePeer === 'rfu-crossover-signal-loss') ex.port_game_attach_rfu_crossover_signal_loss();
      else if (opts.cablePeer === 'rfu-crossover-recovery') ex.port_game_attach_rfu_crossover_recovery();
      else if (opts.cablePeer === 'rfu-crossover-request-error') ex.port_game_attach_rfu_crossover_request_error();
      else if (opts.cablePeer === 'rfu-crossover-wrong-serial') ex.port_game_attach_rfu_crossover_wrong_serial();
      else if (opts.cablePeer === 'rfu-crossover-oversize-status') ex.port_game_attach_rfu_crossover_oversize_status();
      else if (opts.cablePeer.startsWith('rfu-crossover')) {
        const timeoutRounds = opts.cablePeer === 'rfu-crossover-four-timeouts' ? 4 :
                              opts.cablePeer === 'rfu-crossover-timeout' ? 1 : 0;
        ex.port_game_attach_rfu_crossover(opts.cablePeer === 'rfu-crossover-win', timeoutRounds);
      } else ex.port_game_attach_bike_lobby_peer();
    }
    if (opts.rtcFault) ex.port_game_set_rtc_fault(...rtcFaultArgs(opts.rtcFault));
    if (ex.port_video_set_enabled) ex.port_video_set_enabled(render ? 1 : 0);
    g = createGame({ memory, exports: ex, types, print: out, onWrite: opts.onWrite, onCall: opts.onCall });
    g.loadLib(libSources);
    if (opts.runClock) {
      // A running clock (recipe "clock": "running", the ROM harness's rtcrun): the RTC is
      // the start time plus one GBA frame (280,896 cycles at 16,777,216 Hz) per input poll,
      // in whole milliseconds, then whole seconds. Polls are what both engines count alike
      // (the ROM's lag frames have no port counterpart).
      let polls = 0;
      g.on('Input_UpdatePadStates', () => {
        polls++;
        ex.port_game_set_time(Math.floor((time * 1000 + Math.floor(polls * 280896000 / 16777216)) / 1000));
      });
    }
    if (opts.vblanks) {
      // Recorded lag VBlanks (movie "vblanks", tools/portcov/vblanks.mjs): the ROM's VBlank
      // handler count at each frame wait, replayed as hardware time (port/game/game.c).
      const pairs = opts.vblanks;
      const at = ex.port_lag_schedule(pairs.length);
      if (!at) throw new Error(`VBlank schedule too long: ${pairs.length} pairs`);
      new Uint32Array(memory.buffer, at, pairs.length * 2).set(pairs.flat());
    }
    if (opts.solarIrqs) {
      // Recorded solar timer interrupts (movie "solarIrqs", tools/portcov/solar_irqs.mjs): the
      // ROM's sensor handler count at each solar function entry and the count each sensor
      // change came after, replayed as hardware time (port/game/game.c).
      const { counts, changes, nested } = solarSchedule(opts.solarIrqs);
      const at = ex.port_solar_schedule(counts.length, changes.length, nested.length);
      if (!at) throw new Error(`Solar interrupt schedule too long: ${counts.length} syncs, ${changes.length} changes, ${nested.length} nested`);
      const deltas = new Uint16Array(memory.buffer, ex.port_solar_deltas(), counts.length);
      for (let i = 0, previous = 0; i < counts.length; previous = counts[i++]) {
        if (counts[i] - previous > 0xffff || counts[i] < previous) throw new Error(`Solar interrupt schedule step ${counts[i] - previous} at sync ${i}`);
        deltas[i] = counts[i] - previous;
      }
      // A nest without its sync (older schedules) is not placed by it: 0xFFFFFFFF.
      new Uint32Array(memory.buffer, at, 2 * changes.length + 5 * nested.length)
        .set([...changes.flat(), ...nested.flatMap(([n, k, a, d = 1, sync = 0xFFFFFFFF]) => [n, k, a, d, sync])]);
    }
    if (opts.coverage) session.setCoverage(true);
    if (save) new Uint8Array(memory.buffer, ex.port_game_save_stage(), save.length).set(save);
    if (opts.onBoot) opts.onBoot(g, session);  // hooks that also see the replayed movie
    return save ? save.length : 0;
  }

  function dataRange() {
    const base = ex.__heap_base ? ex.__heap_base.value : 0;
    return [STACK_TOP, base || STACK_TOP];
  }
  function sp() { return ex.__stack_pointer ? ex.__stack_pointer.value : -1; }

  Object.defineProperties(session, {
    g: { get: () => g }, frame: { get: () => frameNo }, movie: { get: () => movie },
    exports: { get: () => ex }, memory: { get: () => memory },
    solar: { get: () => solar }, render: { get: () => render },
    solarLog: { get: () => [...solarAt].sort((a, b) => a[0] - b[0]).filter(([f]) => f < movie.length) },
  });
  Object.assign(session, {
    types,
    // Run gen(g, session) as a script from where the last run stopped. The first run
    // boots; a later one boots again and replays the movie up to the same frame (the
    // previous run's native stack was unwound), so the script starts where it left off.
    run(gen, { atBoundary = false } = {}) {
      stopped = null;
      resumeAtBoundary = atBoundary;
      const saveSize = boot();
      replay = movie.slice();
      movie.length = 0;
      script = null;
      pending = gen;
      try { runGame(ex, saveSize); } catch (e) { if (!(e instanceof Stop)) throw e; }
      const t = stopped;
      script = null;
      pending = null;
      if (!t || !t.done) throw new Error('the game stopped before the script finished');
      if (t.error) throw t.error;
      return t.result;
    },
    snapshot() {
      const [d0, d1] = dataRange();
      const s = sp();
      const parts = [[s, new Uint8Array(memory.buffer.slice(s, STACK_TOP))], [d0, new Uint8Array(memory.buffer.slice(d0, d1))]];
      for (const [a, n] of REGIONS) parts.push([a, new Uint8Array(memory.buffer.slice(a, a + n))]);
      // the movie itself, not just its length: another branch may have overwritten it
      return { frame: frameNo, sp: s, parts, movie: movie.length, keys: movie.slice(), solar, solarAt: new Map(solarAt) };
    },
    restore(snap) {
      if (snap.sp !== sp()) throw new Error(`restore at a different stack depth (sp ${sp()} vs ${snap.sp})`);
      const m = new Uint8Array(memory.buffer);
      for (const [a, bytes] of snap.parts) m.set(bytes, a);
      movie.length = 0;
      for (let i = 0; i < snap.movie; i++) movie.push(snap.keys[i]);
      frameNo = snap.frame;
      g.syncFrame(frameNo);
      solar = snap.solar;
      solarAt.clear();
      for (const [f, v] of snap.solarAt) solarAt.set(f, v);
      g.refresh();  // hooks set since the snapshot
    },
    setRender(on) { render = !!on; if (ex && ex.port_video_set_enabled) ex.port_video_set_enabled(render ? 1 : 0); },
    setCoverage(on, { clear = false, firstTicks = false } = {}) {
      if (clear) {
        session.coverageMap().fill(0);
        if (firstTicks) session.coverageTicks().fill(0);
      }
      // coverage and coverage_tick are words 16 and 17 of struct HookState.
      new DataView(memory.buffer).setUint32(ex.port_hook_state() + 16 * 4, on ? (firstTicks ? 2 : 1) : 0, true);
    },
    coverageMap() { return new Uint8Array(memory.buffer, ex.port_trace_map(), 0x800000); },
    coverageTicks() { return new Uint32Array(memory.buffer, COVERAGE_TICKS_BASE, 0x200000); },
    setCoverageTick(tick) { new DataView(memory.buffer).setUint32(ex.port_hook_state() + 17 * 4, tick, true); },
    setSolar(v) {
      if (!Number.isInteger(v) || v < 0 || v > 255) throw new RangeError('solar threshold must be an integer from 0 to 255');
      if (v === solar) return;
      solar = v;
      // Under a recorded schedule the change reaches the game at the ROM's handler count.
      if (!opts.solarIrqs) ex.port_game_set_solar(v);
      solarAt.set(frameNo, v);
    },
    // Lag VBlank replay: waits, VBlank handler entries, extra frames run, waits where the
    // port was already past the ROM's count, stalls (interrupts off). Null when not armed.
    lagStats() {
      if (!opts.vblanks) return null;
      const [waits, handlers, extra, ahead, stalled] = new Uint32Array(memory.buffer, ex.port_lag_stats(), 5);
      return { waits, handlers, extra, ahead, stalled };
    },
    // Solar interrupt replay: syncs, handler entries, calls driven, syncs where the port was
    // ahead, stalls, own timer interrupts not taken, syncs past the schedule, the first sync
    // the port missed (-1: none), nested calls delivered and nested calls the port could not
    // deliver where the ROM took them. Null when not armed.
    solarStats() {
      if (!opts.solarIrqs) return null;
      const [syncs, handlers, driven, ahead, stalled, skipped, overrun, first, nested, nestMissed] =
        new Uint32Array(memory.buffer, ex.port_solar_stats(), 10);
      return { syncs, handlers, driven, ahead, stalled, skipped, overrun, firstMiss: first - 1, nested, nestMissed };
    },
    pixels() { return new Uint16Array(memory.buffer, lastPixels, 240 * 160).slice(); },
    keyMask,
  });
  return session;
}

// PNG of an RGB555 frame.
export function png(rgb555) {
  const w = 240, h = 160, raw = Buffer.alloc((w * 3 + 1) * h);
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const c = rgb555[y * w + x], o = y * (w * 3 + 1) + 1 + x * 3, r = c & 31, gg = (c >> 5) & 31, b = (c >> 10) & 31;
    raw[o] = (r << 3) | (r >> 2); raw[o + 1] = (gg << 3) | (gg >> 2); raw[o + 2] = (b << 3) | (b >> 2);
  }
  const table = png.t || (png.t = Array.from({ length: 256 }, (_, n) => { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; return c >>> 0; }));
  const crc = (b) => { let c = 0xffffffff; for (const x of b) c = table[(c ^ x) & 255] ^ (c >>> 8); return (c ^ 0xffffffff) >>> 0; };
  const chunk = (t, d) => { const l = Buffer.alloc(4); l.writeUInt32BE(d.length); const td = Buffer.concat([Buffer.from(t), d]); const c = Buffer.alloc(4); c.writeUInt32BE(crc(td)); return Buffer.concat([l, td, c]); };
  const ih = Buffer.alloc(13); ih.writeUInt32BE(w, 0); ih.writeUInt32BE(h, 4); ih[8] = 8; ih[9] = 2;
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', ih), chunk('IDAT', zlibModule.deflateSync(raw, { level: 1 })), chunk('IEND', Buffer.alloc(0))]);
}
