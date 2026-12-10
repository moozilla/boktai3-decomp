import { untilControl, guardedNavigate, clearRoom, foes, rideLift, ridePlatform } from '../story.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';

// Bank 0042 (Pirate Island 4729, story 131) on the unchanged battery, one take:
// * 4729's saved, staged block puzzle (script listing 4727). The bank holds stage 2: crate 0xdcf9
//   on the level-3 shelf at cell (4,8), crate 0xfd04 flush in the level-2 trench at (7,12), the
//   breakable block 0x6c09 at (4,10) sealing the shelf. Trap box 0x1128 at (7,14) waits for 0xfd04
//   (r708[0x14c] = 1, "provisional"); with that set, trap 0x1127 at (7,13) waiting for 0xdcf9 ends
//   the puzzle (r708[0x14b] = 3, [0x14c] = 2, [0x6b] bit 7). The two crates then bridge the trench
//   to the slope down to CD28. Order: break 0x6c09 (three cuts), push 0xdcf9 north twice, round
//   the nook and south to (4,12), east across 0xfd04 (a crate slides over a flush crate) to (9,12),
//   north to (9,6); then 0xfd04 south twice along the trench (from the level-2 pocket); then
//   0xdcf9 west twice (it drops into the pocket at (7,6)) and south six cells onto 0x1127.
// * CD28 -> 4771 -> 4780: the green key (item 46) in the chest at (1408,2688).
// * Back: 4771, 4729 (CD25 -> CD27 over the bridged trench), 4771, 4767, 4716, 4711, 4679 (its
//   east walkway reaches only CD23-CD27: round through 4683, CD26 back to the west walkway and the
//   one-stop moving floor 0x3357 that takes CD22), 4671, 4663, 4657 (a straight walk past the
//   Dog and two Slimes), 4637 (two Golems, cleared), A at the green-key door CD24 (door 16),
//   4643 (two Skeletons, guarded walk), CD23 -> 4649 entrance 97.
// * The Sword (DB8D, proc_1622 0x11b3: variant 0, the spinning lunge only; the thrust and wave
//   of attackMode 1 are variant 1, made by listing 1623 only when proc 7699 holds, i.e. New
//   Game+). 2,400 frames of dodging without attacking (lookahead, no target) while the four
//   blades cycle rest orbit -> bob -> spinning lunge (spin-up, lunge, follow segments, damped
//   return); then clearRoom on its hilt until it is beaten (defeat burst, flashing exit).
// Probe: tools/pilot/probes/pirate-block-puzzle.mjs (OPS as below).
// Reviewed: observer pirate-green-key-sword-v1 at the start, after each puzzle stage, with the
// key, at the key door, in 4649, and during the Sword fight at every change of the Sword's
// update, attack or first blade's state (and every 60 polls), until it is beaten.
const OBSERVER = 'pirate-green-key-sword-v1';
const PUZZLE = 'nav:8,8 nav:8,12 nav:4,11 hit:up hit:up hit:up push:dcf9:north push:dcf9:north ' +
  'push:dcf9:south push:dcf9:south push:dcf9:south push:dcf9:south push:dcf9:south push:dcf9:south ' +
  'push:dcf9:east push:dcf9:east push:dcf9:east nudge:dcf9:east:8,12 nudge:dcf9:east:9,12 ' +
  'nudge:dcf9:north:9,11 nudge:dcf9:north:9,10 nudge:dcf9:north:9,9 nudge:dcf9:north:9,8 ' +
  'nudge:dcf9:north:9,7 nudge:dcf9:north:9,6 nav:8,8 nav:7,11 push:fd04:south nudge:fd04:south:7,14 sample ' +
  'nav:8,8 nudge:dcf9:west:8,6 nudge:dcf9:west:7,6 nav:7,5 nudge:dcf9:south:7,7 nudge:dcf9:south:7,8 ' +
  'nudge:dcf9:south:7,9 nudge:dcf9:south:7,10 nudge:dcf9:south:7,11 nudge:dcf9:south:7,12 ' +
  'nudge:dcf9:south:7,13 sample';
const ROUTE = 'nav:8,8 nav:8,13 nav:9,15 door:CD28 door:CD23 sample pick:1408,2688 sample door:CD22 door:CD25 ' +
  'door:CD27 door:CD22 door:CD22 door:CD22 door:CD22 door:CD23 door:CD26 door:CD22 door:CD22 door:CD22 ' +
  'go:CD22 sample clear keydoor:CD24 sample door:CD23 sample';
const KEYS = { north: 'up+right', east: 'down+right', south: 'down+left', west: 'up+left' };
const STEP = { north: [0, -1], south: [0, 1], east: [1, 0], west: [-1, 0] };
const center = c => c * 256 + 128;
const SWORD_DESTROY = 0x080f6718;
const TASK_LISTS = 0x03005280;

export default {
  id: 'pirate-green-key-sword',
  title: 'Pirate Island - the block puzzle to the green key, back through the key door, and the Sword',
  save: 'build/saves/0042.sav',
  rawBattery: true,
  *play(p) {
    const log = (...a) => process.env.PILOT_LOG && console.log(...a);
    const s16 = v => (v << 16) >> 16;
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const sword = () => {
      for (let t = p.u32(TASK_LISTS + 8 * 8), n = 0; t && n < 512; t = p.u32(t + 4), n++)
        if (!(p.u16(t + 0x12) & 1) && ((p.u32(t + 0xc) & ~1) >>> 0) === SWORD_DESTROY) return t;
      return 0;
    };
    const fields = () => {
      const r = p.u32(0x02000708), t = sword(), part = (i, o) => (t ? p.u32(t + 0x4bc + i * 0x194 + o) >>> 0 : 0);
      let swords = 0;
      for (let k = p.u32(TASK_LISTS + 8 * 8), n = 0; k && n < 512; k = p.u32(k + 4), n++)
        if (!(p.u16(k + 0x12) & 1) && ((p.u32(k + 0xc) & ~1) >>> 0) === SWORD_DESTROY) swords++;
      return { observer: OBSERVER, scene: p.scene, story: p.story, entrance: r ? u8(r + 0x70) : 0,
        blockStage1: r ? u8(r + 0x14b) : 0, blockStage2: r ? u8(r + 0x14c) : 0, blockStage3: r ? u8(r + 0x14d) : 0,
        puzzleFlags: r ? u8(r + 0x6b) : 0, keyDoors: r ? p.u32(r + 0x62) >>> 0 : 0, bossFlags: r ? u8(r + 0x14a) : 0,
        sword: swords, swordHealth: t ? s16(p.u16(t + 0x7e)) : 0, swordUpdate: t ? p.u32(t + 0xcc8) >>> 0 : 0,
        swordAttackUpdate: t ? p.u32(t + 0xce8) >>> 0 : 0, swordTicks: t ? p.u32(t + 0xd80) >>> 0 : 0,
        part0Update: part(0, 0x164), part1Update: part(1, 0x164), part2Update: part(2, 0x164), part3Update: part(3, 0x164),
        part0Wave: part(0, 0x174), part0Thrust: part(0, 0x178), part0Lunge: part(0, 0x17c) };
    };
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      log('sample', p.tick, JSON.stringify(f));
    }
    // During the Sword fight: a review at the first poll after the Sword's update, attack, first
    // blade's update or lunge state changes, or 60 polls after the last review (onSample runs on
    // trial frames too; the pilot rewinds reviews with them).
    let pending = null, watching = false;
    const key = f => [f.sword, f.swordUpdate, f.swordAttackUpdate, f.part0Update, f.part0Lunge].join();
    p.onSample = () => {
      if (!watching) return;
      if (pending && p.frame <= pending.frame) pending = null;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const f = fields(), last = p.reviews[p.reviews.length - 1];
      if (!last || key(f) !== key(last) || p.tick - last.tick >= 60) pending = { f, tick: p.tick, frame: p.frame };
    };
    function* op(text) {
      const [verb, a, b, c] = text.split(':');
      if (verb === 'sample') { yield* sample(); return true; }
      if (verb === 'nav') {
        const [x, z] = a.split(',').map(Number);
        const r = yield* p.navigate([center(x), center(z)], { frames: 1500, tolerance: 40 });
        return r.reached;
      }
      if (verb === 'hit') { yield* p.face(a); yield* p.strike(null); yield* p.wait(30); return true; }
      if (verb === 'push') return yield* p.pushBlock(parseInt(a, 16), b);
      if (verb === 'nudge') {
        // Push on until the crate reaches cell c: p.pushBlock judges a push by its start cell
        // emptying, which a crate leaving the top of another crate never does.
        const name = parseInt(a, 16), [x, z] = c.split(',').map(Number), [dx, dz] = STEP[b];
        const there = () => p.blocks().some(k => k.name === name && k.x === x && k.z === z);
        const blk = p.blocks().find(k => k.name === name);
        if (!blk) return false;
        if ((p.position.x >> 8) !== blk.x - dx || (p.position.z >> 8) !== blk.z - dz)
          yield* p.navigate([center(blk.x - dx), center(blk.z - dz)], { frames: 1500, tolerance: 40 });
        yield* p.walkTo(center(blk.x - dx), center(blk.z - dz), { frames: 60, tolerance: 8 });
        for (let t = 0; t < 180 && !there(); t += 4) yield* p.hold(KEYS[b], 4);
        return there();
      }
      const from = p.scene;
      if (verb === 'door') {
        for (let n = 0; n < 4 && p.scene === from; n++) {
          const r = yield* guardedNavigate(p, a, { frames: 2400, eventWait: 40 });
          if (p.scene === from && r.reason === 'no path' && !foes(p).length)
            if (!(yield* rideLift(p, a))) yield* ridePlatform(p, a);
          if (p.scene === from && foes(p).length) yield* clearRoom(p, { frames: 2400 });
        }
        return p.scene !== from;
      }
      if (verb === 'go') { yield* p.navigate(a, { frames: 2400, eventWait: 40 }); return p.scene !== from; }
      if (verb === 'clear') return yield* clearRoom(p, { frames: 2400, name: `${p.scene} Golems` });
      if (verb === 'pick') {
        const [x, z] = a.split(',').map(Number);
        yield* p.lib.collect(x, z, {});
        return p.lib.bags().valuables.includes(46);
      }
      if (verb === 'keydoor') {
        // The green-key door (4637's CD24: door 16, r708[0x62] bit 15, key item 46): A from the
        // cell south of it, facing it, then through.
        const box = p.observe().doors.find(d => d.name === a);
        const fx = box.x0 >> 8, fz = (box.z0 >> 8) + 1;
        yield* p.navigate([center(fx), center(fz)], { frames: 2400, eventWait: 40, tolerance: 40 });
        yield* p.walkTo(center(fx), center(fz), { frames: 60, tolerance: 8 });
        yield* p.hold(KEYS.north, 2);
        yield* p.tap('a');
        yield* untilControl(p, { limit: 1200 });
        yield* sample();
        for (let n = 0; n < 3 && p.scene === from; n++) yield* p.navigate(a, { frames: 2400, eventWait: 40 });
        return p.scene !== from;
      }
      throw new Error(`unknown step ${text}`);
    }
    function* steps(list) {
      for (const text of list.split(' ')) {
        const ok = yield* op(text);
        yield* untilControl(p, { limit: 600 });
        yield* p.wait(10);
        log('step', p.tick, text, ok, p.scene, p.life);
        if (!ok) return false;
      }
      return true;
    }
    yield* p.continueSave();
    p.beginSegment();
    yield* p.wait(60);
    if (p.scene !== 4729 || p.story !== 131) return false;
    yield* sample();
    p.caption('4729: the staged block puzzle');
    if (!(yield* steps(PUZZLE))) return false;
    const solved = fields();
    if (solved.blockStage1 !== 3 || !(solved.puzzleFlags & 0x80)) return false;
    p.caption('The green key, and back to the key door');
    if (!(yield* steps(ROUTE))) return false;
    if (p.scene !== 4649) return false;
    // The Sword.
    watching = true;
    p.caption('The Sword: dodge its blades');
    p.beginFight('Sword');
    yield* lookaheadFight(p, { target: () => null, done: () => false, frames: 2400, horizon: 50 });
    p.caption('The Sword: strike the hilt');
    const won = yield* clearRoom(p, { frames: 6000, name: false });
    p.endFight(won);
    // The defeat burst and the blades' flashing exit (the task stays live after it, at health 0).
    yield* p.wait(300);
    watching = false;
    yield* untilControl(p, { limit: 1200 });
    yield* p.wait(60);
    const last = fields();
    yield* sample();
    return won && last.swordHealth === 0 && Boolean(last.bossFlags & 0x10);
  },
};
