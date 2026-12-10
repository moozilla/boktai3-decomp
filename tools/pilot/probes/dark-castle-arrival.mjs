// Probe (play20): bank 0051 (Pirate Island, the Magic Cannon, story 149) played by story.mjs
// advance until Dark Castle (scene 5056), then the warp circle 0x1acf's update callback each few
// frames. Demo 93 (procedure 5001, started by script 0x13a6 at entrance 58 in 5056) sends the
// circle a kind-6 scene message: WarpCircle_LowerLift, ExtendSegments, WaitForParticles,
// EmitFallingParticles, RetractToIdle.
// node tools/pilot/probes/probe.mjs tools/pilot/probes/dark-castle-arrival.mjs (TAP=1 presses A in dialogue)
// Result (play20): advance went 4868 4859 4855 4850, then its lookahead trials alternated
// between 4850 and 4847 (beat 150 at 4924) for 10 minutes without committing a door; killed.
import { advance } from '../story.mjs';

export default {
  id: 'probe-dark-castle-arrival',
  save: `build/saves/${process.env.BANK ?? '0051'}.sav`,
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    p.beginSegment();
    console.log('start', p.scene, p.story, JSON.stringify(p.position));
    const g0 = p.lib.session.g;
    let seen = '';
    p.onSample = () => {
      const c = p.$.gWarpCircle;
      const s = `${p.scene} ${p.story} ${c && c.update ? g0.name(c.update) : '-'}`;
      if (s !== seen) { console.log('circle', p.tick, s); seen = s; }
    };
    const ok = yield* advance(p, { goal: q => q.scene === 5056 || q.story >= 151,
      log: e => console.log('adv', JSON.stringify({ f: p.frame, s: p.scene, st: p.story, ...e }).slice(0, 300)) });
    console.log('advance', ok, p.scene, p.story);
    const g = p.lib.session.g;
    let last = '';
    for (let i = 0; i < 400; i++) {
      const circle = (p.$.gWarpCircle && p.$.gWarpCircle.update) ? g.name(p.$.gWarpCircle.update) : '-';
      const line = `${p.scene} ${p.story} ${circle}`;
      if (line !== last) { console.log('t', p.tick, line, JSON.stringify(p.position)); last = line; }
      yield* p.wait(4);
      if (process.env.TAP && p.observe().dialogue.open) yield* p.tap('a', 8);
    }
    return true;
  },
};
