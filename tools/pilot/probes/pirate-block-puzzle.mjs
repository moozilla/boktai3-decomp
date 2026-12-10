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
import { untilControl, guardedNavigate, clearRoom, foes, nearest, rideLift, ridePlatform } from '../story.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';
import { toward } from '../pilot.mjs';

import fs from 'node:fs';

const OPS = (process.env.OPS ?? '').split(/\s+/).filter(Boolean);
const center = c => c * 256 + 128;

export default {
  id: 'probe-pirate-block-puzzle',
  save: `build/saves/${process.env.BANK ?? '0042'}.sav`,
  rawBattery: true,
  *play(p) {
    if (process.env.PREFIX) {
      // (play25) PREFIX=RECIPE PREFIX_SCENE=N: replay that recipe's pad input (from power-on)
      // until Django stands in scene N, then the OPS.
      const movie = JSON.parse(fs.readFileSync(`tools/portcov/recipes/${process.env.PREFIX}.json`));
      const room = Number(process.env.PREFIX_SCENE);
      for (const [mask, count] of movie.keyRuns) {
        yield* p.hold(mask, count);
        if (p.scene === room && p.position) break;
      }
      p.beginSegment();
      yield* p.wait(30);
    } else {
      yield* p.continueSave();
      p.beginSegment();
      yield* p.wait(60);
    }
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
        // A key door (4637's CD24, door id 16, key item 46): from the cell on side b of the box
        // (north/east/south/west), A facing the door, then through.
        const box = p.observe().doors.find(d => d.name === a);
        const side = b ?? 'south';
        const [dx, dz] = { north: [0, -1], south: [0, 1], east: [1, 0], west: [-1, 0] }[side];
        const fx = (box.x0 >> 8) + dx, fz = (box.z0 >> 8) + dz;
        yield* p.navigate([center(fx), center(fz)], { frames: 2400, eventWait: 40, tolerance: 40 });
        yield* p.walkTo(center(fx), center(fz), { frames: 60, tolerance: 8 });
        yield* p.hold({ north: 'down+left', south: 'up+right', east: 'up+left', west: 'down+right' }[side], 2);
        yield* p.tap('a');
        yield* untilControl(p, { limit: 1200 });
        console.log('keydoor', JSON.stringify(p.position), 'key', p.lib.bags().valuables.includes(46));
        const from = p.scene;
        for (let n = 0; n < 3 && p.scene === from; n++) yield* p.navigate(a, { frames: 2400, eventWait: 40 });
        r = p.scene === from ? 'stuck' : p.scene;
      } else if (verb === 'go') {
        // Straight to a door box, not guarded (enemies may follow).
        const from = p.scene;
        r = yield* p.navigate(a, { frames: 2400, eventWait: 40 });
        r = p.scene === from ? (r.reason ?? 'stuck') : p.scene;
      } else if (verb === 'clear') {
        r = yield* clearRoom(p, { frames: Number(a ?? 2400) });
        r = JSON.stringify(r);
      } else if (verb === 'watch' || verb === 'fight' || verb === 'evade') {
        // The Sword (list 8, Sword_DestroyTask): log every change of its state for a frames,
        // standing still (watch) or under clearRoom (fight).
        const name = v => (v ? p.lib.session.g.name(v >>> 0) : '-');
        const sword = () => {
          for (let t = p.u32(0x03005280 + 8 * 8), n = 0; t && n < 512; t = p.u32(t + 4), n++)
            if (!(p.u16(t + 0x12) & 1) && ((p.u32(t + 0xc) & ~1) >>> 0) === 0x080f6718) return t;
          return 0;
        };
        const state = () => {
          const t = sword();
          if (!t) return 'none';
          const parts = [0, 1, 2, 3].map(i => name(p.u32(t + 0x4bc + i * 0x194 + 0x164)).replace('Sword_', '') + '/' + name(p.u32(t + 0x4bc + i * 0x194 + 0x17c)).replace('Sword_', '') +
            '/a' + (p.u16(t + 0x4bc + i * 0x194 + 0x11e) & 0xff));
          return `hp ${p.u16(t + 0x7e) << 16 >> 16} upd ${name(p.u32(t + 0xcc8))} atk ${name(p.u32(t + 0xce8))} parts ${parts.join(',')}`;
        };
        // Committed events only: trial frames rewind (drop events at or after the tick).
        const events = [];
        const n = Number(a ?? 1200);
        const hilt = q => q.observe().enemies.find(e => e.kind === 'Sword');
        const log = () => {
          while (events.length && events[events.length - 1].tick >= p.tick) events.pop();
          const st = state(), h = hilt(p);
          if (!events.length || events[events.length - 1].st !== st)
            events.push({ tick: p.tick, st, text: `sword ${p.tick} life ${p.life} d ${h && p.position ? Math.round(Math.hypot(h.x - p.position.x, h.z - p.position.z)) : '-'} ${st}` });
        };
        p.onSample = () => log();
        if (verb === 'watch') for (let i = 0; i < n; i += 4) yield* p.wait(4);
        else if (verb === 'evade') {
          // Dodge only (the lookahead's safest move each step), no attack; b = a distance: close
          // in on the hilt on clear steps while farther than b.
          const near = Number(b ?? 0);
          p.beginFight('Sword (evade)');
          r = yield* lookaheadFight(p, { target: () => null, done: () => false, frames: n, horizon: 50,
            approach: q => { const h = hilt(q); return near && h && q.position && Math.hypot(h.x - q.position.x, h.z - q.position.z) > near ? toward(q.position, h) : null; } });
          p.endFight(true);
          r = JSON.stringify(r);
        } else if (verb === 'blades') {
          // Strike the armed blades (not the hilt) until none is left armed.
          const blades = q => (hilt(q)?.blades ?? []).filter(x => x.armed && !/FlashingExit/.test(x.update ?? ''));
          r = yield* clearRoom(p, { frames: n, done: q => !blades(q).length, target: q => nearest(q, blades(q)),
            approach: q => { const t = nearest(q, blades(q)); return t && q.position ? toward(q.position, t) : null; } });
        }
        // fight:N[:HORIZON[:ATTACKHORIZON]]: clearRoom's lookahead horizons (defaults 50, 90).
        else r = yield* clearRoom(p, { frames: n, ...(b && { horizon: Number(b) }), ...(op.split(':')[3] && { attackHorizon: Number(op.split(':')[3]) }) });
        p.onSample = null;
        for (const v of events) console.log(v.text);
        r = `${r} ${state()}`;
      } else if (verb === 'foes') {
        // (play25) Log every change of each enemy's control callback, mode/phase/behavior and
        // life for a frames: b = stand (wait), evade (lookahead, no target), fight (clearRoom),
        // near (stay about c units from the nearest foe, facing it, no attack).
        const n = Number(a ?? 1200);
        // Trial frames (the lookahead) rewind: drop events at or after the current tick before
        // logging, print the committed ones at the end.
        const events = [];
        const log = () => {
          while (events.length && events[events.length - 1].tick >= p.tick) events.pop();
          for (const e of p.observe().enemies) {
            const st = `${e.kind}/k${p.u16(e.id + 0x98) & 0xff} ${e.tell} m${e.mode}/${e.phase}/${e.behavior} c${e.control} hp ${e.life}`;
            const last = events.findLast(v => v.id === e.id);
            if (!last || last.st !== st) events.push({ tick: p.tick, id: e.id, st, text: `foe ${p.tick} ${e.id.toString(16)} (${e.x >> 8},${e.z >> 8}) ${st} life ${p.life} at (${p.position.x >> 8},${p.position.z >> 8})` });
          }
        };
        p.onSample = () => log();
        if (!['fight', 'half', 'kill'].includes(b)) p.beginFight(`foes ${b}`);
        if (b === 'evade') r = JSON.stringify(yield* lookaheadFight(p, { target: () => null, done: () => false, frames: n, horizon: 50 }));
        else if (b === 'fight') r = JSON.stringify(yield* clearRoom(p, { frames: n }));
        else if (b === 'half') {
          // Fight until every foe is at or below c life (default 209: half a Skeleton's 418).
          const lim = Number(op.split(':')[3] ?? 209);
          r = JSON.stringify(yield* clearRoom(p, { frames: n, done: q => foes(q).every(e => e.life <= lim),
            target: q => nearest(q, foes(q).filter(e => e.life > lim)) }));
        } else if (b === 'goto') {
          const [x, z] = op.split(':')[3].split(',').map(Number);
          r = JSON.stringify(yield* p.navigate([center(x), center(z)], { frames: n, tolerance: 40 }));
        }
        else if (b === 'kill') {
          // Fight only the foes of category c until none is left.
          const cat = Number(op.split(':')[3]);
          const mine = q => foes(q).filter(e => (q.u16(e.id + 0x98) & 0xff) === cat);
          r = JSON.stringify(yield* clearRoom(p, { frames: n, done: q => !mine(q).length, target: q => nearest(q, mine(q)) }));
        } else if (b === 'bait') {
          // Walk up to the nearest foe of category c until its control is the close swing
          // (SceneActorReaction_TickQueuedContact), then d = retreat (walk 600 away for 40
          // frames: the swing misses) or take (stand: the swing lands).
          const [, , , cat, how = 'retreat'] = op.split(':');
          const armed = q => nearest(q, foes(q).filter(e => (q.u16(e.id + 0x98) & 0xff) === Number(cat)));
          const swinging = q => armed(q)?.tell === 'SceneActorReaction_TickQueuedContact';
          // Close in only on steps the lookahead finds clear (no attack of Django's own).
          const got = yield* lookaheadFight(p, { target: () => null, frames: n, horizon: 40, done: swinging,
            approach: q => { const f = armed(q); return f && q.position && Math.hypot(f.x - q.position.x, f.z - q.position.z) > 200 ? toward(q.position, f) : null; } });
          if (!got.done) r = 'no swing';
          else if (how === 'retreat') {
            // Straight back out of reach at once (the swing's collider is live from frame 3).
            const f = armed(p), dx = p.position.x - f.x, dz = p.position.z - f.z, d = Math.hypot(dx, dz) || 1;
            yield* p.walkTo(f.x + dx / d * 700, f.z + dz / d * 700, { frames: 40, tolerance: 24 });
            yield* p.wait(30);
            r = 'swing evaded';
          }
          else if (how === 'strike') { const f = armed(p); yield* p.strike(f); yield* p.wait(60); r = 'swing struck'; }
          else { yield* p.wait(60); r = 'swing taken'; }
        }
        else if (b === 'near') {
          // Stand about c units from the nearest foe of category d (any if absent), no attack.
          const [, , , want = 400, cat] = op.split(':');
          const end = p.tick + n;
          while (p.tick < end) {
            const list = foes(p).filter(e => cat === undefined || (p.u16(e.id + 0x98) & 0xff) === Number(cat));
            const f = nearest(p, list);
            const t0 = p.tick;
            if (f) {
              const dx = p.position.x - f.x, dz = p.position.z - f.z, d = Math.hypot(dx, dz) || 1;
              yield* p.walkTo(f.x + dx / d * Number(want), f.z + dz / d * Number(want), { frames: 8, tolerance: 24 });
            }
            if (p.tick === t0) yield* p.wait(4);
          }
        } else for (let i = 0; i < n; i += 4) yield* p.wait(4);
        if (!['fight', 'half', 'kill'].includes(b)) p.endFight(true);
        p.onSample = null;
        for (const v of events) console.log(v.text);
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
