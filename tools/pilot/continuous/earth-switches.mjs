import { advance, openItems, untilControl } from '../story.mjs';

// Story 73 (tools/assets/story.py: proc 3419, the completion script of the
// third hit switch in 3413, proc 3416 -> proc_1090 -> HitSwitch_AddFromScript).
// HitSwitch_ReceiveCollision counts only hits whose reaction flags carry 0x20,
// the Earth lens (breakers.json lens 5), which lies in a chest in 3425 behind
// blocks (notes/autopilot-continuous_2026-11-26.md, "Earth lens and the 3413
// hit switches"). From 3422: CD23 to 3425, take the chest (lib.collect plans
// the block pushes), then advance to 3413 and hit each open switch with the
// lens until it completes.
const EARTH = 5;
const ROUTE = (process.env.ROUTE ?? 'CD23').split(',');

export default {
  id: 'earth-switches-73',
  title: 'Earth lens and the 3413 hit switches (story 73)',
  params: { route: ROUTE },
  *play(p) {
    const log = e => process.stderr.write(JSON.stringify({ f: p.frame, ...e }) + '\n');
    if (!(yield* untilControl(p, { log }))) return false;
    p.beginSegment();
    for (const box of ROUTE) {
      const r = yield* p.navigate(box, { frames: 2400 });
      yield* untilControl(p, { log });
      log({ door: box, scene: p.scene, reason: r.reason });
    }
    const hasLens = () => p.lib.bags().lenses.includes(EARTH);
    for (let i = 0; i < 4 && !hasLens(); i++) {
      const items = openItems(p);
      log({ scene: p.scene, items: items.map(it => [it.item, it.x, it.z]) });
      if (!items.length) break;
      for (const it of items) {
        const r = yield* p.lib.collect(it.x, it.z, {});
        yield* untilControl(p, { log });
        log({ collect: it.item, done: r.done, reason: r.reason, lens: hasLens() });
        if (hasLens()) break;
      }
    }
    if (!hasLens()) return false;
    // To 3413 (the beat's scene for 73) without the story changing.
    yield* advance(p, { goal: q => q.scene === 3413, log });
    yield* untilControl(p, { log });
    const open = () => p.observe().switches.filter(s => s.kind === 'hit' && !s.complete);
    log({ switches: open().map(s => [s.x, s.z, s.hits, s.required]) });
    let qc = yield* p.lib.quickChange({ gun: true, lens: EARTH });
    if (!qc.done) {
      yield* p.lib.menuSearch(() => p.lib.weapon().lens === EARTH, { max: 300 });
      qc = yield* p.lib.quickChange({ gun: true, lens: EARTH });
    }
    log({ quickChange: qc.done, lens: p.lib.weapon().lens, energy: p.lib.weapon().energy });
    for (let pass = 0; pass < 4 && p.story < 73 && open().length; pass++) {
      for (const s of open()) {
        for (const dist of [2, 1, 3]) {
          const left = (open().find(o => o.id === s.id)?.hits ?? s.required);
          const r = yield* p.lib.hitAt(s.x >> 8, s.z >> 8, { dist, hits: Math.max(1, s.required - left),
            done: () => !open().some(o => o.id === s.id) });
          if (!open().some(o => o.id === s.id) || p.scene !== 3413) break;
          log({ hit: [s.x, s.z], dist, reason: r.reason, energy: p.lib.weapon().energy });
        }
        yield* untilControl(p, { log });
        if (p.scene !== 3413) break;
      }
    }
    if (p.scene === 3413 && p.lib.weapon().gun) yield* p.lib.quickChange({ gun: false });
    yield* untilControl(p, { log });
    log({ story: p.story, open: open().length, energy: p.lib.weapon().energy });
    return p.story >= 73;
  },
};
