// Observe the same idle post-Continue poll on both engines for each pinned battery.
// Run from the repository root after generating build/saves/ and building the port.
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { openSession } from '../../port/agent/session.mjs';
import { clock, holdTicks, lux, runRom } from '../autopilot/lib/rom.mjs';

const bank = JSON.parse(fs.readFileSync('tools/portcov/bank.json', 'utf8'));
const { movies: { smoke } } = JSON.parse(fs.readFileSync('port/tests/verify-movies.json', 'utf8'));
const expand = runs => runs.flatMap(([key, frames]) => Array(frames).fill(key));
// The smoke movie's first nine runs reach Continue and wait for 300 neutral frames.
const movie = expand(smoke.keyRuns.slice(0, 9));
const keys = expand(smoke.tickKeyRuns.slice(0, 9));
const closing = keys.length - 1;
const input = 0x08219b24;
const out = 'build/portcov/bank-inventory';
const args = process.argv.slice(2);
const engine = args[0]?.startsWith('--engine=') ? args.shift().slice(9) : null;
const engines = { port: bootPort, rom: bootRom };
if (engine !== null && !Object.hasOwn(engines, engine)) throw new Error('Use --engine=port or --engine=rom');
const select = new Set(args);
for (const id of select) {
  if (!bank.some(row => row.checkpoint === id)) throw new Error(`Unknown checkpoint ${id}`);
}

// Match the RAM regions in the port and ROM reads. The selected slots and ID
// tables follow Player_RefreshActionEquipment and Inventory_GetEquipmentEntry.
const game = 0x02000710, vars = 0x02000708, player = 0x02000580;
const fields = [
  ['game', game, null, 4], ['vars', vars, null, 4], ['player', player, null, 4],
  ['scene', game, 0x5a4, 4], ['story', vars, 0x3c, 2], ['entrance', vars, 0x70, 2],
  ['selected', game, 0x50, 6], ['inventory', game, 0x68, 0x20],
  ['auxiliary', game, 0x90, 0x10], ['swords', game, 0x1c0, 0x100],
  ['frames', game, 0x4c0, 0x20], ['lenses', game, 0x828, 0x10],
];
const regions = fields.map(([, address, offset, length]) =>
  `${address.toString(16)}${offset === null ? '' : '+' + offset.toString(16)}:${length.toString(16)}`);
const bytes = fields.reduce((size, [, , , length]) => size + length, 0);

function describe(sample) {
  if (sample.length !== bytes) throw new Error(`Expected one ${bytes}-byte observation`);
  let offset = 0;
  const parts = Object.fromEntries(fields.map(([name, , , length]) => {
    const part = sample.subarray(offset, offset + length);
    offset += length;
    return [name, part];
  }));
  const hasGame = parts.game.readUInt32LE() !== 0;
  const hasVars = parts.vars.readUInt32LE() !== 0;
  const lookup = (index, count, get) => index >= 0 && index < count ? get(index) : null;
  const slot = hasGame ? parts.selected.readInt16LE() : null;
  const equipment = lookup(slot ?? -1, 16, index => parts.inventory.readInt16LE(index * 2));
  const sword = slot !== null && slot < 8
    ? lookup(equipment ?? -1, 16, index => parts.swords[index * 16]) : null;
  const frame = slot !== null && slot >= 8
    ? lookup(equipment ?? -1, 16, index => parts.frames.readInt16LE(index * 2) - 1) : null;
  const lensSlot = hasGame
    ? lookup(parts.selected.readInt16LE(4), 8, index => parts.auxiliary.readInt16LE(index * 2)) : null;
  const lens = lookup(lensSlot ?? -1, 8, index => parts.lenses.readInt16LE(index * 2));
  return { scene: hasGame ? parts.scene.readUInt32LE() : null,
    story: hasVars ? parts.story.readInt16LE() : null, entrance: hasVars ? parts.entrance.readInt16LE() : null,
    player: parts.player.readUInt32LE() !== 0, slot, sword: sword === 255 ? null : sword,
    frame: frame === -1 ? null : frame, lens: lens === -1 ? null : lens };
}

function observePort(g) {
  return Buffer.concat(fields.map(([, address, offset, length]) => {
    const base = offset === null ? address : g.u32(address);
    if (!base) return Buffer.alloc(length);
    if (base < 0x02000000 || base + offset + length > 0x02040000)
      throw new Error(`RAM region outside EWRAM at ${base.toString(16)}`);
    return Buffer.from(g.bytes(base + (offset ?? 0), length));
  }));
}

async function bootPort(save) {
  let sample, poll = 0;
  const session = await openSession({ save, time: clock, solar: lux, movie, onBoot(g) {
    g.on(input, () => {
      const actual = ~g.u16(0x04000130) & 0x3ff;
      if (actual !== keys[poll]) throw new Error(`Port input differs at poll ${poll}`);
      if (poll++ === closing) sample = observePort(g);
    });
  } });
  session.run(function* () {});
  if (poll !== keys.length) throw new Error(`Port reached ${poll} polls, expected ${keys.length}`);
  return describe(sample);
}

function bootRom(save, dir) {
  fs.mkdirSync(dir, { recursive: true });
  const script = path.join(dir, 'harness.txt');
  fs.writeFileSync(script, ['trace off', `rtc ${Date.parse(clock) / 1000}`, `lux ${lux}`,
    `fasttick ${input.toString(16)}`, `tickdump boot ${closing}:${closing + 1} ${regions.join(',')}`,
    ...holdTicks(keys), ''].join('\n'));
  runRom(script, dir, { save, render: false, timeout: 180_000 });
  return describe(fs.readFileSync(path.join(dir, 'boot.bin')));
}

for (const { checkpoint, sha256, scene, story, entrance } of bank) {
  if (select.size && !select.has(checkpoint)) continue;
  if (fs.existsSync('build/STOP')) {
    process.exitCode = 1;
    break;
  }
  const save = `build/saves/${checkpoint}.sav`;
  const row = { checkpoint, sha256, saved: { scene, story, entrance }, poll: closing };
  if (!fs.existsSync(save)) row.unavailable = 'battery is missing';
  else if (createHash('sha256').update(fs.readFileSync(save)).digest('hex') !== sha256)
    row.unavailable = 'battery digest differs';
  else {
    for (const name of engine === null ? Object.keys(engines) : [engine]) {
      try {
        row[name] = await engines[name](save, path.join(out, checkpoint));
      } catch (error) {
        row[name] = { error: error.message };
        process.exitCode = 1;
      }
    }
  }
  if (row.unavailable) process.exitCode = 1;
  console.log(JSON.stringify(row));
}
