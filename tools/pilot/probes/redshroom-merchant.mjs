// Probe (play20): from a Lifeless Town checkpoint after dark, walk to the merchant room 3227
// (procedure 1792 there: unlit phases give the traveling merchant, whose ST01 stock procedure
// 1810 is `-T 23 -R 9`, the Redshroom), buy, walk on, and try the cell gates in 3078.
// node tools/pilot/probes/probe.mjs tools/pilot/probes/redshroom-merchant.mjs
// env BANK (default 0013), ROUTE (door:scene pairs to the merchant), BUY=1, ROUTE2 (pairs after
// the shop), GATE=1 (dump 3078's grid and gates), USE=1 (use the Redshroom), WALK (x,z;x,z;...
// walkTo steps after using it), TRACE=1 (navigator trace).
import { openShop, stall, waitForField } from '../tactics/white-forest-merchant.mjs';
import { guardedNavigate, clearRoom } from "../story.mjs";

const g = p => p.lib.session.g;
const r708 = (p, off) => g(p).u8(g(p).u32(0x02000708) + off);
const funds = p => g(p).s16(g(p).u32(g(p).types.globals.gGameState.addr) + 0x7b0);
const pairs = s => (s ? s.split(',').map(x => x.split(':')) : []);
const route = pairs(process.env.ROUTE ?? 'CD22:3232,CD22:3199,CD22:3192,CD24:3219,CD24:3227');
const route2 = pairs(process.env.ROUTE2 ??
  'CD22:3219,CD23:3148,CD22:3141,CD22:3124,CD22:3112,CD22:3107,CD22:3095,CD22:3091,CD22:3035,CD24:3073,CD23:3078');

function* cross(p, door, scene) {
  const r = yield* p.navigate(door, { frames: 1500, eventWait: 40, allowPush: true, allowBreak: true,
    trace: process.env.TRACE && (t => console.log('trace', JSON.stringify(t).slice(0, 600))) });
  if (!r.reached) console.log('nav', door, JSON.stringify({ ...r, path: undefined }).slice(0, 400));
  yield* waitForField(p, 25);
  return p.scene === scene;
}

// Cell gates: PassageBarrier_Tick tasks (struct CellGate: flags +0x1c, registered +0x1d,
// cell +0x1e, height +0x20).
export const gates = p => p.tasks().filter(t => t.update === 'PassageBarrier_Tick' && !t.dead).map(t => ({
  addr: Number(t.task), flags: g(p).u8(Number(t.task) + 0x1c), registered: g(p).u8(Number(t.task) + 0x1d),
  cell: g(p).u16(Number(t.task) + 0x1e), height: g(p).u16(Number(t.task) + 0x20) }));

export default {
  id: 'probe-redshroom-merchant',
  save: `build/saves/${process.env.BANK ?? '0013'}.sav`,
  rawBattery: true,
  time: process.env.TIME ?? '2025-11-13T21:00:00Z',
  *play(p) {
    yield* p.continueSave();
    yield* waitForField(p, 60);
    const L = p.lib;
    const P = () => g(p).u32(0x02000580);
    const log = tag => console.log(tag, JSON.stringify({ tick: p.tick, scene: p.scene, story: p.story,
      flag6e: r708(p, 0x6e), stall: stall(p), funds: funds(p), life: p.life,
      items: L.bags().items.join(','), pos: p.position,
      active: P() ? g(p).u8(0x0) : 0 }));
    p.beginSegment();
    log('start');
    if (process.env.LIFELOG) {
      let last = p.life, items = L.bags().items.join(',');
      p.onSample = () => {
        const now = L.bags().items.join(',');
        if (p.life !== last || now !== items) {
          console.log('life', p.tick, p.scene, last, '->', p.life, now, JSON.stringify(p.position),
            JSON.stringify(L.fightTargets?.().map(e => [e.kind ?? e.name, e.x, e.z]) ?? []).slice(0, 300));
          last = p.life; items = now;
        }
      };
    }
    for (const [door, scene] of route) {
      if (door[0] === "S") { for (let i = 0; i < Number(door.slice(1)); i += 20) { yield* p.wait(20); console.log("foes", p.tick, JSON.stringify(L.fightTargets().map(e => [e.name ?? e.kind, e.x, e.z]))); } continue; }
      if (door[0] === "G") { const r = yield* guardedNavigate(p, door.slice(1), { frames: 2400, eventWait: 40 }); yield* waitForField(p, 25); console.log("guarded", door, JSON.stringify({ ...r, path: undefined }).slice(0, 200), p.scene, p.life); continue; }
      if (door === "K") { const ok = yield* clearRoom(p, { frames: 2400 }); console.log("clear", ok, p.life, L.bags().items.join(",")); continue; }
      if (door[0] === "W") { const [x, z] = door.slice(1).split("/").map(Number); const r = yield* p.walkTo(x, z, { frames: 300, tolerance: 16 }); console.log("walk", door, JSON.stringify(p.position), p.life); continue; }
      const ok = yield* cross(p, door, Number(scene));
      log(`${door}->${scene} ${ok}`);
      if (!ok) return false;
    }
    if (process.env.BUY) {
      yield* p.wait(30);
      if (!(yield* openShop(p))) { log('no shop'); return false; }
      yield* p.wait(20);
      const n = L.bags().items.length;
      for (let i = 0; i < 4 && L.bags().items.length === n; i++) {
        yield* p.hold('a', 2);
        yield* p.wait(50);
      }
      yield* L.leaveShop();
      yield* waitForField(p, 40);
      log('bought');
      for (const [door, scene] of route2) {
        if (door[0] === "S") { for (let i = 0; i < Number(door.slice(1)); i += 20) { yield* p.wait(20); console.log("foes", p.tick, JSON.stringify(L.fightTargets().map(e => [e.name ?? e.kind, e.x, e.z]))); } continue; }
      if (door[0] === "G") { const r = yield* guardedNavigate(p, door.slice(1), { frames: 2400, eventWait: 40 }); yield* waitForField(p, 25); console.log("guarded", door, JSON.stringify({ ...r, path: undefined }).slice(0, 200), p.scene, p.life); continue; }
      if (door === "K") { const ok = yield* clearRoom(p, { frames: 2400 }); console.log("clear", ok, p.life, L.bags().items.join(",")); continue; }
      if (door[0] === "W") { const [x, z] = door.slice(1).split("/").map(Number); const r = yield* p.walkTo(x, z, { frames: 300, tolerance: 16 }); console.log("walk", door, JSON.stringify(p.position), p.life); continue; }
      const ok = yield* cross(p, door, Number(scene));
        log(`${door}->${scene} ${ok}`);
        if (!ok) return false;
      }
    }
    if (process.env.GATE) {
      const grid = p.grid();
      for (let z = 0; z < grid.h; z++) {
        let row = '';
        for (let x = 0; x < grid.w; x++) {
          const c = grid.cells[z * grid.w + x];
          row += c ? (c.open ? String(c.level).padStart(3) : '  #') : '  .';
        }
        console.log(String(z).padStart(2), row);
      }
      console.log('gates', JSON.stringify(gates(p)), 'w', grid.w);
      console.log('cell0', JSON.stringify(grid.cells[7 * grid.w + 3]));
    }
    const sp = () => {
      const a = P();
      return { x: g(p).s16(a + 0x30), y: g(p).s16(a + 0x32), z: g(p).s16(a + 0x34),
        seq: g(p).u8(a + 0x0), gates: gates(p).map(x => x.registered).join(''), life: p.life };
    };
    if (process.env.USE) {
      const ok = yield* p.useItem(23);
      log(`use ${ok}`);
    }
    for (const step of (process.env.WALK ?? '').split(';').filter(Boolean)) {
      const [x, z, f] = step.split(',').map(Number);
      const r = yield* p.walkTo(x, z, { frames: f || 120, tolerance: 8 });
      console.log('walk', step, r?.reached, JSON.stringify(sp()));
      for (let i = 0; i < 6; i++) { yield* p.wait(5); console.log('  ', JSON.stringify(sp())); }
    }
    yield* p.screenshot(`${process.env.PROBE_OUT ?? 'build/'}end.png`);
    return true;
  },
};
