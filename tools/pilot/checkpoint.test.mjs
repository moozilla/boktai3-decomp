// Incremental verification of the continuous playthrough (tools/pilot/checkpoint.mjs):
//   node --test tools/pilot/checkpoint.test.mjs
// Uses the first ~21,000 polls of the committed head movie: a prefix verified from
// power-on writes a checkpoint, the next stretch is verified from it, and a checkpoint
// that is corrupted (a flipped byte, or a game state changed and rehashed, in either
// engine's half) is caught.
import assert from 'node:assert/strict';
import crypto from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { test } from 'node:test';
import { root, runRom } from '../autopilot/lib/rom.mjs';

const fixture = ['baserom.gba', 'build/port/game/game.wasm', 'build/port/agent/types.json', 'build/emu/harness',
  'tools/portcov/recipes/pilot-continuous.json'].map(f => path.join(root, f));
const ready = fixture.every(f => fs.existsSync(f));

test('a segment verified from a checkpoint matches, and corrupted checkpoints are caught', { skip: !ready, timeout: 900_000 }, async () => {
  const work = fs.mkdtempSync(path.join(root, 'build/pilot-checkpoint-test-'));
  process.env.BOKTAI3_PILOT_CHECKPOINTS = path.join(work, 'checkpoints');
  const { findCheckpoint, writeCheckpoint, decodePort, encodePort, checkpointDir, sameGameState } = await import('./checkpoint.mjs');
  const { replay } = await import('./record.mjs');
  const { readRecipe } = await import('./recipe.mjs');
  const { erasedBattery } = await import('./continuous.mjs');
  const types = JSON.parse(fs.readFileSync(fixture[2], 'utf8'));
  const head = readRecipe(fixture[4]);
  // Two stretches in the Vanargand dream (Django is on the field there).
  const P1 = 19000, P2 = 21000;
  const F1 = head.readFrames[P1 - 1] + 1, F2 = head.readFrames[P2 - 1] + 1;
  const cut = (frames, start) => ({ save: erasedBattery(), movie: head.movie.slice(0, frames),
    readFrames: head.readFrames.filter(f => f < frames), solar: head.solar.filter(([f]) => f < frames), start });
  const dir = name => { const d = path.join(work, name); fs.mkdirSync(d); return d; };
  try {
    const a = cut(F1, 0);
    const first = await replay(a, dir('a'), { saveEnd: true });
    assert.equal(first.match, true, JSON.stringify(first.difference));
    writeCheckpoint({ ...a, frame: F1, poll: P1, romState: first.endState.rom, port: first.endState.port, verified: 'full', segment: 'test' });

    const b = cut(F2, F1);
    const find = (rejected = []) => findCheckpoint({ ...b, poll: P1, rejected });
    const checkpoint = find();
    assert.ok(checkpoint?.portSnapshot, 'the checkpoint and its port half are accepted');
    const t0 = performance.now();
    const next = await replay(b, dir('b'), { checkpoint, saveEnd: true });
    const incremental = performance.now() - t0;
    assert.equal(next.match, true, JSON.stringify(next.difference));
    assert.deepEqual(next.from, { poll: P1, frame: F1, port: true });
    assert.equal(next.ticks, P2 - P1);

    // The same stretch from power-on ends in a byte-identical ROM state: a full replay can
    // confirm a chain of checkpoints by its end state.
    const t1 = performance.now();
    const whole = await replay(b, dir('whole'), { saveEnd: true });
    const full = performance.now() - t1;
    assert.equal(whole.match, true);
    assert.ok(sameGameState(fs.readFileSync(whole.endState.rom), fs.readFileSync(next.endState.rom)), 'split and whole replays end in the same game state');
    console.log(`incremental ${(incremental / 1000).toFixed(1)} s, from power-on ${(full / 1000).toFixed(1)} s`);

    const cdir = checkpointDir(P1);
    const meta = JSON.parse(fs.readFileSync(path.join(cdir, 'meta.json'), 'utf8'));
    const rehash = (file, key) => {
      meta[key] = crypto.createHash('sha256').update(fs.readFileSync(file)).digest('hex');
      fs.writeFileSync(path.join(cdir, 'meta.json'), JSON.stringify(meta));
    };
    const romFile = path.join(cdir, 'rom.ss'), portFile = path.join(cdir, 'port.bin.gz');
    const romGood = fs.readFileSync(romFile), portGood = fs.readFileSync(portFile), metaGood = { ...meta };

    // 1. A flipped byte in the ROM state: the hash rejects the checkpoint.
    const flipped = Buffer.from(romGood);
    flipped[flipped.length >> 1] ^= 1;
    fs.writeFileSync(romFile, flipped);
    const rejected = [];
    assert.equal(find(rejected), null);
    assert.match(rejected[0].reason, /ROM state hash differs/);

    // 2. The ROM half holds another game state (Django's life changed), rehashed: the
    //    segment comparison reports the life field at the first poll.
    const ptr = (snap, symbol) => {
      const address = types.globals[symbol].addr;
      for (const [base, bytes] of snap.parts)
        if (address >= base && address + 4 <= base + bytes.length) return new DataView(bytes.buffer, bytes.byteOffset).getUint32(address - base, true);
      throw new Error('not in the snapshot: ' + symbol);
    };
    const port = decodePort(portGood, head.movie);
    const lifeAt = ptr(port, 'gPlayers') + types.types['struct Player'].fields.find(f => f.name === 'currentStatA').off;
    const poke = dir('poke');
    fs.writeFileSync(path.join(poke, 'script.txt'), `trace off\nloadstate ${path.join(poke, 'in.ss')}\npoke ${lifeAt.toString(16)}:2 1\nsavefull out.ss\n`);
    fs.writeFileSync(path.join(poke, 'in.ss'), romGood);
    runRom(path.join(poke, 'script.txt'), poke, { save: a.save, render: false });
    fs.writeFileSync(romFile, fs.readFileSync(path.join(poke, 'out.ss')));
    rehash(romFile, 'rom');
    const badRom = await replay(b, dir('bad-rom'), { checkpoint: find() });
    assert.equal(badRom.match, false);
    assert.equal(badRom.difference.tick, P1);
    assert.ok(badRom.difference.changes.life, JSON.stringify(badRom.difference));

    // 3. The port half changed the same way, rehashed: caught at the first poll too.
    fs.writeFileSync(romFile, romGood);
    Object.assign(meta, metaGood);
    for (const [base, bytes] of port.parts)
      if (lifeAt >= base && lifeAt < base + bytes.length) new DataView(bytes.buffer, bytes.byteOffset).setUint16(lifeAt - base, 1, true);
    fs.writeFileSync(portFile, encodePort(port));
    rehash(portFile, 'port');
    const badPort = await replay(b, dir('bad-port'), { checkpoint: find() });
    assert.equal(badPort.match, false);
    assert.ok(badPort.difference.changes.life, JSON.stringify(badPort.difference));

    // 4. Both halves changed alike (invisible to the segment comparison): the full replay
    //    from power-on ends in another ROM state than the chain built on the bad checkpoint.
    fs.writeFileSync(romFile, fs.readFileSync(path.join(poke, 'out.ss')));
    rehash(romFile, 'rom');
    const chained = await replay(b, dir('chained'), { checkpoint: find(), saveEnd: true });
    assert.equal(chained.match, true, 'both halves changed alike pass the segment comparison');
    assert.ok(!sameGameState(fs.readFileSync(chained.endState.rom), fs.readFileSync(whole.endState.rom)),
      'a chain built on a corrupted state does not reproduce the full replay');
  } finally {
    fs.rmSync(work, { recursive: true, force: true });
  }
});
