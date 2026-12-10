import fs from 'node:fs';
import { grabCoffin } from '../tactics/carry.mjs';

// Bank 0015 (scene 3107, story 58) on the unchanged battery: the committed ordinary recipe
// reachability-coffin-trap-bounce's controller movie, replayed as recorded to poll 9148, where
// Django has pulled the coffin into 3161 and let go of it by the CD22 door. Read from the game
// (probes tools/pilot/probes/trap-roam.mjs, trap-fall.mjs):
// * 3161 is a grid of corridors round four pillars with four floor traps (proc 3162), each in
//   a one-cell corridor: (4,3), (7,4), (4,5), (5,6). Dragged, the coffin trails Django, so it
//   never reaches a trap's box before him. But a loop avoids all four: north to row 3, east to
//   column 3, down it to row 7, east to column 7, up to row 5, west to column 5, up to (5,4).
// * Let go there, the coffin's counter runs out (TetherActor_UpdateInteractionValue), and
//   TetherActor_SelectInteractionState finds a route back to its door (CD22): state 3,
//   TetherActor_UpdateRoamingState walks it along row 3 into the trap at (4,3).
// * FloorTrap_TickIdle arms the trap for the coffin alone; when it opens,
//   FloorTrap_ApplyContactEffects calls TetherActor_BeginDetachedState(0) with Django out of
//   the box (state 6, UpdateDescendingState: the coffin sinks and is removed, the trap's
//   pending script runs), or (1) with Django in it too (state 7, UpdateRapidDescendingState,
//   and Django falls with it). The `together` take parks Django by the trap's west edge and
//   steps into its box when the coffin arms it.
// Reviewed: observer coffin-trap-fall-v1 at the segment start, at the first poll with the
// coffin roaming (state 3), at the first poll with the trap armed, at the first poll in the
// descent (state 6 or 7) and at the close.
const OBSERVER = 'coffin-trap-fall-v1';
const COFFIN = 0x02000488;
const movie = JSON.parse(fs.readFileSync(new URL('../../portcov/recipes/reachability-coffin-trap-bounce.json', import.meta.url)));
const TRAPS = new Set(['4,3', '7,4', '4,5', '5,6']);
const cell = s => s.split(',').map(v => Number(v) * 256 + 128);

export function trapFall({ together }) {
  return {
    id: together ? 'lifeless-town-coffin-trap-fall-together' : 'lifeless-town-coffin-trap-fall',
    title: together ? 'Lifeless Town - Django and the coffin fall through a floor trap together'
      : 'Lifeless Town - the coffin wanders into a floor trap',
    save: 'build/saves/0015.sav',
    rawBattery: true,
    *play(p) {
      const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
      const s16 = v => (v << 16) >> 16;
      const trap = () => {
        const m = p.u32(0x020001b8), t = m ? p.u32(m + 0x38) : 0;
        return t ? s16(p.u16(t + 0xbe)) : 0;
      };
      const fields = () => {
        const c = p.u32(COFFIN), P = p.u32(0x02000580);
        return { observer: OBSERVER, scene: p.scene, story: p.story,
          state: c ? u8(c + 0x255) : 0, stateFrame: c ? p.u16(c + 0x256) : 0,
          displayOffsetY: c ? s16(p.u16(c + 0x380)) : 0, x: c ? s16(p.u16(c + 0x50)) : 0,
          z: c ? s16(p.u16(c + 0x54)) : 0, playerX: P ? s16(p.u16(P + 0x30)) : 0,
          playerZ: P ? s16(p.u16(P + 0x34)) : 0, trapState: trap() };
      };
      const START = 9148;
      let poll = 0;
      for (const [mask, count] of movie.keyRuns) {
        const n = Math.min(count, START - poll);
        if (n > 0) yield* p.hold(mask, n);
        poll += n;
        if (poll >= START) break;
      }
      if (p.scene !== 3161 || p.story !== 58 || u8(p.u32(COFFIN) + 0x255) !== 0) return false;
      p.beginSegment();
      const life = p.life;
      const marks = [
        () => true,
        f => f.state === 3,
        f => f.trapState === 2,
        f => f.state === 6 || f.state === 7,
      ];
      let pending = null;
      const base = p.reviews.length;
      p.onSample = () => {
        if (pending && p.frame <= pending.frame) pending = null;
        if (pending) {
          if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
          return;
        }
        const k = p.reviews.length - base, f = fields();
        if (k < marks.length && marks[k](f)) pending = { f, tick: p.tick, frame: p.frame };
      };
      p.caption('Take the coffin round the loop that avoids the traps');
      if (!(yield* grabCoffin(p, { avoidCells: TRAPS }))) return false;
      for (const wp of ['2,3', '3,3', '3,7', '7,7', '7,5', '5,5', '5,4']) {
        yield* p.dragTo(cell(wp), { frames: 900, avoidCells: TRAPS });
        if (u8(p.u32(COFFIN) + 0x255) !== 1) return false;
      }
      yield* p.wait(4);
      p.caption(together ? 'Let go and wait by the trap it will take' : 'Let go and stand well away');
      for (const wp of together ? ['5,5', '7,5', '7,7', '3,7', '3,4', '3,3'] : ['7,3']) {
        if (!(yield* p.navigate(cell(wp), { frames: 900, tolerance: 20, avoidCells: TRAPS })).reached) return false;
      }
      if (together && !(yield* p.walkTo(990, 896, { frames: 120, tolerance: 8 }))) return false;
      // The coffin's counter runs out and it heads back to its door, along row 3.
      if (!(yield* p.until(() => trap() === 2 || !p.u32(COFFIN), 2400)) || trap() !== 2) return false;
      if (together) {
        p.caption('It armed the trap: step onto it too');
        yield* p.walkTo(1045, 896, { frames: 30, tolerance: 4 });
      }
      const want = together ? 7 : 6;
      if (!(yield* p.until(() => u8(p.u32(COFFIN) + 0x255) === want, 60))) return false;
      p.caption(together ? 'Both fall' : 'The coffin falls through the trap');
      yield* p.until(() => p.reviews.length - base >= marks.length, 60);
      p.onSample = null;
      if (p.reviews.length - base < marks.length) return false;
      yield* p.wait(together ? 40 : 60);
      const f = fields(), tick = p.tick;
      for (let k = 0; k < 10 && p.tick <= tick; k++) yield* p.wait(1);
      p.review('observer', f);
      return p.life === life && (together || (p.scene === 3161 && !p.u32(COFFIN)));
    },
  };
}

export default trapFall({ together: false });
