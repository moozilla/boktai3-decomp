// Probe: a bank checkpoint at a full-moon night (TIME), walk to a sunlit patch (STAND=x,z),
// hold KEYS for FRAMES and log the area-effect manager (particle mode, visible, actionFrame,
// resourceFraction), Django's tetherMode/tetherPhase/actionMode/statusFlags and energy.
// SAVE=build/saves/0011.sav TIME=2025-11-05T22:00:00Z STAND=1152,1408 KEYS=r FRAMES=200
//   node tools/pilot/probes/probe.mjs tools/pilot/probes/moonlit-patch.mjs
const env = process.env;
export default {
  save: env.SAVE ?? 'build/saves/0011.sav',
  rawBattery: true,
  time: env.TIME ?? '2025-11-05T22:00:00Z',
  *play(p) {
    const log = o => console.log(JSON.stringify({ f: p.frame, ...o }));
    yield* p.continueSave();
    for (let i = 0; i < 40 && (p.observe().dialogue.open || !p.position); i++) yield* p.tap('a', 16);
    const state = () => {
      const m = p.u32(0x0200010c), P = p.$.gPlayers[0];
      return { at: p.position && [p.position.x, p.position.z],
        mode: m ? p.u16(m + 28) : -1, visible: m ? p.u16(m + 40) & 0xff : -1,
        actionFrame: m ? p.u16(m + 34) : -1, fraction: m ? p.u16(m + 30) : -1, idle: m ? p.u16(m + 32) : -1,
        tether: P && [P.tetherMode, P.tetherPhase, P.actionMode, P.statusFlags], energy: p.status().player?.energy };
    };
    log({ scene: p.scene, story: p.story, ...state() });
    if (env.STAND) {
      const [x, z] = env.STAND.split(',').map(Number);
      const r = yield* p.navigate([x, z], { frames: 900 });
      log({ reached: r.reached, ...state() });
    }
    const frames = Number(env.FRAMES ?? 120);
    for (let i = 0; i < frames; i += 10) {
      yield* p.hold(env.KEYS ?? 0, 10);
      log(state());
    }
    for (let i = 0; i < Number(env.AFTER ?? 0); i += 30) {
      yield* p.wait(30);
      log(state());
    }
    return true;
  },
};
