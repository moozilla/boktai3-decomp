// Probe (port only): what a player sees of the Ancient Tree rig's volley (PileDriver_TickAngleBurst).
// Bank 0025 to the purification in 6195 as ancient-tree-pile-driver-volley, then logs, on every
// frame from 40 frames before each aim to 80 after, the hidden schedule (for reference only) next
// to the hazards the pilot lists (p.observe().hazards: active attack colliders), the song the
// game started (Sound_PlaySong hook) and Django's position.
//   node tools/pilot/probes/probe.mjs tools/pilot/probes/pile-volley.mjs
// Env: VOLLEYS (default 1).
import { untilControl } from '../story.mjs';
import { armGenerators, dockCoffin, enterPurification } from '../tactics/pile-driver.mjs';
import { grabCoffin } from '../tactics/carry.mjs';

const log = e => process.stderr.write(JSON.stringify(e) + '\n');
const songs = [];

export default {
  id: 'probe-pile-volley',
  save: 'build/saves/0025.sav',
  rawBattery: true,
  calibrateSensor: true,
  onBoot(g) {
    g.on('Sound_PlaySong', ([song]) => { songs.push(song); });
  },
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(24);
    p.beginSegment();
    p.setSun(64);
    if (!(yield* p.until(() => p.status().player?.sun > 0, 240))) return false;
    yield* grabCoffin(p, { log });
    yield* p.dragTo([1920, 1700], { frames: 600, stopIf: () => p.story !== 84 || p.observe().pileDriver });
    if (!(yield* untilControl(p, { quiet: 20 }))) return false;
    if (!(yield* dockCoffin(p)) || !(yield* untilControl(p, { quiet: 20 }))) return false;
    if (!(yield* armGenerators(p))) return false;
    if (!(yield* enterPurification(p))) return false;
    yield* p.walkTo(2100, 4150, { frames: 300, tolerance: 20 });
    const D = () => p.$.gPileDriver;
    log({ origin: [D().origin.x, D().origin.z], rig: p.observe().pileDriver.rig });
    let volleys = Number(process.env.VOLLEYS ?? 1), after = -1;
    for (let n = 0; n < 4000 && volleys > 0; n++) {
      songs.length = 0;
      yield* p.wait(1);
      const d = D(), near = d.scheduledInterval - d.scheduledFrame <= 40 && d.scheduledFrame < d.scheduledInterval;
      if (d.scheduledFrame >= d.scheduledInterval && after < 0) after = 80;
      if (near || after >= 0 || songs.length) {
        const hz = p.observe().hazards.map(c => ({ cb: c.callback, x: c.x, z: c.z, power: c.power, touching: c.touching }));
        log({ f: p.frame, sf: d.scheduledFrame, step: d.scheduledStep, angle: d.scheduledAngle, songs: [...songs],
          pos: [p.position.x, p.position.z], life: p.life, hz });
      }
      if (after >= 0 && --after < 0) volleys--;
    }
    return true;
  },
};
