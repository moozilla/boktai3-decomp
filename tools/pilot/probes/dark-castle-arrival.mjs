import { toward } from '../pilot.mjs';
// Probe (play20): bank 0051 (Pirate Island, the Magic Cannon, 4868, story 149). Procedure 4869
// sets a flag while Django stands in region 0x4ca7 and puts a KeyTrigger (A) at (1920,2688)
// radius 384 that runs procedure 4870: at story 149 it fires the cannon (demo 91). Django lands
// in Dark Castle 5056 at entrance 58, where demo 93 (procedure 5001, script 0x13a6 from
// procedure 916) sends warp circle 0x1acf a kind-6 scene message: WarpCircle_LowerLift,
// ExtendSegments, WaitForParticles, EmitFallingParticles, RetractToIdle, TickIdle.
// Prints every change of scene, story and the circle's update callback, and taps A in dialogue.
// node tools/pilot/probes/probe.mjs tools/pilot/probes/dark-castle-arrival.mjs
// Env: X/Z the spot to press A at (default 1920/2560), FRAMES (default 6000).
// (play20's first version walked there with story.mjs `advance`, which turned away from the
// cannon toward the next story beat and stalled between 4850 and 4847.)
export default {
  id: 'probe-dark-castle-arrival',
  save: `build/saves/${process.env.BANK ?? '0051'}.sav`,
  rawBattery: true,
  calibrateSensor: true,
  *play(p) {
    yield* p.continueSave();
    p.beginSegment();
    const g = p.lib.session.g;
    console.log('start', p.scene, p.story, JSON.stringify(p.position));
    if (process.env.BOXES) console.log('boxes', JSON.stringify(g.lib.boxes()));
    let seen = '';
    const show = () => {
      const c = g.$.gWarpCircle;
      const s = `${p.scene} ${p.story} ${c && c.update ? g.name(c.update) : '-'}`;
      if (s !== seen) { console.log('t', p.tick, s, JSON.stringify(p.position), p.observe().dialogue.open ? 'dlg' : ''); seen = s; }
    };
    yield* p.until(() => p.position && !p.observe().dialogue.open, 600);
    if (process.env.SUN) { p.setSun(Number(process.env.SUN)); yield* p.wait(60); };
    const x = Number(process.env.X ?? 1920), z = Number(process.env.Z ?? 2560);
    yield* p.navigate([x, z], { frames: 1200, eventWait: 40 });
    const gsInfo = () => { const G = p.u32(0x02000710); return [p.u16(G + 0x30), p.u16(G + 0x34), p.u16(G + 0x36) & 0xff, 'sun', p.u16(G + 0x876)]; };
    console.log('at', JSON.stringify(p.position), gsInfo());
    if (process.env.SWEEP) for (let a = 0; a < 8 && !p.observe().dialogue.open && p.scene === 4868; a++) {
      const q = p.position, t = a * Math.PI / 4;
      yield* p.hold(toward(q, { x: q.x + 100 * Math.cos(t), z: q.z + 100 * Math.sin(t) }), Number(process.env.HOLD ?? 3));
      yield* p.wait(4);
      console.log('try', a, JSON.stringify(p.position), gsInfo());
      yield* p.tap('a', 30);
    }
    if (process.env.FACE) { const [dx, dz] = process.env.FACE.split(',').map(Number), q = p.position; yield* p.hold(toward(q, { x: q.x + dx, z: q.z + dz }), Number(process.env.HOLD ?? 6)); }
    console.log('faced', gsInfo());
    for (let k = 0; k < 3 && p.scene === 4868 && !p.observe().dialogue.open; k++) yield* p.tap('a', 20);
    const frames = Number(process.env.FRAMES ?? 6000);
    for (let i = 0; i < frames; i += 4) {
      show();
      if (p.observe().dialogue.open) yield* p.tap('a', 4); else yield* p.wait(4);
    }
    show();
    return true;
  },
};
