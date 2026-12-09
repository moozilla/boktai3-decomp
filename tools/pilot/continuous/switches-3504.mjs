import { advance, untilControl, locked, BRIGHT_LUX, SHADE_LUX, clearRoom, foes } from '../story.mjs';

// The way to 3522 (story 79) runs 3651 -> 3483 -> 3489 -> 3498 -> 3504 CD24.
// In 3504 Django arrives from 3498 (entrance 8) on level 1; CD24 sits on a
// level 3 shelf and the grid has no path to it. The room holds two
// HitSwitch_UpdateStatic switches (3 hits each) that count only Earth-lens
// hits (HitSwitch_ReceiveCollision: reaction flag 0x20; see
// earth-switches.mjs). The gun holds 12 energy here, enough for one switch
// (a dry run: the first took all 12, the second got nothing). 3510, behind
// 3504's CD23, has solar floors (hint 1662): the sensor goes to sun on the
// way in (p.setSunWhenIdle: it changes only at a transition), Django charges
// standing where Player.statusFlags shows 0x30, and the sensor goes back to
// shade on the way out. Then hit each switch with the Earth lens until it
// completes.
const EARTH = 5;
const VIA = { 3489: 'CD22', 3498: 'CD23' };
const CHARGE = Number(process.env.CHARGE ?? 60);

export default {
  id: 'switches-3504',
  title: 'The two Earth-lens hit switches in 3504',
  params: { charge: CHARGE },
  *play(p) {
    const log = e => process.stderr.write(JSON.stringify({ f: p.frame, ...e }) + '\n');
    if (process.env.DMG) {
      let prev = null;
      p.onSample = frame => {
        const life = p.life;
        if (life !== undefined && prev !== null && life < prev) {
          const o = p.observe(), q = p.position;
          log({ drop: prev - life, life, scene: p.scene, pos: q && [q.x, q.y, q.z], mode: o.player?.mode,
            enemies: o.enemies.map(e => [e.kind, Math.round(e.x), Math.round(e.y ?? 0), Math.round(e.z), e.life]), hazards: (o.hazards ?? []).map(h => [h.callback ?? h.kind, h.owner, h.pos && [h.pos.x, h.pos.y, h.pos.z], h.power]) });
        }
        if (life !== undefined) prev = life;
      };
    }
    if (!(yield* untilControl(p, { log }))) return false;
    p.beginSegment();
    yield* advance(p, { goal: q => q.scene === 3504, log, via: VIA });
    yield* untilControl(p, { log });
    if (p.scene !== 3504) return false;
    const open = () => p.observe().switches.filter(s => s.kind === 'hit' && !s.complete);
    log({ switches: open().map(s => [s.x, s.y, s.z, s.hits, s.required]), energy: p.lib.weapon().energy,
      enemies: p.observe().enemies.map(e => [e.kind, e.life]) });
    if (foes(p).length) {
      const ok = yield* clearRoom(p, { frames: 3600, horizon: 50 });
      log({ cleared: ok, life: p.life });
    }

    log({ bags: p.lib.bags() });
    if (process.env.SWORD) {
      yield* p.lib.quickChange({ gun: true, lens: EARTH });
      yield* p.lib.quickChange({ gun: false });
      const s = open()[0];
      log({ before: s.hits, weapon: p.lib.weapon(), element: p.status().player?.element });
      const r = yield* p.lib.hitAt(s.x >> 8, s.z >> 8, { dist: 1, hits: 3, done: () => !open().some(o => o.id === s.id) });
      log({ sword: r.reason, hits: open().find(o => o.id === s.id)?.hits ?? 'done', energy: p.lib.weapon().energy });
      return false;
    }
    if (process.env.FRUIT) {
      // A Solar Fruit (item 0x0D) from the pause menu refills the gun.
      const before = p.lib.weapon().energy;
      const r = yield* p.lib.menuSearch(() => p.lib.weapon().energy > before,
        { max: 300, page: 1, keys: ['down', 'right', 'up', 'left', 'a', 'b'], settle: 90 });
      log({ fruit: r.done, energy: p.lib.weapon().energy, bags: p.lib.bags().items });
      return false;
    }
    // Charge in 3510.
    p.setSunWhenIdle(BRIGHT_LUX);
    yield* p.navigate('CD23', { frames: 1500 });
    if (!(yield* untilControl(p, { log, quiet: 20 })) || p.scene !== 3510) { log({ arrived: p.scene }); return false; }
    // The hint (1662) opens about 130 frames in. Django charges standing at
    // the entrance (statusFlags 0x10, about 1 energy every 12 frames; a
    // probe: 14 -> 84 in 840 frames). Walking deeper risks the cell at
    // (12,9) (level 0, flag 0x40), which a probe fell through back to 3504.
    // The floor carries a standing Django back out to 3504 (a run that only
    // waited was back there within 120 frames), so walk against it toward
    // (11,6) while charging, as a probe did (14 -> 150 in 2,800 frames).
    const until = p.frame + 4000;
    while (p.frame < until && p.lib.weapon().energy < CHARGE) {
      if (locked(p)) yield* untilControl(p, { log, quiet: 20 });
      const r = yield* p.navigate([11 * 256 + 128, 6 * 256 + 128], { frames: 120, stopIf: () => p.lib.weapon().energy >= CHARGE });
      if (r.frames < 8) yield* p.wait(8);
      if (p.scene !== 3510) { log({ left: p.scene }); return false; }
    }
    log({ charge: p.lib.weapon().energy, flags: (p.$.gPlayers[0]?.statusFlags ?? 0).toString(16), life: p.life });
    if (p.lib.weapon().energy < CHARGE) return false;
    p.setSunWhenIdle(SHADE_LUX);
    // The pull is a DirectionalForce (Player_ApplyDirectionalForce): with
    // gPlayerDirectionLatch 0 here it always acts, magnitude 11, at one of
    // eight directions ((((gPlayerBackgroundMode + 0x70) & 0xFF) >> 5) + 1) << 5
    // whose target angle is re-rolled now and then (DirectionalForce_Tick). A
    // dry run held (11,6) against it for 2,300 frames (angles 110 -> 45, all
    // pulling south) and then fell. Walk out only while it pulls north
    // (direction 32, 64 or 96: velocityZ -= sin(direction) * magnitude).
    const force = () => ({ m: p.$.gPlayerBackgroundState, latch: p.$.gPlayerDirectionLatch, a: p.$.gPlayerBackgroundMode });
    const direction = () => ((((force().a + 0x70) & 0xff) >> 5) + 1) << 5;
    const north = () => [32, 64, 96].includes(direction()) || force().m < force().latch;
    const seen = [];
    let back = { reason: 'no try' };
    for (let i = 0; i < 400 && p.scene === 3510; i++) {
      if (i % 20 === 0) seen.push([p.frame, force().m, force().a, direction()]);
      if (north()) {
        back = yield* p.navigate('CD22', { frames: 90, stopIf: () => !north() });
        if (p.scene !== 3510) break;
      } else {
        yield* p.navigate([11 * 256 + 128, 6 * 256 + 128], { frames: 8, stopIf: north });
        yield* p.wait(1);
      }
    }
    log({ force: force(), seen, back: back.reason, scene: p.scene, pos: p.position && [p.position.x, p.position.z] });
    if (p.scene === 3510) back = yield* p.navigate('CD22', { frames: 600, ...(process.env.DMG && { trace: e => log({ back: e, pos: p.position && [p.position.x, p.position.z] }) }) });
    log({ back: back.reason, scene: p.scene, life: p.life });
    if (!(yield* untilControl(p, { log, quiet: 20 })) || p.scene !== 3504) return false;

    let qc = yield* p.lib.quickChange({ gun: true, lens: EARTH });
    if (!qc.done) {
      yield* p.lib.menuSearch(() => p.lib.weapon().lens === EARTH, { max: 300 });
      qc = yield* p.lib.quickChange({ gun: true, lens: EARTH });
    }
    log({ quickChange: qc.done, lens: p.lib.weapon().lens, energy: p.lib.weapon().energy });
    for (let pass = 0; pass < 3 && open().length && p.lib.weapon().energy > 0; pass++) {
      for (const s of open()) {
        if (foes(p).length) {
          // Bees come down when Django climbs toward the second switch.
          const ok = yield* clearRoom(p, { frames: 2400, horizon: 50 });
          log({ clearedBeforeHit: ok, life: p.life });
        }
        for (const dist of [2, 1, 3]) {
          const now = open().find(o => o.id === s.id);
          if (!now) break;
          const r = yield* p.lib.hitAt(s.x >> 8, s.z >> 8, { dist, hits: Math.max(1, now.required - now.hits),
            done: () => !open().some(o => o.id === s.id) });
          log({ hit: [s.x, s.z], dist, reason: r.reason, hits: open().find(o => o.id === s.id)?.hits ?? 'done', energy: p.lib.weapon().energy, life: p.life });
          if (p.scene !== 3504) return false;
        }
        yield* untilControl(p, { log });
      }
    }
    if (p.lib.weapon().gun) yield* p.lib.quickChange({ gun: false });
    yield* untilControl(p, { log });
    log({ open: open().length, energy: p.lib.weapon().energy, life: p.life });
    if (process.env.CD24) {
      const g = p.lib.grid(), rows = [];
      for (let z = 4; z < 17; z++) rows.push(Array.from({ length: g.w }, (_, x) => { const c = g.at(x, z); return c.open ? String(c.level) : '#'; }).join(''));
      log({ rows, platforms: p.platforms(), blocks: p.blocks() });
      const r = yield* p.navigate('CD24', { frames: 2400, allowPush: true, allowBreak: true });
      log({ cd24: r.reason, scene: p.scene, life: p.life });
    }
    return p.scene === 3504 && !open().length;
  },
};
