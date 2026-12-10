import { waitForField } from '../tactics/white-forest-merchant.mjs';

// Bank 0012 (story 49, scene 3154) on the unchanged battery, with the title's sensor
// calibration and the sun raised at the start. Through CD22 to 3148, which has one sunlit patch
// (proc 3151: AreaEffect_AddSpriteFromScript at (2048,1792), entry x 2076-2276, z 1792-2048)
// and, at this story, two Ghosts (proc 1577). Django crosses the room to the patch and stands
// in it; each Ghost following him floats into the light.
// * SceneActorReaction_ResolveDamage (the Ghost's damage handler) calls
//   SceneActorReaction_ApplyAreaDamage; AreaEffect_ScaleGainAtPosition finds the Ghost inside
//   the enabled entry with the sun level nonzero and AreaEffect_ScaleResourceGain returns
//   defaultHealth * level / 10 (56 at level 10): colliderA.cost and reactionSoundVariant 56,
//   health 56 -> 0.
// Probe: tools/pilot/probes/sunlit-ghost.mjs (bank survey: sunlit-survey.mjs).
// Reviewed: observer sunlit-actors-v1 at the segment start, on arrival in 3148, at the first
// poll after each Ghost is burnt (health 0, cost 56) and at the close.
const OBSERVER = 'sunlit-actors-v1';
const REGISTRY = 0x020004ac;

export default {
  id: 'lifeless-town-ghosts-in-sunlight',
  title: 'Lifeless Town - two Ghosts follow Django into a sunlit patch',
  save: 'build/saves/0012.sav',
  rawBattery: true,
  calibrateSensor: true,
  *play(p) {
    const s16 = v => (v << 16) >> 16;
    const actor = links => {
      let a = p.u32(REGISTRY);
      for (const o of links) a = a ? p.u32(a + o) : 0;
      return a;
    };
    const fields = () => {
      const f = { observer: OBSERVER, scene: p.scene, story: p.story };
      const g = p.u32(0x02000710);
      f.sunLevel = g ? p.u16(g + 0x876) : 0;
      for (const [who, links] of [['a', [4]], ['b', [0, 4]]]) {
        const a = actor(links);
        f[who + 'Health'] = a ? s16(p.u16(a + 0x9c)) : 0;
        f[who + 'Cost'] = a ? p.u16(a + 0x172) : 0;
        f[who + 'Variant'] = a ? p.u16(a + 0x2e4) : 0;
        f[who + 'X'] = a ? s16(p.u16(a + 0x5c)) : 0;
        f[who + 'Z'] = a ? s16(p.u16(a + 0x60)) : 0;
      }
      const P = p.u32(0x02000580);
      f.playerX = P ? s16(p.u16(P + 0x30)) : 0;
      f.playerZ = P ? s16(p.u16(P + 0x34)) : 0;
      return f;
    };
    yield* p.continueSave();
    if (p.scene !== 3154 || p.story !== 49) return false;
    p.beginSegment();
    p.setSun(64);
    const life = p.life;
    const burnt = f => (f.aHealth === 0 && f.aCost > 0 ? 1 : 0) + (f.bHealth === 0 && f.bCost > 0 ? 1 : 0);
    const marks = [
      () => true,
      f => f.scene === 3148 && f.aHealth > 0 && f.bHealth > 0,
      f => f.scene === 3148 && burnt(f) >= 1,
      f => f.scene === 3148 && burnt(f) >= 2,
    ];
    let pending = null;
    const base = p.reviews.length;
    p.onSample = () => {
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const k = p.reviews.length - base, f = fields();
      if (k < marks.length && marks[k](f)) pending = { f, tick: p.tick };
    };
    if (!(yield* waitForField(p, 80))) return false;
    p.caption('Through the east door into the Ghosts\' room');
    yield* p.navigate([2700, 1920], { frames: 900, eventWait: 40 });
    if (!(yield* p.until(() => p.scene === 3148, 120))) return false;
    yield* p.wait(120);
    const f0 = fields();
    if (f0.sunLevel === 0 || !(f0.aHealth > 0 && f0.bHealth > 0)) return false;
    p.caption('Lead them to the patch of sunlight');
    if (!(yield* p.navigate([2176, 1920], { frames: 900 })).reached) return false;
    p.caption('Stand in the light: they burn as they follow');
    if (!(yield* p.until(() => p.reviews.length - base >= marks.length, 900))) return false;
    p.onSample = null;
    yield* p.wait(30);
    const f = fields(), tick = p.tick;
    for (let k = 0; k < 10 && p.tick <= tick; k++) yield* p.wait(1);
    p.review('observer', f);
    return p.life === life && p.scene === 3148;
  },
};
