// Probe (port only): bank 0021 (3466, story 75) south through CD22 to 3457, through its door
// to 3441 (four puddles, RepeatedEffect entries, behaviorFlags 3). Logs the entries
// (gRepeatedEffectManager 0x02000110) and every RepeatedEffect_HandleContact call with the
// attacker's statRewardFlags (+0x34) and reactionFlags (+0x38). ACT picks what Django does
// at the first puddle: 'sword' (strikes), 'gun' (shots, LENS=id), 'wait'.
//   node tools/pilot/probes/probe.mjs tools/pilot/probes/puddles.mjs
import { slide } from '../segments/white-forest-puddle-freeze-thaw.mjs';
const contacts = [];
export const puddles = p => {
  const m = p.$.gRepeatedEffectManager;
  if (!m) return [];
  return Array.from({ length: m.count }, (_, i) => {
    const e = m.entries[i];
    return { i, state: e.state, behavior: e.behaviorFlags, request: e.request, flashing: e.flashing,
      x: e.sprite.position.x, y: e.sprite.position.y, z: e.sprite.position.z,
      balance: e.balance, stateFrame: e.stateFrame, frame: e.sprite.frame, cooldown: e.collider.cooldown };
  });
};
export default {
  save: `build/saves/${process.env.BANK ?? '0021'}.sav`, rawBattery: true, calibrateSensor: process.env.SUN !== undefined,
  onBoot(g) {
    g.on('RepeatedEffect_HandleContact', ([a, b]) => {
      contacts.push({ a: a.toString(16), b: b.toString(16), reward: g.u32(a + 0x34).toString(16),
        reaction: g.u32(a + 0x38).toString(16), flags: g.u16(a + 6).toString(16), cb: g.name(g.u32(a + 0x4c)) });
    });
  },
  *play(p) {
    const log = e => console.log(JSON.stringify({ f: p.frame, scene: p.scene, ...e }));
    yield* p.continueSave();
    log({ story: p.story, pos: p.position });
    if (process.env.SUN) p.setSun(Number(process.env.SUN));
    for (const target of (process.env.ROUTE ?? 'CD22 3441').split(' ')) {
      if (target.startsWith('hold:')) {
        const [, key, n] = target.split(':');
        yield* p.hold(key === '0' ? 0 : key, Number(n));
        log({ target, pos: p.position, dialogue: p.observe().dialogue });
        continue;
      }
      if (target === 'ice') {
        // 4036 from its south door to CD24 (4061), as white-forest-puddle-freeze-thaw
        yield* p.until(() => p.position, 120);
        yield* p.wait(20);
        yield* p.walkTo(1408, 2176, { tolerance: 8 });
        for (const [d, tap] of [['n', 20], ['w', 4], ['n', 4], ['e', 20], ['n', 4], ['e', 4], ['n', 40]]) {
          yield* slide(p, d, tap);
          if (p.scene !== 4036) break;
        }
        yield* p.until(() => p.scene === 4061 && p.position, 300);
        log({ target, pos: p.position });
        continue;
      }
      if (target === 'shot') { yield* p.screenshot(`shot-${p.frame}.png`); continue; }
      const r = target.includes(',') ? yield* p.navigate(target.split(',').map(Number), { frames: 1800, eventWait: 40 })
        : yield* p.navigate(target, { frames: 1800, eventWait: 40 });
      log({ target, reached: r.reached, pos: p.position });
      yield* p.wait(60);
    }
    log({ puddles: puddles(p) });
    const first = puddles(p)[Number(process.env.PUDDLE ?? 0)];
    if (first && process.env.ACT !== 'wait') {
      yield* p.navigate([first.x + 200, first.z], { frames: 600, tolerance: 24 });
      log({ near: p.position });
      if (process.env.ACT === 'gun') {
        if (process.env.LENS) log({ lens: yield* p.equipLens(Number(process.env.LENS)) });
        for (let i = 0; i < 4; i++) yield* p.chargeAndShoot({ x: first.x, z: first.z }, 2, 40);
      } else {
        for (let i = 0; i < 4; i++) { yield* p.strike({ x: first.x, z: first.z }, { combo: 3 }); yield* p.wait(20); }
      }
    }
    for (let i = 0; i < Number(process.env.WAIT ?? 120); i += 30) {
      yield* p.wait(30);
      if (i % 300 === 0) log({ puddles: puddles(p).map(e => [e.state, e.balance, e.frame, e.cooldown]) });
    }
    log({ contacts: contacts.slice(0, 20), n: contacts.length, puddles: puddles(p) });
    return true;
  },
};
