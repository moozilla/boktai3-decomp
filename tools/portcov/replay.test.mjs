import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { test } from 'node:test';
import { root } from '../testbench/support.mjs';
import { ACTOR_HP_OFFSET, HEADER_BYTES, sampleSize } from './projection.mjs';

const game = path.join(root, 'build/port/game');
const wasm = path.join(game, 'game-blocks.wasm');
const trace = path.join(game, 'trace-blocks.json');
const save = path.join(root, 'build/portcov/bank/0044.sav');
const harness = path.join(root, 'build/emu/harness');
const fixture = path.join(root, 'port/tests/verify-movies.json');
const haveRuntime = [wasm, trace, save, harness].every(file => fs.existsSync(file));

test('dual staging passes, then input, HP and closing-observation edits fail', { skip: !haveRuntime }, () => {
  const movie = JSON.parse(fs.readFileSync(fixture)).movies.smoke;
  movie.commands = [{ afterTick: 1710, op: 'callproc', procedure: 1 }];
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/staged-test-'));
  const functions = path.join(out, 'functions.json');
  fs.writeFileSync(functions, JSON.stringify(JSON.parse(fs.readFileSync(trace)).entries.map(e => e.trace)));
  execFileSync(process.execPath, ['tools/portcov/run.mjs', 'run', out], {
    cwd: root, env: { ...process.env, BOKTAI3_HARNESS: harness },
    input: JSON.stringify({ kind: 'movie', movie, save, portcov: { wasm, trace, functions } }),
    timeout: 45_000,
  });
  const result = JSON.parse(fs.readFileSync(path.join(out, 'measurement.json')));
  const log = fs.readFileSync(path.join(out, 'rom/harness.log'), 'utf8');
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.equal(result.rom.through, movie.ticks - 1);
  assert.ok(result.rom.entries.includes(0x0821AD08));
  assert.match(log, /^portcov-v2 complete 1842 1$/m);

  const expected = fs.readFileSync(path.join(out, 'rom/portcov-expected.bin'));
  const script = fs.readFileSync(path.join(out, 'rom/harness.txt'), 'utf8').replace(' trace\n', ' check\n');
  function check(name, inputs, samples, want) {
    const dir = path.join(out, name);
    fs.mkdirSync(dir);
    const command = path.join(dir, 'harness.txt');
    fs.writeFileSync(command, inputs);
    fs.writeFileSync(path.join(dir, 'portcov-expected.bin'), samples);
    const output = execFileSync(harness, [path.join(root, 'baserom.gba'), command, dir], {
      env: { ...process.env, BOKTAI3_SAV: save, BOKTAI3_HEADLESS: '1',
        BOKTAI3_EXEC_ONLY: '1', BOKTAI3_NO_COVERAGE: '1' },
      timeout: 20_000, encoding: 'utf8',
    });
    assert.match(output, want);
  }
  check('missing-close', script.replace(/(holdt \S+ )(\d+)\n$/, (_, hold, count) => `${hold}${Number(count) - 1}\n`),
    expected, /^portcov-v2 error 1841 1$/m);
  check('different-keys', script.replace('holdt NONE 942', 'holdt A 942'), expected, /^portcov-v2 different 1 0$/m);
  const hp = Buffer.from(expected);
  let offset = 0, actorPoll = 0;
  while (offset < hp.length && !hp[offset + 19]) {
    const size = sampleSize(hp, offset);
    assert.ok(size);
    offset += size;
    actorPoll++;
  }
  assert.ok(offset < hp.length, 'fixture must contain a live room actor');
  hp[offset + HEADER_BYTES + ACTOR_HP_OFFSET] ^= 1;
  const stageCount = Number(actorPoll > movie.commands[0].afterTick);
  check('different-hp', script, hp, new RegExp(`^portcov-v2 different ${actorPoll + 1} ${stageCount}$`, 'm'));
});
