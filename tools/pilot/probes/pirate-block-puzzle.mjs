// Probe (play24): 4729's saved, staged block puzzle (script listing 4727) on the way to the green
// key (item 46, floor of 4780). Bank 0042 starts in 4729 at stage r708[0x14b] = 2.
// node tools/pilot/probes/probe.mjs tools/pilot/probes/pirate-block-puzzle.mjs
// Env: BANK (default 0042), OPS: steps separated by spaces, each one of
//   nav:CX,CZ    navigate to the center of cell (CX,CZ) (pushes off)
//   walk:CX,CZ   walk straight toward that cell's center for up to 90 frames
//   push:NAME:DIR  push block NAME (hex) north/east/south/west (p.pushBlock)
//   hit:DIR      face DIR and strike once
//   door:CDnn    navigate into that door box
// STUDY=1 prints blocks, trap boxes and the grid by level (blocks included) and stops.
import { untilControl, guardedNavigate, clearRoom, foes, rideLift } from '../story.mjs';
import { ridePlatform } from './pirate-sword-route.mjs';

const OPS = (process.env.OPS ?? '').split(/\s+/).filter(Boolean);
const center = c => c * 256 + 128;

export default {
  id: 'probe-pirate-block-puzzle',
  save: `build/saves/${process.env.BANK ?? '0042'}.sav`,
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    p.beginSegment();
    yield* p.wait(60);
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const r708 = () => p.u32(0x02000708);
    const flags = () => { const r = r708(); return [u8(r + 0x14b), u8(r + 0x14c), u8(r + 0x14d), (u8(r + 0x6b) >> 7) & 1].join('/'); };
    const cell = () => p.position && `(${p.position.x >> 8},${p.position.z >> 8})y${p.position.y}`;
    const show = tag => console.log('t', p.tick, tag, p.scene, 'life', p.life, cell(), 'stages', flags(),
      p.blocks().map(b => `${b.name.toString(16)}:${b.kind}@${b.x},${b.z}^${b.top}h${b.health}`).join(' '),
      foes(p).map(e => `${e.kind}:${e.life}@${e.x},${e.z}`).join(','));
    show('start');
    if (process.env.STUDY) {
      console.log('boxes', JSON.stringify(p.lib.boxes()));
      const g = p.grid();
      if (g) for (let z = 0; z < g.h; z++) console.log('grid', String(z).padStart(2), Array.from({ length: g.w }, (_, x) => { const c = g.cells[z * g.w + x]; return c.flags & 1 ? '#' : (c.slope ? 'sS'[c.kind - 1] ?? '?' : '') + String(c.level); }).map(s => s.padStart(2)).join(''));
      yield* p.screenshot('study.png');
      return false;
    }
    for (const op of OPS) {
      const [verb, a, b] = op.split(':');
      let r;
      if (verb === 'nav') { const [x, z] = a.split(',').map(Number); r = yield* p.navigate([center(x), center(z)], { frames: 1500, tolerance: 40 }); r = r.reason ?? r.reached; }
      else if (verb === 'walk') { const [x, z] = a.split(',').map(Number); r = yield* p.walkTo(center(x), center(z), { frames: 90, tolerance: 16 }); }
      else if (verb === 'push') r = yield* p.pushBlock(parseInt(a, 16), b);
      else if (verb === 'nudge') {
        // Push on from where Django stands until block a reaches cell b (p.pushBlock judges a
        // push by its start cell emptying, which never happens when it slides off a block
        // below it).
        const [x, z] = op.split(':')[3].split(',').map(Number), name = parseInt(a, 16);
        const there = () => p.blocks().some(k => k.name === name && k.x === x && k.z === z);
        const blk = p.blocks().find(k => k.name === name);
        const [dx, dz] = { north: [0, -1], south: [0, 1], east: [1, 0], west: [-1, 0] }[b];
        if (blk && ((p.position.x >> 8) !== blk.x - dx || (p.position.z >> 8) !== blk.z - dz))
          yield* p.navigate([center(blk.x - dx), center(blk.z - dz)], { frames: 1500, tolerance: 40 });
        if (blk) yield* p.walkTo(center(blk.x - dx), center(blk.z - dz), { frames: 60, tolerance: 8 });
        if (process.env.DEBUG) console.log('nudge from', JSON.stringify(p.position));
        for (let t = 0; t < 180 && !there(); t += 4) yield* p.hold({ north: 'up+right', east: 'down+right', south: 'down+left', west: 'up+left' }[b], 4);
        r = there();
      }
      else if (verb === 'hit') { yield* p.face(a); yield* p.strike(null); yield* p.wait(30); }
      else if (verb === 'door') {
        const from = p.scene;
        for (let n = 0; n < 4 && p.scene === from; n++) {
          r = yield* guardedNavigate(p, a, { frames: 2400, eventWait: 40 });
          if (p.scene === from && r.reason === 'no path' && !foes(p).length)
            if (!(yield* rideLift(p, a))) yield* ridePlatform(p, a);
          if (p.scene === from && foes(p).length) yield* clearRoom(p, { frames: 2400 });
        }
        r = p.scene === from ? (r.reason ?? 'stuck') : p.scene;
      } else if (verb === 'keydoor') {
        // A key door (4637's CD24, door id 16, key item 46): A at the door, then through.
        const box = p.observe().doors.find(d => d.name === a);
        yield* guardedNavigate(p, a, { frames: 2400, eventWait: 40 });
        yield* p.interact({ x: (box.x0 + box.x1) / 2, z: (box.z0 + box.z1) / 2 });
        yield* untilControl(p, { limit: 1200 });
        console.log('keydoor', JSON.stringify(p.position), 'key', p.lib.bags().valuables.includes(46));
        const from = p.scene;
        for (let n = 0; n < 3 && p.scene === from; n++) yield* guardedNavigate(p, a, { frames: 2400, eventWait: 40 });
        r = p.scene === from ? 'stuck' : p.scene;
      } else if (verb === 'go') {
        // Straight to a door box, not guarded (enemies may follow).
        const from = p.scene;
        r = yield* p.navigate(a, { frames: 2400, eventWait: 40 });
        r = p.scene === from ? (r.reason ?? 'stuck') : p.scene;
      } else if (verb === 'mark') { p.checkpoint('mark'); r = 'mark'; }
      else if (verb === 'back') { p.rewind('mark'); r = 'back'; }
      else if (verb === 'study') {
        console.log('platforms', JSON.stringify(p.platforms()));
        console.log('boxes', JSON.stringify(p.lib.boxes()));
        const g = p.grid();
        if (g) for (let z = 0; z < g.h; z++) console.log('grid', String(z).padStart(2), Array.from({ length: g.w }, (_, x) => { const c = g.cells[z * g.w + x]; return c.flags & 1 ? '#' : (c.slope ? 'sS'[c.kind - 1] ?? '?' : '') + String(c.level); }).map(s => s.padStart(2)).join(''));
        yield* p.screenshot(`study-${p.scene}.png`);
        return false;
      } else if (verb === 'obs') {
        const o = p.observe();
        console.log('obs', JSON.stringify(Object.fromEntries(Object.entries(o).filter(([k]) => !['bags', 'menu', 'hazards', 'projectiles'].includes(k)))).slice(0, 3000));
        const r = p.u32(0x02000708);
        console.log('r708[0xec..0x10b]', Array.from({ length: 32 }, (_, i) => u8(r + 0xec + i).toString(16)).join(' '));
        console.log('r708[0x41..0x60]', Array.from({ length: 32 }, (_, i) => u8(r + 0x41 + i).toString(16)).join(' '));
        console.log('tasks', p.tasks().filter(t => !t.dead).map(t => t.update).join(' '));
      } else if (verb === 'pick') {
        // An item on the floor: walk to it and press A (a = X,Z world coordinates).
        const [x, z] = a.split(',').map(Number);
        // The key is in a chest (p.observe().chests): the autopilot's collect opens it.
        const c = yield* p.lib.collect(x, z, {});
        console.log('collect', JSON.stringify(c), JSON.stringify(p.observe().chests));
        yield* untilControl(p, { limit: 1200 });
        r = p.lib.bags().valuables.includes(46);
      }
      yield* untilControl(p, { limit: 600 });
      yield* p.wait(10);
      show(`${op} -> ${JSON.stringify(r)}`);
      if (process.env.SHOTS) yield* p.screenshot(`op-${p.tick}.png`);
      if ((r === false || r === 'no path' || r === 'stuck') && !process.env.GOON) return false;
    }
    return true;
  },
};
