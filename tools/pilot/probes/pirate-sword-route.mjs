// Probe (play23): the way to the Sword mini-boss (registry key DB8D, `proc_1622 0x11b3`), made only
// in Pirate Island scene 4649 on entrance 97, i.e. 4643's CD23 while r708[0x14a.4] = 0. 4643 is
// entered through 4637's CD24, a key door that needs the green key (item 46, on the floor of 4780).
// Walks a door route from a bank checkpoint, logging each room, the flag, Django's life and the
// living enemies; clears a room only when its door does not take him on. Rooms with a known
// obstacle: 4595 (a one-stop moving floor takes CD23), 4755 (two flame jets; see
// notes/play23_2026-12-10.md).
// node tools/pilot/probes/probe.mjs tools/pilot/probes/pirate-sword-route.mjs
// Env: BANK (default 0040), ROUTE ('CD23:4587,CD23:4595,...'), ARMOR=1 (from bank 0039: beat the
// Flame Armor first; bank 0040 starts behind shut portcullises), PICK=SCENE:X:Z (A on a floor
// item there), STUDY=SCENE (dump that room: blocks, floors, grid, hazards, screenshots; JETS=N logs
// hazard changes for N frames), SHOT=PREFIX (a screenshot in each room), FIGHT=0 (stop on arrival).
import { guardedNavigate, clearRoom, foes, locked, untilControl, rideLift, ridePlatform } from '../story.mjs';
import { counterFlameArmor, enterFlameArmorRoom } from '../tactics/flame-armor.mjs';

const ROUTE = (process.env.ROUTE ?? '').split(',').filter(Boolean).map(s => { const [d, t] = s.split(':'); return [d, Number(t)]; });

export default {
  id: 'probe-pirate-sword-route',
  save: `build/saves/${process.env.BANK ?? '0040'}.sav`,
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    p.beginSegment();
    if (process.env.ARMOR) {
      // Bank 0039 (4572, story 127): the Flame Armor fight in 4579 opens its barred doors (bank
      // 0040 starts in 4579 with both doors barred and no fight left to win).
      yield* p.wait(16);
      if (!(yield* enterFlameArmorRoom(p))) return false;
      p.beginFight('Flame Armor');
      const clear = yield* counterFlameArmor(p);
      p.endFight(clear);
      console.log('armor', clear, p.tick, p.scene, p.story, p.life);
      if (!clear) return false;
    }
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const flag = () => { const r = p.u32(0x02000708); return r ? (u8(r + 0x14a) >> 4) & 1 : -1; };
    const show = tag => console.log('t', p.tick, tag, p.scene, p.story, 'flag', flag(), 'life', p.life,
      JSON.stringify(p.position), foes(p).map(e => `${e.kind}:${e.life}@${e.x},${e.z}`).join(','));
    yield* p.wait(60);
    show('start');
    if (process.env.SHOT) yield* p.screenshot(`${process.env.SHOT}-start-${p.scene}.png`);
    console.log('enemies', JSON.stringify(p.observe().enemies));
    if (process.env.TASKS) console.log('tasks', JSON.stringify(p.tasks().filter(t => !t.dead).map(t => t.update)));
    const [pickScene, pickX, pickZ] = (process.env.PICK ?? '').split(':').map(Number);
    for (const [door, to] of ROUTE) {
      const from = p.scene;
      if (p.scene === 4755 && door === 'CD23') {
        // The flame jet across the west corridor (SceneScheduledEffect, power 80, z 2688): stand
        // south of it, wait for a burst to be seen and to end, then cross.
        yield* p.walkTo(1152, 2950, { frames: 300, tolerance: 20 });
        const jet = () => p.observe().hazards.some(h => h.callback === 'SceneScheduledEffect_OnColliderContact');
        let seen = -1, gone = -1;
        for (let i = 0; i < 1200; i++) { if (jet()) { seen = p.tick; break; } yield* p.wait(1); }
        for (let i = 0; i < 600; i++) { if (!jet()) { gone = p.tick; break; } yield* p.wait(1); }
        console.log('jet seen', seen, 'gone', gone);
        // West of the second jet (1920,2176, half 120: on 61 of every 101 frames): up the west
        // side to the north row, then east along it.
        for (const [x, z] of [[1280, 2400], [1152, 1408], [2944, 1408]]) yield* p.walkTo(x, z, { frames: 300, tolerance: 30 });
        console.log('crossed', p.tick, p.life, JSON.stringify(p.position));
      }
      if (p.scene === pickScene) {
        // An item on the floor (the green key, item 46, in 4780): walk to it and press A.
        const r = yield* p.navigate([pickX, pickZ], { frames: 1800, tolerance: 60 });
        yield* p.interact({ x: pickX, z: pickZ });
        yield* untilControl(p, { limit: 1200 });
        console.log('pick', JSON.stringify(r.reason ?? r.reached), JSON.stringify(p.position), 'items', JSON.stringify(p.lib.bags().items));
      }
      if (String(p.scene) === process.env.STUDY) {
        // Diagnose a room: lock state, dialogue, and a screenshot every 120 frames.
        if (process.env.JETS) {
          // Log every change in the set of hazard colliders (position, half-size) for JETS frames.
          let last = '';
          for (let i = 0; i < Number(process.env.JETS); i++) {
            const now = p.observe().hazards.map(h => `${h.pos.x},${h.pos.z}/${h.bounds.x},${h.bounds.z}`).sort().join(' ');
            if (now !== last) console.log('jets', p.tick, now || '-');
            last = now;
            yield* p.wait(1);
          }
          return false;
        }
        console.log('blocks', JSON.stringify(p.blocks()), 'platforms', JSON.stringify(p.platforms()));
        const g = p.grid();
        if (g) for (let z = 0; z < g.h; z++) console.log('grid', String(z).padStart(2), Array.from({ length: g.w }, (_, x) => { const c = g.cells[z * g.w + x]; return c.flags & 1 ? '#' : String(c.level ?? (c.shapeAndHeight & 15)); }).join(''));
        for (let i = 0; i < 10; i++) {
          console.log('hazards', JSON.stringify(p.observe().hazards?.slice(0, 6)));
          console.log('study', p.tick, 'locked', locked(p), 'dialogue', p.observe().dialogue.open, JSON.stringify(p.position));
          yield* p.screenshot(`study-${i}.png`);
          yield* p.wait(120);
        }
        return false;
      }
      for (let n = 0; n < 4 && p.scene === from; n++) {
        const r = yield* guardedNavigate(p, door, { frames: 2400, eventWait: 40 });
        if (p.scene === from && r.reason === 'no path' && !foes(p).length) {
          console.log('platforms', JSON.stringify(p.platforms()));
          if (!(yield* rideLift(p, door))) yield* ridePlatform(p, door);
        }
        if (p.scene === from && foes(p).length) yield* clearRoom(p, { frames: 2400 });
        show(`nav ${door} ${r.reason ?? ''}`);
      }
      yield* untilControl(p, { limit: 6000 });
      yield* p.wait(30);
      show('room');
      if (process.env.SHOT) yield* p.screenshot(`${process.env.SHOT}-${p.scene}.png`);
      if (p.scene !== to) return false;
    }
    if (process.env.FIGHT === '0') return true;
    const c = yield* clearRoom(p, { frames: 6000 });
    show(`fight ${JSON.stringify(c)}`);
    yield* p.wait(120);
    show('end');
    return true;
  },
};
