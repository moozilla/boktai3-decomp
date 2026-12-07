// Verified checkpoints of the continuous playthrough (tools/pilot/continuous.mjs).
//
// A checkpoint is the state of both engines at the end of a verified prefix of the
// head movie: after the frame that held poll `poll - 1`, at the port's VBlank wait of
// frame `frame` (the movie's length then). It has two halves, written by the same
// verification run that compared the prefix's last segment poll by poll:
//   rom.ss       the mGBA harness's `savefull` state (CPU, hardware, cartridge save data)
//   port.bin.gz  the port session's snapshot (port/agent/session.mjs: the live wasm stack,
//                the module's data and the GBA regions)
//   meta.json    frame, poll, the lux in effect, SHA-256 of the movie prefix (keys and
//                sensor log), of each half and of the game.wasm that wrote the port half,
//                and how the prefix was verified ('segment': from the previous checkpoint;
//                'full': from power-on).
// The next segment's ROM check starts from it instead of power-on. A checkpoint is used
// only when every hash agrees with the head (the movie prefix, both files, the wasm);
// otherwise the check falls back to power-on. A state that hashes right but is wrong
// (written by a broken check) is caught by the comparison of the next segment when the two
// halves disagree, and in every case by the periodic full replay from power-on, which
// rewrites the checkpoint from scratch and must reproduce the same ROM state bytes.
import crypto from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import zlib from 'node:zlib';
import { lux as initialLux, root } from '../autopilot/lib/rom.mjs';

// BOKTAI3_PILOT_CHECKPOINTS: another directory (tests).
export const CHECKPOINTS = process.env.BOKTAI3_PILOT_CHECKPOINTS ? path.resolve(process.env.BOKTAI3_PILOT_CHECKPOINTS) :
  path.join(root, 'build/pilot/continuous/checkpoints');
const sha = bytes => crypto.createHash('sha256').update(bytes).digest('hex');
const wasmFile = wasm => wasm ? path.resolve(wasm) : path.join(root, 'build/port/game/game.wasm');
export const wasmSha = wasm => sha(fs.readFileSync(wasmFile(wasm)));

// The movie prefix a checkpoint stands for: keys of frames [0, frame) and the sensor
// changes before `frame`.
export function prefixSha(movie, solar, frame) {
  const keys = Buffer.from(Uint16Array.from(movie.slice(0, frame)).buffer);
  return sha(Buffer.concat([keys, Buffer.from(JSON.stringify(solar.filter(([f]) => f < frame)))]));
}

// The lux the ROM script has set when poll `poll` runs (tools/pilot/record.mjs romScript
// changes the sensor before the first poll at or after the change's frame).
export function luxAtPoll(solar, readFrames, poll) {
  let value = initialLux;
  for (const [frame, v] of solar) {
    const at = readFrames.findIndex(f => f >= frame);
    if ((at === -1 ? readFrames.length : at) <= poll) value = v;
  }
  return value;
}

// Port snapshot <-> bytes. The movie keys are not stored: they are the head movie's.
export function encodePort(snap) {
  const header = { frame: snap.frame, sp: snap.sp, movie: snap.movie, solar: snap.solar, solarAt: [...snap.solarAt],
    parts: snap.parts.map(([address, bytes]) => [address, bytes.length]) };
  const body = Buffer.concat(snap.parts.map(([, bytes]) => Buffer.from(bytes.buffer, bytes.byteOffset, bytes.length)));
  const head = Buffer.from(JSON.stringify(header));
  const size = Buffer.alloc(4);
  size.writeUInt32LE(head.length);
  return zlib.gzipSync(Buffer.concat([size, head, body]), { level: 1 });
}

export function decodePort(gz, movie) {
  const raw = zlib.gunzipSync(gz);
  const length = raw.readUInt32LE(0);
  const header = JSON.parse(raw.subarray(4, 4 + length).toString());
  let at = 4 + length;
  const parts = header.parts.map(([address, n]) => {
    const bytes = new Uint8Array(raw.buffer, raw.byteOffset + at, n).slice();
    at += n;
    return [address, bytes];
  });
  return { frame: header.frame, sp: header.sp, parts, movie: header.movie, keys: movie.slice(0, header.movie),
    solar: header.solar, solarAt: new Map(header.solarAt) };
}

// The parts of an mGBA savestate (include/mgba/internal/gba/serialize.h) the game can see:
// CPU, timers, DMA, GPIO (RTC, solar sensor), save chip state, I/O other than sound and
// serial, palette, OAM, VRAM, IWRAM, EWRAM, and the cartridge save data after it. A replay
// that went through a savestate differs from an unbroken one only in mGBA's audio framer
// and rendered-sample buffers, the sound registers and RCNT (measured: 17 bytes, all there).
const GAME_STATE = [[0x20, 0x130], [0x200, 0x370], [0x400, 0x460], [0x4b0, 0x520], [0x560, 0x800], [0x800, Infinity]];
export function sameGameState(a, b) {
  if (a.length !== b.length) return false;
  return GAME_STATE.every(([from, to]) => a.subarray(from, Math.min(to, a.length)).equals(b.subarray(from, Math.min(to, b.length))));
}

export const checkpointDir = poll => path.join(CHECKPOINTS, `poll-${String(poll).padStart(7, '0')}`);

// Store a verified end state. romState: the harness's savefull file; port: a session
// snapshot taken at frame `frame` (or null when the port half is unavailable).
export function writeCheckpoint({ movie, solar, readFrames, frame, poll, romState, port, wasm, verified, segment }) {
  const dir = checkpointDir(poll);
  fs.mkdirSync(dir, { recursive: true });
  const rom = fs.readFileSync(romState);
  fs.writeFileSync(path.join(dir, 'rom.ss'), rom);
  let portSha = null;
  if (port) {
    if (port.frame !== frame) throw new Error(`Port snapshot at frame ${port.frame}, expected ${frame}`);
    const bytes = encodePort(port);
    fs.writeFileSync(path.join(dir, 'port.bin.gz'), bytes);
    portSha = sha(bytes);
  }
  const meta = { frame, poll, lux: luxAtPoll(solar, readFrames, poll), prefix: prefixSha(movie, solar, frame),
    rom: sha(rom), port: portSha, wasm: port ? wasmSha(wasm) : null, verified, segment, at: new Date().toISOString() };
  fs.writeFileSync(path.join(dir, 'meta.json'), JSON.stringify(meta, null, 2) + '\n');
  return meta;
}

// The newest checkpoint at or before `poll` whose hashes all agree with this movie.
// Returns null (with the reasons in `rejected`) when there is none.
export function findCheckpoint({ movie, solar, readFrames, poll, wasm, rejected = [] }) {
  if (!fs.existsSync(CHECKPOINTS)) return null;
  const dirs = fs.readdirSync(CHECKPOINTS).filter(d => /^poll-\d+$/.test(d))
    .map(d => Number(d.slice(5))).filter(n => n <= poll).sort((a, b) => b - a);
  for (const n of dirs) {
    const dir = checkpointDir(n);
    const reason = why => { rejected.push({ poll: n, reason: why }); };
    let meta;
    try { meta = JSON.parse(fs.readFileSync(path.join(dir, 'meta.json'), 'utf8')); } catch { reason('no meta'); continue; }
    if (meta.poll !== n || readFrames[n - 1] === undefined || meta.frame <= readFrames[n - 1] ||
        (readFrames[n] !== undefined && meta.frame > readFrames[n])) { reason('frame and poll disagree with the movie'); continue; }
    if (meta.prefix !== prefixSha(movie, solar, meta.frame)) { reason('movie prefix differs'); continue; }
    if (meta.lux !== luxAtPoll(solar, readFrames, n)) { reason('lux differs'); continue; }
    const romPath = path.join(dir, 'rom.ss');
    if (!fs.existsSync(romPath) || sha(fs.readFileSync(romPath)) !== meta.rom) { reason('ROM state hash differs'); continue; }
    let port = null;
    const portPath = path.join(dir, 'port.bin.gz');
    if (meta.port && fs.existsSync(portPath) && meta.wasm === wasmSha(wasm)) {
      const bytes = fs.readFileSync(portPath);
      if (sha(bytes) !== meta.port) { reason('port state hash differs'); continue; }
      port = decodePort(bytes, movie);
      if (port.frame !== meta.frame) { reason('port state frame differs'); continue; }
    } else rejected.push({ poll: n, reason: 'port half unusable (other wasm); the port replays from power-on' });
    return { ...meta, dir, romState: romPath, portSnapshot: port };
  }
  return null;
}
