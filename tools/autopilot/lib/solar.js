// The cartridge threshold counts sensor clocks, so smaller values mean more light.
// Solar_OnTimerInterrupt (08243D28) needs a low input to enter its measurement
// phase. Use a positive threshold, even in bright sunlight.
const BRIGHT_LUX = 64;

exports.solarStatus = () => ({
  measurement: $.gSolarMeasurement | 0,
  intensity: $.gGameState?.sunIntensity ?? 0,
  level: $.gGameState?.sunLevel ?? 0,
});

// Overexposure (Solar_UpdateExposureStats, Solar_UpdateSaturatedExposure): sunlight adds to gs[0x504] up to
// 30000. From there each frame at sun level 3 or more adds the level to
// gs[0x502] (shade takes 1 off); at 5000 PlayerContact_ApplyTerrainDamage
// starts the collapse (sequence 0x23) and proc 1014 sends Django home. Only
// 180 clock seconds out of the sun clear it (Solar_HasExposureCooldownElapsed),
// and the cartridge clock is fixed in the port and the harness: once the
// exposure is full, every bright frame counts toward the collapse.
exports.EXPOSURE_FULL = 30000;
exports.overheat = () => {
  const base = g.u32(g.types.globals.gGameState.addr);
  return base ? { exposure: g.u32(base + 0x504) | 0, heat: g.s16(base + 0x502) } : { exposure: 0, heat: 0 };
};
exports.SHADE_LUX = 232;  // the harness default: no sun level

// AreaEffect_AccumulatePlayerResource (0804E618) spends 120 units per energy
// point. Player.statusFlags 0x10 permits charging and 0x20 charges eight times
// as fast (0804E730). More sunlight by itself does not recharge the gun indoors.
exports.chargeEnergy = function* (need, opts = {}) {
  const session = exports.session, before = exports.weapon().energy;
  if (before >= need) return { done: true, energy: before };
  const player = $.gPlayers[0];
  if (!player || !(player.statusFlags & 0x30)) return { done: false, energy: before, reason: 'player is in shade' };
  const previous = session.solar;
  session.setSolar(opts.lux ?? BRIGHT_LUX);
  const start = g.frameNo;
  if (opts.trace) opts.trace({ threshold: session.solar, before });
  try {
    while (g.frameNo - start < (opts.frames ?? 900) && exports.weapon().energy < need) {
      if (!$.gPlayers[0] || !(player.statusFlags & 0x30)) break;
      if (opts.stopIf?.()) break;
      // Leave a margin below the collapse (5000) once the exposure is full.
      const o = exports.overheat();
      if (o.exposure >= exports.EXPOSURE_FULL && o.heat >= 3000) break;
      yield g.press(0, 15);
    }
    const energy = exports.weapon().energy;
    return { done: energy >= need, energy, before, frames: g.frameNo - start, ...exports.solarStatus() };
  } finally {
    session.setSolar(opts.restore ?? previous);
  }
};
