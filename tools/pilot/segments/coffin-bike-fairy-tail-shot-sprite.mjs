import fs from 'node:fs';

// Bank 0071 on the unchanged battery: reachability-coffin-bike-fairy-tail's controller movie
// (the Coffin Bike race against Vanargand's head, with the Fairy Tail special) up to the first
// Fairy Tail pair, then the same keys a few frames more.
// ProjectileEffect_CreateFromProfile builds the pair from a type-4 profile, so
// ProjectileEffect_InitUnsequencedSprite loads each slot's sprite: graphics 0x409c, palette bank
// 0xe4 and the script handle ScriptProc_Start(0x922e, 0x1c22) in `data`.
// Reviewed: observer projectile-effect-sprite-v1 at the poll before the pair, the poll it appears
// and 8 frames later.
const movie = JSON.parse(fs.readFileSync(new URL('../../portcov/recipes/reachability-coffin-bike-fairy-tail.json', import.meta.url)));

const OBSERVER = 'projectile-effect-sprite-v1';
export default {
  id: 'coffin-bike-fairy-tail-shot-sprite',
  title: 'Coffin Bike - the Fairy Tail pair loads its sprite',
  save: 'build/saves/0071.sav',
  rawBattery: true,
  *play(p) {
    const at = (offset, size) => {
      const pool = p.u32(0x020004c8); // the ProjectileEffect pool
      if (!pool) return 0;
      return size === 1 ? p.u16(pool + offset) & 0xff : size === 2 ? p.u16(pool + offset) : p.u32(pool + offset);
    };
    const fields = () => {
      const f = { observer: OBSERVER, scene: p.scene };
      for (const [slot, base] of [['slot0', 0x18], ['slot1', 0xf0]]) {
        f[`${slot}Callback`] = at(base, 4);
        f[`${slot}Active`] = at(base + 0xcf, 1);
        f[`${slot}Graphics`] = at(base + 0x44, 4);
        f[`${slot}PaletteIndex`] = at(base + 0x4a, 2);
        f[`${slot}Sprite`] = at(base + 0x60, 4);
        f[`${slot}Data`] = at(base + 0x9c, 4);
      }
      return f;
    };
    // The observer reads at the input poll, before that frame's update.
    function* sample(keys) {
      const f = fields();
      const tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.hold(keys, 1);
      p.review('observer', f);
      return f;
    }
    let last = 0, before = null;
    for (const [mask, count] of movie.keyRuns) {
      for (let n = 0; n < count; n++) {
        if (at(0x18 + 0xcf, 1)) {
          p.caption('The Fairy Tail pair is out');
          p.review('observer', before);
          const pair = yield* sample(mask);
          if (pair.slot0PaletteIndex !== 0xe4 || !pair.slot0Data || pair.slot1Data !== pair.slot0Data) return false;
          yield* p.hold(mask, 7);
          yield* sample(mask);
          return true;
        }
        // Remember the fields at each poll until the pair appears.
        if (p.tick !== last) { before = fields(); last = p.tick; }
        yield* p.hold(mask, 1);
      }
    }
    return false;
  },
};
