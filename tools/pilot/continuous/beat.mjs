import { advance, untilControl } from '../story.mjs';

// The generic story segment: play room by room (tools/pilot/story.mjs
// `advance`) until the story counter reaches GOAL (and, with SCENE, Django
// has control in that scene). The parameters are part of the segment id, so
// chain.json records exactly what was asked:
//   GOAL=5 node tools/pilot/continuous.mjs play tools/pilot/continuous/beat.mjs
//   GOAL=8 SCENE=2724 CLEAR=0 ...   (CLEAR=1: clear every enemy in each room first)
const goal = Number(process.env.GOAL);
const scene = process.env.SCENE ? Number(process.env.SCENE) : null;
const clear = process.env.CLEAR === '1';
// HEAL=N: allow up to N healing items, used between rooms and never in a
// fight (the segment's policy; the default is the standard's zero).
const heal = Number(process.env.HEAL ?? 0);
// HORIZON=N: the lookahead's safety horizon in frames for fights (default 50).
const horizon = Number(process.env.HORIZON ?? 50);
// NEAR=N: an enemy this close to the route stops the walk for a fight (default 200).
const near = Number(process.env.NEAR ?? 200);
// VIA=3489:CD22,...: in these scenes leave by the named door (advance `via`).
const viaText = process.env.VIA ?? '';
const via = Object.fromEntries(viaText.split(',').filter(Boolean).map(s => s.split(':')).map(([k, v]) => [Number(k), v]));
// LIGHT=3522,3675: also light candles in these scenes on the way (advance `light`).
const light = (process.env.LIGHT ?? '').split(',').filter(Boolean).map(Number);
if (!Number.isInteger(goal)) throw new Error('Set GOAL to a story value');

export default {
  id: `story-${goal}${scene ? '-scene-' + scene : ''}${viaText ? '-via-' + viaText.toLowerCase().replace(/[:,]/g, '-') : ''}${light.length ? '-light-' + light.join('-') : ''}`,
  title: `Story ${goal}${scene ? ' in scene ' + scene : ''}`,
  params: { goal, scene, clear, heal, ...(horizon !== 50 && { horizon }), ...(near !== 200 && { near }), ...(viaText && { via: viaText }), ...(light.length && { light }) },
  ...(heal && { policy: { healingItems: heal } }),
  *play(p) {
    const log = e => process.stderr.write(JSON.stringify({ f: p.frame, ...e }) + '\n');
    if (!(yield* untilControl(p, { log }))) return false;
    // The segment's score starts in the first field room (a map has no player).
    if (p.position) p.beginSegment();
    const done = q => q.story >= goal && (scene === null || q.scene === scene);
    const ok = yield* advance(p, { goal: done, log, clear, heal: heal > 0, horizon, near, via, light });
    return ok && (yield* untilControl(p, { log })) && done(p);
  },
};
