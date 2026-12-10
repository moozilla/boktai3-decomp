// Bank 0011 (scene 3095, story 45, four sunlit patches, no enemies) on the unchanged battery,
// played with the clock at 22:00 on 2025-11-05, a full moon (the recipe's fixed `time`, as
// white-forest-traveling-merchant fixes 21:00; DECISIONS row 14). No sunlight.
// * AreaEffect_Initialize sets the manager's particle mode from
//   AreaEffect_GetInitialParticleMode (gSunClock.moonPhase 4). With the sensor dark
//   (gGameState+0x874 zero) AreaEffect_Tick asks AreaEffect_TestParticleMode, which with that
//   mode and a night phase (SunClock_GetPhase not 1-3) picks AreaEffect_UpdateActionParticles
//   over AreaEffect_HideSprites: it sets the manager visible and clears bit 0 of every enabled
//   entry's spriteFlags (the patches are drawn: moonlight), then runs the patch charge
//   (AreaEffect_UpdateGraphicsId, AreaEffect_AccumulatePlayerResource). At the default clock
//   (noon, moon phase 6) the mode is 0 and the patches are hidden.
// Django walks into the patch at (1024,1280) and holds A there: with nothing nearby,
// Player_SelectActionSequence starts sequence 7 (Player_UpdateFlaggedResourceRecovery; no sun,
// so phase 3). Inside an entry (AreaEffect_FindContainingEntry) with tetherMode 7 and phase 2-3,
// AreaEffect_UpdateActionParticles counts the manager's actionFrame up to 63 and every eighth
// frame spawns moonlight particles over Django (EffectManager_SpawnParticles(1, 1, 25, ...));
// when he lets go (sequence 0) actionFrame goes back to 0.
// Probe: tools/pilot/probes/moonlit-patch.mjs.
// Reviewed: observer moonlit-patch-v1 at the first field poll, standing in the patch, while A is
// held (actionFrame 20), at its cap (63), after letting go, and at the close.
const OBSERVER = 'moonlit-patch-v1';
const MANAGER = 0x0200010c;

export default {
  id: 'full-moon-patch-charge',
  title: 'Full moon at night - Django charges in a patch of moonlight and draws its particles',
  save: 'build/saves/0011.sav',
  rawBattery: true,
  time: '2025-11-05T22:00:00Z',
  *play(p) {
    const s16 = v => (v << 16) >> 16;
    const fields = () => {
      const m = p.u32(MANAGER), P = p.u32(0x02000580);
      const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
      return { observer: OBSERVER, scene: p.scene, story: p.story,
        hour: u8(0x03005434), moonPhase: u8(0x03005446),
        particleMode: m ? p.u16(m + 0x1c) : 0, resourceFraction: m ? p.u16(m + 0x1e) : 0,
        actionFrame: m ? p.u16(m + 0x22) : 0, count: m ? u8(m + 0x26) : 0, visible: m ? u8(m + 0x28) : 0,
        entrySpriteFlags: m ? p.u32(m + 0x2c + 8) >>> 0 : 0, entryEnabled: m ? u8(m + 0x2c + 0x9a) : 0,
        playerX: P ? s16(p.u16(P + 0x30)) : 0, playerZ: P ? s16(p.u16(P + 0x34)) : 0 };
    };
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      return f;
    }
    yield* p.continueSave();
    if (p.scene !== 3095 || p.story !== 45) return false;
    p.beginSegment();
    const life = p.life;
    for (let i = 0; i < 40 && (p.observe().dialogue.open || !p.position); i++) yield* p.tap('a', 16);
    const first = yield* sample();
    if (first.particleMode !== 1 || first.visible !== 1 || first.count !== 4) return false;
    p.caption('Into the patch of moonlight');
    if (!(yield* p.navigate([1152, 1408], { frames: 900, tolerance: 24 })).reached) return false;
    yield* p.wait(20);
    const inside = yield* sample();
    if (inside.playerX < 1052 || inside.playerX > 1252) return false;
    p.caption('Hold A in the moonlight');
    const P = () => p.$.gPlayers[0];
    let twenty = null, capped = null;
    for (let i = 0; i < 120; i++) {
      const f = fields();
      if (!twenty && f.actionFrame === 20) twenty = f;
      yield* p.hold('a', 1);
      if (twenty === f) { p.review('observer', f); }
      if (!capped && f.actionFrame === 63) { capped = f; p.review('observer', f); }
    }
    if (!twenty || !capped || P().tetherMode !== 7) return false;
    p.caption('Let go');
    yield* p.wait(40);
    const after = yield* sample();
    if (after.actionFrame !== 0) return false;
    yield* p.wait(30);
    yield* sample();
    return p.life === life && p.scene === 3095;
  },
};
