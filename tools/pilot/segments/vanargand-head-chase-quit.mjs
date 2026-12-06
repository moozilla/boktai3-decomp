// Bank 0071: let the head destroy the coffin bike, decline the dark loan's
// continue (No) on the game over screen, and follow the game back out.
import { bankContinue, chaseStart } from './vanargand-head-chase.mjs';

// The ledger's boss type for the chase head (VanargandHead destroy hook).
const head = 136256504;
const bikeTask = p => Number(p.tasks().find(t => !t.dead && t.update === 'CoffinBike_UpdateTask')?.task ?? 0);

export default {
  id: 'vanargand-head-chase-quit',
  title: 'Worst ending - lose the bike and decline the dark loan',
  save: 'build/saves/0071.sav',
  rawBattery: true,
  *play(p) {
    yield* bankContinue(p);
    if (p.scene !== 6322 || p.story !== 189) return false;
    p.review('expected', { scene: 6322, story: 189 });
    p.review('actor', { scene: 6322, playerLife: null, boss: { type: head, absent: true } });
    if (!(yield* chaseStart(p))) return false;
    const first = bikeTask(p);
    if (!(yield* p.until(q => q.u16(first + 0x74) === 0, 3000))) return false;
    yield* p.wait(300);
    const hud = () => p.u32(p.u32(0x02000214) + 0xa50);
    p.caption('Decline the dark loan');
    yield* p.hold('right', 4);
    yield* p.wait(30);
    yield* p.hold('a', 4);
    // After No the game over plays its closing letters (GameOver_UpdateOpening,
    // GameOver_UpdateExitDelay) and the game stops polling input on both
    // engines with the screen dark; the take ends on the last poll.
    yield* p.wait(300);
    p.review('expected', { scene: p.scene, story: p.story });
    p.review('actor', { scene: 6322, playerLife: null, boss: { type: head, hp: 1000 } });
    console.log('quit', p.frame, p.tick, hud());
    return true;
  },
};
