// Replay the opening only. The two explicit batteries are regression controls.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { openSession } from '../../../port/agent/session.mjs';
import { clock, holdTicks, lux, runRom } from '../../autopilot/lib/rom.mjs';

const recipe = JSON.parse(fs.readFileSync('tools/portcov/recipes/t77.json'));
const movie = [];
for (const [key, count] of recipe.keyRuns) {
  movie.push(...Array(Math.min(count, 1649 - movie.length)).fill(key));
  if (movie.length === 1649) break;
}
assert.equal(recipe.save, null);
assert.ok(recipe.solar.every(([frame]) => frame >= movie.length));
const skipped = new Set(recipe.skipPollFrames);
const ticks = movie.filter((_, frame) => !skipped.has(frame));
assert.equal(ticks.length, 1633);
const out = 'build/portcov/t77-eeprom';
fs.mkdirSync(out, { recursive: true });

for (const mode of ['implicit', 'erased', 'marker']) {
  const dir = path.join(out, mode);
  fs.mkdirSync(dir, { recursive: true });
  let save;
  if (mode !== 'implicit') {
    const data = Buffer.alloc(8192, 0xff);
    // Block 146 supplies the second read. Story is byte 60 in its output.
    if (mode === 'marker') data.writeUInt16BE(0x1234, 153 * 8 + 2);
    save = path.join(dir, 'input.sav');
    fs.writeFileSync(save, data);
  }

  let count = 0;
  const port = [];
  const session = await openSession({ wasm: process.argv[2], movie, save, time: clock, solar: lux,
    onBoot(g, s) {
      g.on('Input_UpdatePadStates', () => {
        if (count++ < 1631) return;
        const vars = g.u32(0x02000708);
        assert.ok(vars >= 0x02000000 && vars + 62 <= 0x02040000);
        port.push({ frame: s.frame, scene: g.u32(g.u32(0x02000710) + 0x5a4),
          keys: ~g.u16(0x04000130) & 1023, story: g.s16(vars + 60) });
      });
    },
  });
  session.run(function* () {});
  assert.equal(count, ticks.length);
  assert.deepEqual(port.map(p => p.frame), [1641, 1648]);

  // Switch to instruction probes just before the two reads. The store in
  // Eeprom_ReadBlock is STRH r1,[r5]. No port data goes into this process.
  const script = path.join(dir, 'harness.txt');
  fs.writeFileSync(script, ['trace off', 'rtc ' + Date.parse(clock) / 1000, 'lux ' + lux,
    'fasttick 8219b24', 'tickdump polls 1631:1633 2000708:4,2000708+3c:2,2000710+5a4:4,keyinput',
    ...holdTicks(ticks.slice(0, -3)), 'probe read 0822f10c', 'probe store 08248746',
    ...holdTicks(ticks.slice(-3)), ''].join('\n'));
  runRom(script, dir, { save, render: false });
  const ram = fs.readFileSync(path.join(dir, 'polls.bin'));
  assert.equal(ram.length, 24);
  const vars = ram.readUInt32LE(0);
  assert.ok(vars >= 0x02000000 && vars + 1024 <= 0x02040000);
  assert.equal(ram.readUInt32LE(12), vars);
  for (const [i, p] of port.entries()) {
    assert.equal(p.scene, 1470);
    assert.equal(ram.readUInt32LE(12 * i + 6), p.scene);
    assert.equal(p.keys, 0);
    assert.equal(~ram.readUInt16LE(12 * i + 10) & 1023, p.keys);
  }
  assert.equal(port[0].story, 1);
  assert.equal(ram.readInt16LE(4), 1);

  const [header, ...rows] = fs.readFileSync(path.join(dir, 'probes.tsv'), 'utf8').trimEnd().split('\n');
  const fields = header.split('\t');
  const reads = [], stores = new Map(), boundary = new Map();
  for (const line of rows) {
    const row = line.split('\t');
    const reg = name => parseInt(row[fields.indexOf(name)], 16);
    if (row[fields.indexOf('probe')] === 'read') {
      assert.equal(reg('r1'), vars);
      assert.equal(reg('r2'), 1024);
      reads.push(reg('r0'));
    } else if (reads.at(-1) === 17 && [63, 64].some(b => reg('r5') === vars + (b - 17) * 8)) {
      boundary.set(17 + (reg('r5') - vars) / 8, reg('r1') & 0xffff);
    } else if (reg('r5') === vars + 60) {
      const block = reads.at(-1);
      if (!stores.has(block)) stores.set(block, []);
      stores.get(block).push(reg('r1') & 0xffff);
    }
  }
  assert.deepEqual(reads, [17, 146]);
  const romStory = ram.readInt16LE(16);
  assert.deepEqual(stores.get(17), Array(8).fill(0xffff));
  assert.deepEqual(stores.get(146), Array(8).fill(romStory & 0xffff));
  assert.deepEqual([...boundary.keys()], [63, 64]);
  console.log(mode, 'ROM blocks 63 and 64 (low halfword)', [...boundary.values()]);
  if (save) {
    assert.deepEqual([...boundary.values()], [0xffff, 0xffff]);
    const expected = mode === 'marker' ? 0x1234 : -1;
    assert.equal(port[1].story, expected);
    assert.equal(romStory, expected);
  }
  console.log(mode, 'poll 1632 story: port', port[1].story, 'ROM', romStory);
}
