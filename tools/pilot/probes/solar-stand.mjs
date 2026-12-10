// Probe: a bank checkpoint with a Solar Stand (DC21, ResourceStation): walk to STAND=x,z,
// face FACE, press A and log Django's tetherMode/phase, statusFlags, energy, the solar bank
// balance (gGameState+0x77C) every EVERY frames for FRAMES.
// SAVE=build/saves/0004.sav STAND=384,1024 FACE=up node tools/pilot/probes/probe.mjs tools/pilot/probes/solar-stand.mjs
import { waitForField } from '../tactics/white-forest-merchant.mjs';

const env = process.env;
export default {
  save: env.SAVE ?? 'build/saves/0004.sav',
  rawBattery: true,
  calibrateSensor: Boolean(env.SUN),
  *play(p) {
    const log = o => console.log(JSON.stringify({ f: p.frame, ...o }));
    yield* p.continueSave();
    if (!(yield* waitForField(p, 80))) console.log('no field');
    if (env.SUN) p.setSun(Number(env.SUN));
    const state = () => {
      const P = p.$.gPlayers[0], g = p.u32(0x02000710);
      return { at: p.position && [p.position.x, p.position.y, p.position.z],
        t: P && [P.tetherMode, P.tetherPhase, P.actionMode, P.statusFlags.toString(16), P.kind],
        statB: P && [P.currentStatB, P.maximumStatB], balance: g ? p.u32(g + 0x77c) : -1,
        sun: p.status().player?.sun };
    };
    log({ scene: p.scene, story: p.story, ...state() });
    if (env.SPEND) {
      for (let i = 0; i < Number(env.SPEND); i += 20) { yield* p.hold(env.SPENDKEY ?? 'b', 10); yield* p.wait(10); }
      log({ spent: true, ...state() });
    }
    if (env.STAND) {
      const [x, z] = env.STAND.split(',').map(Number);
      const r = yield* p.navigate([x, z], { frames: 900, tolerance: 16 });
      log({ reached: r.reached, ...state() });
    }
    if (env.FACE) yield* p.hold(env.FACE, 4);
    yield* p.wait(10);
    log({ before: true, ...state() });
    yield* p.hold(env.KEYS ?? 'a', Number(env.PRESS ?? 2));
    for (let i = 0; i < Number(env.FRAMES ?? 120); i += Number(env.EVERY ?? 10)) {
      yield* p.hold(env.HOLD ?? 0, Number(env.EVERY ?? 10));
      log(state());
    }
    return true;
  },
};
