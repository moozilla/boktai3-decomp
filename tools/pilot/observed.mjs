// A segment's take again (the same save, inputs and tactics), sampled by a scene observer
// (tools/portcov/scene_observers.mjs) instead of its actor and expected reviews:
//   export default observed(segment, { id, title, observer, key: f => [...] })
// From the segment's beginSegment on, a sample is taken at the first poll after any change of
// `key` (default: every field) and every `every` polls; one more at the close. The segment's own
// 'actor' and 'expected' reviews are dropped, so recipe.mjs makes the samples the outcome.
import fs from 'node:fs';
import { readObserver } from './observer_read.mjs';

export function observed(segment, { id, title, observer, key = null, every = 60 }) {
  return {
    ...segment,
    id,
    title,
    *play(p, ...args) {
      const fields = () => readObserver(p, observer);
      let names = null;
      const keyOf = key ?? (f => (names ??= Object.keys(fields())).map(n => f[n]).join());
      const review = p.review, beginSegment = p.beginSegment;
      let pending = null, watching = false;
      p.review = (kind, f) => { if (kind === 'observer') review.call(p, kind, f); };
      p.beginSegment = (...a) => { beginSegment.apply(p, a); watching = true; };
      p.onSample = () => {
        if (!watching) return;
        if (pending && p.frame <= pending.frame) pending = null;
        if (pending) {
          if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
          return;
        }
        const f = fields(), last = p.reviews[p.reviews.length - 1];
        if (!last || keyOf(f) !== keyOf(last) || p.tick - last.tick >= every) pending = { f, tick: p.tick, frame: p.frame };
      };
      const ok = yield* segment.play(p, ...args);
      watching = false;
      pending = null;
      if (!ok) return ok;
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      return ok;
    },
  };
}

// A committed recipe's pad input again (tools/portcov/recipes/RECIPE.json: its keyRuns from the
// bank save, one input per poll), sampled by `observer` as above from the first poll where Django
// stands in `startScene` (the save's). The objective is `done(p)` at the end of the input (default: true).
// For recipes whose segment no longer plays the same way on the current tactics: the inputs, not
// the tactics, are what the ledger replays.
// `polls`: replay only the first N inputs (a prefix of the movie).
export function replayed({ recipe, id, title, observer, startScene, key = null, every = 60, done = () => true, witnesses,
  polls = Infinity }) {
  const file = new URL(`../portcov/recipes/${recipe}.json`, import.meta.url);
  const movie = JSON.parse(fs.readFileSync(file, 'utf8'));
  return observed({
    save: `build/saves/${movie.save.checkpoint}.sav`,
    rawBattery: true,
    ...(witnesses && { witnesses }),
    *play(p) {
      let started = false, poll = 0;
      // A take's movie starts one frame before the generator's first input lands; wait one
      // frame first so each input lands on its original frame.
      yield* p.wait(1);
      for (const [mask, count] of movie.keyRuns) {
        for (let i = 0; i < count && poll < polls; i++, poll++) {
          if (!started && p.position && p.scene === startScene) { p.beginSegment(); started = true; }
          yield* p.hold(mask, 1);
        }
      }
      return started && done(p);
    },
  }, { id, title, observer, key, every });
}
