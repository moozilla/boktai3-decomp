import { untilControl } from '../story.mjs';
import { armGenerators, dockCoffin, dodgeVisibleStrikes, enterPurification } from '../tactics/pile-driver.mjs';

// The Count's purification: story 59 -> 63 (and cutscene 29 to 64).
//
// Read from the game (notes/pilot-continuous_2026-12-07.md "The Count's
// purification"):
// * 6201 at story 59 holds the Pile Driver (gPileDriver, center (1900,1900))
//   with the coffin where the escort left it; its continue proc goes to 6195.
// * Pulled to the center the coffin is taken by the rig's script (mode 12,
//   phase 3) and the four generators wait for a shot each (state 2 -> 4).
// * The gun needs sunlight: the sensor change waits for a room transition
//   (p.setSunWhenIdle), so Django steps out to 2961 and back first.
// * The approach point starts the purification in 6195; darkness
//   (gGameState+0x618) falls from 2000 while the generators burn, the shadow
//   breaking one now and then; at 0 shared_6184 / proc 6192 sets story 63.
//   PileDriver_TickHazardSpawner strikes Django's spot every 600 frames.
//
//   node tools/pilot/continuous.mjs play tools/pilot/continuous/purify.mjs
const SUN = 64;
const SUN_AT = process.env.SUN_AT ?? 'back';

export default {
  id: 'purify-count',
  title: "The Count's purification (story 63)",
  params: { sun: SUN, sunAt: SUN_AT },
  *play(p) {
    const log = e => process.stderr.write(JSON.stringify({ f: p.frame, ...e }) + '\n');
    if (!(yield* untilControl(p, { log }))) return false;
    p.beginSegment();
    if (p.scene !== 6201 || p.story !== 59 || !p.observe().pileDriver) return false;
    p.caption('Out to 2961 and back, into the sun');
    // The sensor changes during a transition (setSunWhenIdle), and the new
    // sun level (gGameState+0x876) arrives a few frames into the next room.
    // Live play has no recorded solar-interrupt schedule, so the port's level
    // can arrive a poll before or after the ROM's: changed on the way out to
    // 2961 it came a poll late on the port both times tried (ticks 325,635
    // and 325,563, ROM 0x0A00, port 0). SUN_AT=back changes it on the way in.
    const level = () => p.u16(p.u32('gGameState') + 0x876);
    for (const scene of [2961, 6201]) {
      if ((scene === 2961) === (SUN_AT === 'out')) p.setSunWhenIdle(SUN);
      yield* p.navigate('CD22', { frames: 1500 });
      if (!(yield* untilControl(p, { log, quiet: 20 })) || p.scene !== scene) return false;
      yield* p.until(() => level() !== 0, 120);
      log({ scene, level: level() });
    }
    if (!(yield* p.until(() => p.status().player?.sun > 0, 240))) return false;
    p.caption('Pull the coffin into the Pile Driver');
    if (!(yield* dockCoffin(p, { log }))) return false;
    if (!(yield* untilControl(p, { log, quiet: 20 }))) return false;
    log({ docked: p.observe().pileDriver.subjects.map(s => s.state), energy: p.status().player.energy, life: p.life });
    p.caption('Four generators, one shot each');
    if (!(yield* armGenerators(p, { log }))) return false;
    log({ armed: p.frame, energy: p.status().player.energy, life: p.life });
    if (!(yield* enterPurification(p))) return false;
    log({ entered: p.scene, darkness: p.observe().pileDriver?.darkness, life: p.life });
    p.beginFight('The purification');
    // Recorded (2026-12-07) with holdPurification, which read the rig's hidden scheduledFrame;
    // replaced in ledger 17 (DECISIONS row 19). PURIFY_REACT: the reaction delay (probe only).
    const ok = yield* dodgeVisibleStrikes(p, { log, done: () => p.story >= 63,
      react: Number(process.env.PURIFY_REACT ?? 18) });
    p.endFight(ok);
    log({ purified: ok, story: p.story, life: p.life });
    return ok && (yield* untilControl(p, { log })) && p.story >= 63;
  },
};
