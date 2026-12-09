import { waitForField } from '../tactics/white-forest-merchant.mjs';
import { armors, breakArmor } from '../tactics/armor-break.mjs';

// Bank 0054 (story 156, scene 5111, entrance 97: the Earth Armor stands in the hall) on the
// unchanged battery. Defeat the Armor with the sword lookahead; its defeat opens the hall's
// doors. Through CD23 to 5099, where before story 157 proc 4973 places a DungeonProp at
// (2048,1792) with lifetime 3 and pending script 0x136e (proc 4974, the "destruction demo"), and
// three terrain modifiers (0x9f1d, 0xb5b1, 0x83b0). Three sword hits break the prop; proc 4974
// destroys the three modifiers (`command 3E1F`, TerrainModifiers_DestroyFromScript ->
// TerrainModifiers_DestroyById), plays the demo and moves the player to 5070, whose cutscene
// raises the story to 157 and returns the player to 5099 (entrance 47).
// Reviewed: observer terrain-modifiers-v1 (the first three ids of gTerrainModifierManager's
// list) in 5099 before the hits, after the destruction, and back in 5099 at story 157.
const OBSERVER = 'terrain-modifiers-v1';
const MANAGER = 0x02000028;

export default {
  id: 'dark-castle-destruction-demo',
  title: 'Dark Castle - defeat the Earth Armor, break the prop in 5099, the destruction demo',
  save: 'build/saves/0054.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    if (!(yield* waitForField(p, 80)) || p.scene !== 5111 || p.story !== 156) return false;
    p.beginSegment();
    const id = armors(p)[0]?.id;
    if (!id) return false;
    const armor = () => armors(p).find(a => a.id === id);
    p.caption('Earth Armor: swing only when the swing lands and nothing lands back');
    const fight = yield* breakArmor(p, armor, { watch: 300 });
    if (!fight.defeated) return false;
    yield* waitForField(p, 120);
    p.caption('The doors open: CD23 to 5099');
    yield* p.navigate('CD23', { frames: 3000, eventWait: 40 });
    if (!(yield* waitForField(p, 60)) || p.scene !== 5099) return false;
    const ids = () => {
      const out = [];
      const m = p.u32(MANAGER);
      for (let n = m ? p.u32(m + 0x18) : 0, k = 0; n && k < 3; n = p.u32(n + 0x20), k++) out.push(p.u16(n));
      while (out.length < 3) out.push(0);
      return out;
    };
    const fields = () => {
      const [a, b, c] = ids();
      return { observer: OBSERVER, scene: p.scene, modifier0: a, modifier1: b, modifier2: c };
    };
    function* sample() {
      const f = fields();
      const tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.hold(0, 1);
      p.review('observer', f);
      return f;
    }
    const before = yield* sample();
    if (!before.modifier2) return false;
    p.caption('Three hits on the prop');
    const r = yield* p.lib.hitAt(8, 7, { hits: 12, done: () => !ids()[0] });
    if (!r.done) return false;
    yield* p.wait(10);
    const after = yield* sample();
    if (after.modifier0 || after.scene !== 5099) return false;
    p.caption('The destruction demo');
    for (let i = 0; i < 600 && p.scene === 5099; i++) {
      if (p.observe().dialogue.open) yield* p.hold('a', 2); else yield* p.wait(1);
    }
    // 5070 plays its cutscene (story 157), then returns the player to 5099's entrance 47.
    if (p.scene !== 5070) return false;
    if (!(yield* waitForField(p, 60)) || p.scene !== 5099 || p.story !== 157) return false;
    yield* sample();
    return true;
  },
};
