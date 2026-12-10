// Probe: bank 0012 (3154, story 49) -> the door to 3148 (one sunlit patch, ghosts); log the
// doors, the enemies and the area-effect entries, then optionally raise the sun (SUN=64) and
// wait (WAIT frames) logging enemy life.
// node tools/pilot/probes/probe.mjs tools/pilot/probes/sunlit-ghost.mjs
import { waitForField } from '../tactics/white-forest-merchant.mjs';

const env = process.env;
export default {
  save: 'build/saves/0012.sav',
  rawBattery: true,
  calibrateSensor: true,
  ...(env.TIME && { time: env.TIME }),
  *play(p) {
    const log = o => console.log(JSON.stringify({ f: p.frame, ...o }));
    yield* p.continueSave();
    yield* p.wait(20);
    const o = p.observe();
    log({ scene: p.scene, story: p.story, at: [p.position.x, p.position.z],
      doors: o.doors.map(d => [d.name, d.target ?? d.to, d.x, d.z, d.cx, d.cz].join(':')) });
    // CD22 (2560-2816, 1792-2048) leads to 3148
    if (!(yield* waitForField(p, 80))) log({ field: false });
    const r = yield* p.navigate([2700, 1920], { frames: 900, eventWait: 40 });
    log({ nav: r.reached, at: p.position && [p.position.x, p.position.z], scene: p.scene });
    yield* p.until(() => p.scene !== 3154, 120);
    yield* p.wait(120);
    log({ scene: p.scene });
    const m = p.u32(0x0200010c), s16 = v => (v << 16) >> 16, entries = [];
    const count = m ? p.u16(m + 38) & 0xff : 0;
    for (let i = 0; i < count; i++) {
      const e = m + 44 + i * 168;
      entries.push([p.u16(e + 154) & 0xff, s16(p.u16(e + 160)), s16(p.u16(e + 162)),
        s16(p.u16(e + 164)), s16(p.u16(e + 166))]);
    }
    const sc = p.$.gSunClock;
    log({ moonPhase: sc.moonPhase, hour: sc.baseHour, minute: sc.baseMinute, hourA: sc.hourA, hourB: sc.hourB,
      particleMode: m ? p.u16(m + 28) : -1, visible: m ? p.u16(m + 40) & 0xff : -1 });
    const o2 = p.observe();
    log({ scene: p.scene, story: p.story, at: p.position && [p.position.x, p.position.z], entries,
      enemies: o2.enemies.map(e => [e.kind, e.x, e.z, e.life]),
      doors: o2.doors.map(d => d.name) });
    if (env.SUN) p.setSun(Number(env.SUN));
    if (env.STAND) {
      const [x, z] = env.STAND.split(',').map(Number);
      let k = 0;
      p.onSample = () => {
        if (k++ % (env.EVERY ? Number(env.EVERY) : 8)) return;
        if (env.EVERY) {
          const list = [], s16 = v => (v << 16) >> 16;
          for (let n = p.u32(0x020004ac), i = 0; n && i < 16; n = p.u32(n), i++) {
            const a = p.u32(n + 4);
            if (!a) break;
            list.push([a.toString(16), s16(p.u16(a + 0x9c)), p.u16(a + 0x172), p.u16(a + 0x2e4),
              s16(p.u16(a + 0x5c)), s16(p.u16(a + 0x64))]);
          }
          console.log(JSON.stringify({ f: p.frame, t: p.tick, at: [p.position?.x, p.position?.z], list }));
          return;
        }
        const m2 = p.u32(0x0200010c);
        log({ at: [p.position?.x, p.position?.z], life: p.life, cov: m2 ? p.u16(m2 + 41) & 0xff : -1,
          enemies: p.observe().enemies.map(e => [e.kind, e.x, e.z, e.life, e.mode]) });
      };
      const r2 = yield* p.navigate([x, z], { frames: 900 });
      p.onSample = null;
      log({ stand: r2.reached, at: [p.position.x, p.position.z], life: p.life });
    }
    for (let i = 0; i < Number(env.WAIT ?? 0); i += 60) {
      yield* p.wait(60);
      log({ life: p.life, sun: p.status().player?.sun, enemies: p.observe().enemies.map(e => [e.kind, e.x, e.z, e.life]) });
    }
    return true;
  },
};
