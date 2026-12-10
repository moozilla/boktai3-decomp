import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { test } from 'node:test';
import { openSession } from '../../port/agent/session.mjs';
import { openPilot, toward } from './pilot.mjs';
import { overlaps } from './observe.mjs';
import { romScript } from './record.mjs';
import { assess, limits, newMetrics, recordStoryLossFrame, sampleFrame, scriptedStrike, storyLossFights, summarize } from './standards.mjs';
import cloudArmorTake from './segments/dark-castle-cloud-armor.mjs';
import pirateGenerators from './segments/pirate-pile-driver-generators.mjs';
import pirateShadow from './segments/pirate-pile-driver-shadow.mjs';
import ratatoskVolley from './segments/ratatosk-first-volley.mjs';
import sabataSunlight from './segments/sabata-return-to-sun.mjs';
import vanargandBreak from './segments/vanargand-first-break.mjs';
import { enterCloudArmorRoom } from './tactics/cloud-armor.mjs';
import { firstGust } from './tactics/hresvelgr.mjs';
import { counterOrbit } from './tactics/ratatosk.mjs';

// Ledger 16: a tactic decides from what a player sees. HIDDEN_FIELDS (tools/pilot/tactics/
// pile-driver.mjs) names game state that is not on screen; no exported tactic may name one,
// except the readers listed in HIDDEN_READERS with a reason (each of which must still read one).
test('tactics read no hidden game state', async () => {
  const dir = path.join(path.dirname(new URL(import.meta.url).pathname), 'tactics');
  const { HIDDEN_FIELDS, HIDDEN_READERS } = await import('./tactics/pile-driver.mjs');
  const hidden = new RegExp(`\\b(${HIDDEN_FIELDS.join('|')})\\b`);
  const readers = new Set();
  const offenders = [];
  for (const file of fs.readdirSync(dir).filter(f => f.endsWith('.mjs')).sort()) {
    const code = fs.readFileSync(path.join(dir, file), 'utf8')
      .replace(/\/\/.*$/gm, '').replace(/\/\*[\s\S]*?\*\//g, '');
    // Each top-level declaration runs to the next one.
    const parts = code.split(/^(?=(?:export\s+)?(?:async\s+)?(?:function\*?|const|let|class)\s)/m);
    for (const part of parts) {
      const name = part.match(/^(?:export\s+)?(?:async\s+)?(?:function\*?\s*|const\s+|let\s+|class\s+)(\w+)/)?.[1];
      if (!name || name === 'HIDDEN_FIELDS' || name === 'HIDDEN_READERS') continue;
      const hit = part.match(hidden);
      if (!hit) continue;
      if (name in HIDDEN_READERS) readers.add(name);
      else offenders.push(`${file}: ${name} reads ${hit[1]}`);
    }
  }
  assert.deepEqual(offenders, []);
  assert.deepEqual([...readers].sort(), Object.keys(HIDDEN_READERS).sort());
});

test('world axes map to isometric pad directions', () => {
  const origin = { x: 0, z: 0 };
  assert.equal(toward(origin, { x: 0, z: -50 }), 'up+right');
  assert.equal(toward(origin, { x: -40, z: 50 }), 'left');
  assert.equal(toward(origin, { x: 12, z: 1 }), 'down+right');
  assert.equal(toward(origin, origin), 0);
});

test('attack overlap accounts for world height, offset and both collider bounds', () => {
  const make = (x, y, offset = 0) => ({ flags: 1, pos: { x, y, z: 0 },
    offset: { x: offset, y: 0, z: 0 }, bounds: { x: 24, y: 45, z: 24 } });
  assert.ok(overlaps(make(0, 0), make(71, 90, -23)));
  assert.ok(!overlaps(make(0, 0), make(71, 91, -23)));
  assert.ok(!overlaps(make(0, 0), make(71, 90, -22)));
  // Flag 0x200 (a golem's charge collider, 0x2301) is still a center box in
  // the game's pair test, not a span from the offset to the position.
  const charge = { flags: 0x2301, pos: { x: 3396, y: 768, z: 3712 }, offset: { x: 0, y: 128, z: 0 },
    bounds: { x: 64, y: 120, z: 64 } };
  const django = { flags: 1, pos: { x: 2580, y: 768, z: 3690 }, offset: { x: 0, y: 0, z: 0 }, bounds: { x: 24, y: 45, z: 24 } };
  assert.ok(!overlaps(charge, django));
  assert.ok(overlaps(charge, { ...django, pos: { x: 3396 - 88, y: 768, z: 3712 } }));
});

test('healing cannot erase damage and incomplete fights fail their own gate', () => {
  const state = newMetrics(12, 3588, { life: 200 });
  state.activeFight = 0;
  state.fights.push({ name: 'wind', maxLife: 200, frames: 0, damage: 0, attackAreaFrames: 0, completed: false });
  for (const [frame, life] of [[13, 185], [14, 200], [15, 185]]) {
    sampleFrame(state, frame, 3588, { life, maxLife: 200 }, frame === 13);
  }
  state.strikes.push({ hit: true }, { hit: false });
  state.healingItems = 1;
  const report = summarize(state);
  assert.equal(report.rooms[0].damage, 30);
  assert.equal(report.fights[0].damage, 30);
  assert.deepEqual(assess(report).failures, [
    'scene 3588: room damage 30', 'scene 3588: attack area 1/3 frames',
    'wind: fight damage 30', 'wind: objective unfinished', 'wind: attack area 1/3 frames',
    'connected 1/2 strikes', '1 healing items used', '1 life gains from unknown (+15), 0 allowed', '+15 life from unknown (1 gains), +0 allowed',
  ]);
});

// A Count in fake memory for the story-loss guard: { kind, mode, guard, pending, areas, health }.
function countMemory({ kind = 1, mode = 0, guard = 4, pending = 0, areas = 0, health = 1000 } = {}) {
  const task = 0x02010000, player = 0x02020000, areaManager = 0x02030000;
  const bytes = new Map();
  const put = (address, value, size) => { for (let i = 0; i < size; i++) bytes.set(address + i, (value >>> (8 * i)) & 0xff); };
  put(task + 0x94, health, 2); put(task + 0x358, kind, 4); put(task + 0x384, guard, 1);
  put(0x02000580, player, 4); put(player + 0x418, mode, 1);
  put(0x02000590, pending, 2); put(0x0200010c, areaManager, 4); put(areaManager + 0x26, areas, 1);
  const get = (address, size) => { let v = 0; for (let i = 0; i < size; i++) v |= (bytes.get(address + i) ?? 0) << (8 * i); return v >>> 0; };
  return { u8: a => get(a, 1), u16: a => get(a, 2), u32: a => get(a, 4),
    task: (list, destroy) => (list === 8 && destroy === 0x08028f48 ? task : 0) };
}

function storyLossFight(frames, { key = 'count-first-half', startStory = 87, endStory = 88, completed = true } = {}) {
  const state = newMetrics(12, 6231, { life: 200 });
  state.activeFight = 0;
  state.fights.push({ name: 'first half', maxLife: 200, frames: 0, damage: 0, attackAreaFrames: 0, completed: false,
    storyLoss: key, startScene: 6231, startStory, storyLossDamage: 0, storyLossAttackAreaFrames: 0 });
  let frame = 13;
  for (const [life, memory] of frames) {
    const fight = state.fights[0];
    if (storyLossFights[key]) recordStoryLossFrame(fight, frame, storyLossFights[key].guard(memory));
    sampleFrame(state, frame++, 6231, { life, maxLife: 200 }, true);
  }
  Object.assign(state.fights[0], { completed, endStory });
  state.activeFight = null;
  sampleFrame(state, frame, 6231, { life: frames.at(-1)[0] - 12, maxLife: 200 }, false);
  return state;
}

test('a story-loss fight keeps its damage outside the budgets but must move the story on', () => {
  const losing = [[120, countMemory()], [60, countMemory()], [42, countMemory()]];
  const report = summarize(storyLossFight(losing));
  assert.equal(report.storyLossDamage, 158);
  assert.equal(report.fights[0].storyLossDamage, 158);
  assert.equal(report.fights[0].damage, 0);
  assert.equal(report.rooms[0].damage, 12);
  assert.equal(report.rooms[0].attackAreaFrames, 0);
  assert.deepEqual(assess(report).failures, []);
  assert.deepEqual(assess(summarize(storyLossFight(losing, { endStory: 87, completed: false }))).failures,
    ['first half: the story did not move on (story 87)']);
});

test('a story-loss fight fails when the enemy could be damaged, its health fell, or it is not a listed fight', () => {
  const fail = (frames, options) => assess(summarize(storyLossFight(frames, options))).failures;
  // The Sol Trance (actionMode 2) can hurt a kind-1 Count: the fight is winnable on that frame.
  assert.match(fail([[120, countMemory()], [60, countMemory({ mode: 2 })]])[0],
    /could be damaged on 1 frames \(first 14: player actionMode 2/);
  assert.match(fail([[120, countMemory({ kind: 0 })]])[0], /Count kind 0/);
  assert.match(fail([[120, countMemory({ guard: 0 })]])[0], /damageGuard 0/);
  assert.match(fail([[120, countMemory({ pending: 1 })]])[0], /gPlayerEffectPendingCount/);
  assert.match(fail([[120, countMemory({ areas: 2 })]])[0], /2 area effects/);
  assert.deepEqual(fail([[120, countMemory()], [60, countMemory({ health: 823 })]]),
    ['first half: enemy health fell 1000 -> 823']);
  assert.deepEqual(fail([[120, countMemory()]], { startStory: 90 }),
    ['first half: began in scene 6231 story 90, not 6231/87']);
  assert.deepEqual(fail([[120, countMemory()]], { key: 'any-fight' }),
    ['first half: story-loss key any-fight is not in storyLossFights']);
  assert.ok(storyLossFights['count-first-half'].evidence.length >= 3);
});

test('every life gain is recorded with its cause and checked by the policy', () => {
  const state = newMetrics(0, 3000, { life: 100 });
  const steps = [
    [1, 90, []], [2, 120, ['Inventory_RestoreLifePercent']],        // a menu item
    [3, 110, []], [4, 112, ['Player_UpdateGrabMotion']],            // a Dark Fang bite
    [5, 114, ['Player_UpdateGrabMotion']],                          // the same bite, next frame
    [6, 150, ['Player_InitializeStatsFromScript'], 3001],           // full life at a scene start
    [7, 151, ['Player_IncreaseLifeTowardLimit', 'Player_UpdateGrabMotion'], 3001],
  ];
  for (const [frame, life, routines, scene = 3000] of steps)
    sampleFrame(state, frame, scene, { life, maxLife: 200 }, false, false, routines);
  state.strikes.push({ kind: 'dark fang', frame: 4, hit: true }, { kind: 'dark fang', frame: 7, hit: true });
  const report = summarize(state);
  assert.deepEqual(report.lifeGains.map(g => [g.class, g.from, g.to]),
    [['item', 90, 120], ['drain', 110, 114], ['scene', 114, 150], ['drain', 150, 151]]);
  assert.equal(report.healingItems, 1);
  assert.deepEqual(report.lifeGainsByClass.drain, { events: 2, life: 5 });
  assert.deepEqual(assess(report).failures.filter(f => /heal|gain|life from/.test(f)),
    ['1 healing items used', '2 life gains from drain (+5), 0 allowed', '+5 life from drain (2 gains), +0 allowed']);
  assert.deepEqual(assess(report, { ...limits, healingItems: 1, lifeGainEvents: { drain: 2 }, lifeGainLife: { drain: 5 } }).failures
    .filter(f => /heal|gain|life from/.test(f)), []);
});

test('a life-gain limit written in life points is checked in life points (audit 5)', () => {
  // iron-armor: one bite, +43 measured. A limit of 43 life must not allow 43 bites.
  const bites = n => ({ frames: 1, rooms: [], fights: [], lifeGainsByClass: { drain: { events: n, life: 43 * n } } });
  const policy = { ...limits, lifeGainEvents: { drain: 1 }, lifeGainLife: { drain: 43 } };
  assert.equal(assess(bites(1), policy).pass, true);
  assert.deepEqual(assess(bites(2), policy).failures,
    ['2 life gains from drain (+86), 1 allowed', '+86 life from drain (2 gains), +43 allowed']);
  // Life alone: one bigger bite fails on life even with the event allowed.
  assert.deepEqual(assess({ ...bites(1), lifeGainsByClass: { drain: { events: 1, life: 44 } } }, policy).failures,
    ['+44 life from drain (1 gains), +43 allowed']);
  // The ambiguous old key is refused rather than read either way.
  assert.throws(() => assess(bites(1), { ...limits, lifeGains: { drain: 43 } }), /ambiguous/);
});

test('a drain allowance covers Dark Fang bites only (ledger 22, DECISIONS row 23)', () => {
  const policy = { ...limits, lifeGainEvents: { drain: 3 }, lifeGainLife: { drain: 129 } };
  const take = (gains, attacks) => {
    const state = newMetrics(0, 5965, { life: 300 });
    let frame = 1, life = 300;
    for (const routine of gains) {
      sampleFrame(state, frame++, 5965, { life, maxLife: 410 });
      sampleFrame(state, frame++, 5965, { life: (life += 43), maxLife: 410 }, false, false, [].concat(routine));
    }
    state.strikes.push(...attacks);
    return assess(summarize(state), policy).failures;
  };
  const bite = { kind: 'dark fang', hit: true };
  // Three bites, three drains: allowed.
  assert.deepEqual(take(Array(3).fill('Player_UpdateGrabMotion'), [bite, bite, bite]), []);
  // A drain gain with no bite that latched (a missed fang, a sword swing) fails.
  assert.deepEqual(take(Array(3).fill('Player_UpdateGrabMotion'), [bite, bite, { kind: 'dark fang', hit: false }, { kind: 'sword', hit: true }]),
    ['3 drain gains but 2 connected Dark Fang bites']);
  // Contact drain (the accessory) is its own class: a bite allowance does not cover it.
  assert.deepEqual(take(['Player_UpdateGrabMotion', 'Player_RestoreHealthFromContact'], [bite, bite]),
    ['1 life gains from contact (+43), 0 allowed', '+43 life from contact (1 gains), +0 allowed']);
  // A frame running both counts as contact, the stricter class.
  assert.deepEqual(take([['Player_UpdateGrabMotion', 'Player_RestoreHealthFromContact']], [bite]),
    ['1 life gains from contact (+43), 0 allowed', '+43 life from contact (1 gains), +0 allowed']);
  // Nor can a segment allow it.
  assert.throws(() => assess({ frames: 1, rooms: [], fights: [] }, { ...limits, lifeGainEvents: { contact: 1 } }), /never allowed/);
  // Other healing stays at zero whatever the drain allowance.
  assert.deepEqual(take(['Player_UpdateGrabMotion', 'Player_RestoreLifeWithModifier'], [bite, bite]),
    ['1 life gains from pickup (+43), 0 allowed', '+43 life from pickup (1 gains), +0 allowed']);
});

test('a strike under the script lock is set apart only with no attack button read before it (ledger 22)', () => {
  const lock = 0x200;
  // No lock: always scored.
  assert.equal(scriptedStrike(0, 100, [90, 95, 99], [0, 0, 0]), false);
  // Locked, only A (message advance) and directions read: the script's.
  assert.equal(scriptedStrike(lock, 100, [80, 90, 99], [0x1, 0x10, 0x1]), true);
  // Locked, but B read within the window: scored as the player's.
  assert.equal(scriptedStrike(lock, 100, [72, 90, 99], [0, 0x2, 0]), false);
  assert.equal(scriptedStrike(lock | 0x400, 100, [99], [0x100]), false);
  // B read before the window does not count.
  assert.equal(scriptedStrike(lock, 100, [60, 69, 99], [0x2, 0x2, 0]), true);
  // The summary reports the set-apart strikes; damage is untouched by them.
  const state = newMetrics(0, 5934, { life: 100 });
  state.scriptedStrikes = [{ kind: 'solar trance', frame: 5 }];
  sampleFrame(state, 1, 5934, { life: 100, maxLife: 200 });
  sampleFrame(state, 2, 5934, { life: 60, maxLife: 200 });
  const report = summarize(state);
  assert.equal(report.scriptedStrikes.length, 1);
  assert.deepEqual(assess(report).failures, ['scene 5934: room damage 40']);
});

test('damage on a flagged walk needs a recorded cause (audit 5)', () => {
  const state = newMetrics(0, 3386, { life: 100 });
  sampleFrame(state, 1, 3386, { life: 100, maxLife: 200 });
  state.flaggedWalk = true;
  sampleFrame(state, 2, 3386, { life: 95, maxLife: 200 }, false, false, [], [{ actor: 'Popbud', attack: 'Projectile_OnContact' }]);
  sampleFrame(state, 3, 3386, { life: 91, maxLife: 200 });
  state.flaggedWalk = false;
  sampleFrame(state, 4, 3386, { life: 90, maxLife: 200 });
  const report = summarize(state);
  assert.deepEqual(report.flaggedDamage.map(h => [h.frame, h.damage, h.causes.length]), [[2, 5, 1], [3, 4, 0]]);
  assert.deepEqual(assess(report).failures, ['scene 3386: 4 damage on a flagged walk at frame 3, no recorded cause']);
  // Unflagged damage stays under the room budget only (frame 4).
  assert.equal(report.rooms[0].damage, 10);
});

test('ROM harness holds keys by input poll and splits a hold for a sensor change', () => {
  const run = { movie: [1, 4, 4, 2, 4, 0], readFrames: [1, 2, 4, 5], solar: [[3, 64]] };
  assert.match(romScript(run, 0x08219b24, [{ address: 0x02000710, offset: 0x5a4, size: 4 }], 1),
    /fasttick 8219b24\ntickdump ticks 1:4 2000710\+5a4:4,keyinput\nholdt SELECT 2\nlux 64\nholdt SELECT 1\nholdt NONE 1\n$/);
});

const fixture = ['build/saves/0023.sav', 'build/port/game/game.wasm', 'build/port/agent/types.json'];

test('gust observations report the applied push to Django and Trinity and rewind with the movie', {
  skip: !fixture.every(file => fs.existsSync(file)),
}, async () => {
  const out = fs.mkdtempSync(path.resolve('build/pilot-test-'));
  try {
    const host = await openPilot({ save: fixture[0], out });
    host.run(function* (p) {
      yield* p.continueSave();
      const force = () => p.observe().directionalForce;
      assert.equal(force().magnitude, 0);
      assert.equal(force().player, null);
      assert.equal(force().coffin, null);
      p.checkpoint('before wind');
      assert.ok(yield* p.until(() => force().player !== null, 1100));
      const observed = force();
      assert.equal(observed.magnitude, 8);
      assert.equal(observed.angle, 64);
      assert.equal(observed.threshold, 1);
      assert.deepEqual(observed.player, { x: 0, z: 8 });
      assert.deepEqual(observed.coffin, { x: 0, z: 8 });
      p.rewind('before wind');
      assert.equal(force().magnitude, 0);
      assert.equal(force().player, null);
      assert.equal(force().coffin, null);
      assert.ok(yield* p.until(() => force().player !== null, 1100));
      assert.deepEqual(force(), observed);
    });
  } finally {
    fs.rmSync(path.join(out, 'battery.sav'), { force: true });
    fs.rmdirSync(out);
  }
});

test('a dash reports the L chord and the resulting movement', {
  skip: !fixture.every(file => fs.existsSync(file)),
}, async () => {
  const out = fs.mkdtempSync(path.resolve('build/pilot-test-'));
  try {
    const host = await openPilot({ save: fixture[0], out });
    host.run(function* (p) {
      yield* p.continueSave();
      assert.ok(yield* firstGust(p));
      p.setSun(64);
      yield* p.wait(48);
      p.checkpoint('before dash');
      const step = yield* p.act('dodge', { direction: 'up+left', frames: 14 });
      p.rewind('before dash');
      const dash = yield* p.act('dodge', { direction: 'up+left', frames: 14, dash: true });
      assert.ok(dash.ok);
      assert.deepEqual(dash.samples.map(s => s.keys), [608, 608, ...Array(14).fill(96)]);
      assert.ok(dash.outcome.x < step.outcome.x);
      assert.equal(dash.outcome.z, step.outcome.z);
    });
  } finally {
    fs.rmSync(path.join(out, 'battery.sav'), { force: true });
    fs.rmdirSync(out);
  }
});

test('Sol Flare counts both an empty seek and a damaging contact', {
  skip: ![sabataSunlight.save, ...fixture.slice(1)].every(file => fs.existsSync(file)),
}, async () => {
  const out = fs.mkdtempSync(path.resolve('build/pilot-test-'));
  try {
    const host = await openPilot({ save: sabataSunlight.save, out });
    host.run(function* (p) {
      const boss = () => p.observe().enemies.find(e => e.kind === 'Sabata');
      assert.ok(yield* sabataSunlight.play(p));
      p.beginSegment();
      assert.ok(yield* p.selectAbility(1));
      yield* p.hold('l', 2);
      assert.ok(yield* p.until(() => p.status().player.actionMode === 2 &&
        p.status().player.mode <= 1, 145));
      p.checkpoint('solar form');

      yield* p.hold('b', 2);
      yield* p.wait(42);
      assert.equal(boss().life, 1312);
      assert.equal(p.summary().strikes, 1);
      assert.equal(p.summary().connected, 0);

      p.rewind('solar form');
      for (const [x, z] of [[2440, 2430], [2050, 2430]]) {
        const walked = yield* p.act('walk', { x, z, frames: 100, tolerance: 19 });
        assert.ok(walked.ok);
      }
      assert.ok(yield* p.until(() => !(boss().flags & 4), 90));
      yield* p.face(boss());
      yield* p.hold('b', 2);
      yield* p.wait(40);
      assert.equal(boss().life, 1071);
      assert.equal(p.summary().strikes, 1);
      assert.equal(p.summary().connected, 1);
      assert.equal(p.summary().attacks[0].kind, 'solar trance');
    });
  } finally {
    fs.rmSync(out, { recursive: true, force: true });
  }
});

test('a resumed generator and a restored checkpoint see the host frame immediately', {
  skip: !fixture.every(file => fs.existsSync(file)),
}, async () => {
  const session = await openSession({ save: fixture[0], print: () => {} });
  session.run(function* (g) { yield g.press(0, 100); });
  const resumedAt = session.movie.length;
  session.run(function* (g) {
    assert.equal(g.frameNo, resumedAt);
    const snapshot = session.snapshot();
    yield g.press(0, 15);
    assert.ok(g.frameNo > resumedAt);
    session.restore(snapshot);
    assert.equal(g.frameNo, resumedAt);
  });
});

test('repeating a shot after rewind credits one input timeline with one contact', {
  skip: !fixture.every(file => fs.existsSync(file)),
}, async () => {
  const out = fs.mkdtempSync(path.resolve('build/pilot-test-'));
  try {
    const host = await openPilot({ save: fixture[0], out });
    host.run(function* (p) {
      yield* p.continueSave();
      const start = p.observe();
      assert.equal(start.scene, 3588);
      assert.equal(start.enemies[0].kind, 'Hresvelgr');
      p.checkpoint('field position');
      const target = { x: start.player.x - 24, z: start.player.z };
      assert.ok(yield* p.walkTo(target.x, target.z, { tolerance: 3, frames: 5 }));
      assert.equal(p.position.x, target.x);
      p.rewind('field position');
      p.beginSegment();
      p.caption('First opening');
      p.checkpoint('opening');
      const fire = function* () {
        yield* p.face(p.observe().enemies[0]);
        yield* p.hold('b', 2);
        let sawProjectile = false;
        for (let i = 0; i < 40; i++) {
          yield* p.wait(1);
          sawProjectile ||= p.observe().projectiles.some(shot => shot.fromPlayer);
        }
        return { summary: p.summary(), target: p.observe().enemies[0], sawProjectile };
      };
      const first = yield* fire();
      assert.equal(first.sawProjectile, true);
      assert.equal(first.summary.strikes, 1);
      assert.equal(first.summary.connected, 1);
      assert.ok(first.target.life < start.enemies[0].life);
      p.caption('Discarded take');
      p.rewind('opening');
      assert.equal(p.summary().strikes, 0);
      const shot = yield* p.act('attack', { target: start.enemies[0] });
      assert.equal(shot.outcome[0].result, 'hit');
      assert.ok(shot.samples.some(s => s.keys === 2));
      assert.equal(shot.elapsedTicks, shot.to.tick - shot.from.tick);
      p.rewind('opening');
      const beforeScreenshot = p.observe();
      const beforeMetrics = structuredClone(p.summary());
      const image = yield* p.screenshot();
      assert.deepEqual(fs.readFileSync(image).subarray(0, 8), Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]));
      assert.ok(fs.statSync(image).size > 500);
      assert.deepEqual(p.observe(), beforeScreenshot);
      assert.deepEqual(p.summary(), beforeMetrics);
      assert.deepEqual(yield* fire(), first);
    });
    const run = host.recording({ id: 'test', result: true });
    assert.deepEqual(run.captions.map(c => c.text), ['First opening']);
    assert.equal(run.readFrames.filter(f => f >= run.start).length, run.metrics.frames);
    assert.equal(run.movie.length, run.start + run.metrics.frames);
  } finally {
    // No settings or game data belong in fixtures checked into the repository.
    fs.rmSync(path.join(out, 'battery.sav'), { force: true });
    fs.rmSync(path.join(out, 'shot.png'), { force: true });
    fs.rmdirSync(out);
  }
});

const lockedSave = 'build/saves/0031.sav';
test('operator observations line up with the same rendered frame and actual pad polls', {
  skip: ![lockedSave, ...fixture.slice(1)].every(file => fs.existsSync(file)),
}, async () => {
  const out = fs.mkdtempSync(path.resolve('build/pilot-test-'));
  try {
    const host = await openPilot({ save: lockedSave, out, render: true });
    host.run(function* (p) {
      yield* p.continueSave();
      yield* p.wait(25);
      const observed = yield* p.inspect({ filename: 'operator.png' });
      assert.equal(observed.screenshot.frame, observed.frame);
      assert.equal(observed.screenshot.tick, observed.tick);
      assert.ok(fs.statSync(observed.screenshot.file).size > 500);
      assert.equal(p.frame, observed.frame);
      assert.equal(p.tick, observed.tick);
      assert.ok(observed.terrain.cells.length > 0);
      const walk = yield* p.act('walk', { x: 1664, z: 2500, frames: 80 });
      assert.equal(walk.reason, 'movement locked');
      assert.equal(walk.elapsedTicks, 0);
      const hold = yield* p.act('hold', { keys: 'r', frames: 3 });
      assert.deepEqual(hold.samples.map(sample => sample.keys), [256, 256, 256]);
      assert.equal(hold.elapsedTicks, 3);
      const release = yield* p.act('release');
      assert.deepEqual(release.samples.map(sample => sample.keys), [0]);
      const event = yield* p.act('wait', { event: () => false, frames: 2 });
      assert.equal(event.reason, 'deadline');
      assert.equal(event.elapsedTicks, 2);
      p.beginSegment();
      p.caption('Measured checkpoint');
      p.checkpoint('operator');
      const move = yield* p.act('hold', { keys: 'up', frames: 3 });
      assert.equal(move.damage, 0);
      return p.status();
    });
    host.run(function* (p) {
      assert.equal(p.summary().frames, 3);
      const attempt = yield* p.act('release', { frames: 2 });
      assert.equal(attempt.to.frame - attempt.from.frame, 2);
      assert.deepEqual(attempt.samples.map(sample => sample.keys), [0, 0]);
      assert.equal(attempt.elapsedTicks, 2);
      assert.equal(p.summary().frames, 5);
      p.rewind('operator');
      assert.equal(p.summary().frames, 0);
      const chosen = yield* p.act('release');
      assert.equal(chosen.elapsedTicks, 1);
    });
    const kept = host.recording({ id: 'operator', result: true });
    assert.equal(kept.metrics.frames, 1);
    assert.deepEqual(kept.captions.map(caption => caption.text), ['Measured checkpoint']);
  } finally {
    fs.rmSync(path.join(out, 'battery.sav'), { force: true });
    fs.rmSync(path.join(out, 'operator.png'), { force: true });
    fs.rmdirSync(out);
  }
});

const nidhoggrSave = 'build/saves/0046.sav';
test('the Nidhoggr grid minions coincide with a closed damage collider', {
  skip: ![nidhoggrSave, ...fixture.slice(1)].every(file => fs.existsSync(file)),
}, async () => {
  const out = fs.mkdtempSync(path.resolve('build/pilot-test-'));
  try {
    const host = await openPilot({ save: nidhoggrSave, out });
    host.run(function* (p) {
      yield* p.continueSave();
      yield* p.wait(30);
      const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Nidhoggr');
      assert.equal(boss().life, 1198);
      assert.equal(boss().vulnerable, true);
      assert.equal(boss().tell, 'NidhoggrDuel_UpdateIdle');
      p.checkpoint('before the grid');
      const sawMinions = yield* p.until(() => p.observe().enemies.some(enemy => enemy.kind === 'Nidhoggr grid minion'), 200);
      assert.ok(sawMinions);
      assert.ok(yield* p.until(() => !boss().vulnerable, 50));
      assert.ok(p.observe().enemies.filter(enemy => enemy.kind === 'Nidhoggr grid minion').length > 2);
      p.rewind('before the grid');
      assert.equal(boss().vulnerable, true);
      assert.ok(!p.observe().enemies.some(enemy => enemy.kind === 'Nidhoggr grid minion'));
    });
  } finally {
    fs.rmSync(path.join(out, 'battery.sav'), { force: true });
    fs.rmdirSync(out);
  }
});

test('Ratatosk exposes both openings through the first health threshold', {
  skip: ![ratatoskVolley.save, ...fixture.slice(1)].every(file => fs.existsSync(file)),
}, async () => {
  const out = fs.mkdtempSync(path.resolve('build/pilot-test-'));
  try {
    const host = await openPilot({ save: ratatoskVolley.save, out });
    host.run(function* (p) {
      assert.ok(yield* ratatoskVolley.play(p));
      const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Ratatosk');
      assert.equal(boss().maxLife, 4040);
      assert.equal(boss().life, 3296);
      assert.equal(boss().phase, 2);
      assert.equal(boss().tell, 'Ratatosk_UpdateDirectionalTrigger');
      assert.equal(p.summary().connected, 6);
      assert.equal(p.summary().attackAreaFrames, 0);
      assert.equal(p.life, 372);
      p.beginSegment();
      assert.ok(yield* counterOrbit(p));
      assert.equal(boss().life, 2681);
      assert.equal(boss().healthPhase, 1);
      assert.equal(p.summary().connected, 5);
      assert.equal(p.summary().attackAreaFrames, 0);
      assert.equal(p.life, 372);
    });
  } finally {
    fs.rmSync(path.join(out, 'battery.sav'), { force: true });
    fs.rmdirSync(out);
  }
});

test('Vanargand exposes two claws when the central collider closes', {
  skip: ![vanargandBreak.save, ...fixture.slice(1)].every(file => fs.existsSync(file)),
}, async () => {
  const out = fs.mkdtempSync(path.resolve('build/pilot-test-'));
  try {
    const host = await openPilot({ save: vanargandBreak.save, out });
    host.run(function* (p) {
      assert.ok(yield* vanargandBreak.play(p));
      const boss = p.observe().enemies.find(enemy => enemy.kind === 'Vanargand');
      assert.equal(boss.life, 7316);
      assert.equal(boss.vulnerable, false);
      assert.deepEqual(boss.targets.map(({ side, life, active }) => [side, life, active]),
        [[0, 598, true], [1, 598, true]]);
      assert.equal(p.summary().connected, 4);
      assert.equal(p.life, 460);
    });
  } finally {
    fs.rmSync(path.join(out, 'battery.sav'), { force: true });
    fs.rmdirSync(out);
  }
});

test('Cloud Armor observation follows the damage collider instead of the player probe', {
  skip: ![cloudArmorTake.save, ...fixture.slice(1)].every(file => fs.existsSync(file)),
}, async () => {
  const out = fs.mkdtempSync(path.resolve('build/pilot-test-'));
  try {
    const host = await openPilot({ save: cloudArmorTake.save, out });
    host.run(function* (p) {
      yield* p.continueSave();
      yield* p.wait(30);
      assert.ok(yield* enterCloudArmorRoom(p));
      const boss = p.observe().enemies.find(e => e.kind === 'Armor');
      assert.deepEqual([boss.x, boss.y, boss.z], [1664, 512, 2070]);
      assert.notEqual(boss.x, p.position.x);
      assert.equal(boss.vulnerable, true);
      assert.deepEqual([boss.mode, boss.phase, boss.action, boss.actionPhase], [19, 1, 22, 1]);
    });
  } finally {
    fs.rmSync(path.join(out, 'battery.sav'), { force: true });
    fs.rmdirSync(out);
  }
});

test('Pile Driver shots count only when a generator accepts the contact', {
  skip: ![pirateGenerators.save, ...fixture.slice(1)].every(file => fs.existsSync(file)),
}, async () => {
  const out = fs.mkdtempSync(path.resolve('build/pilot-test-'));
  try {
    const host = await openPilot({ save: pirateGenerators.save, out });
    host.run(function* (p) {
      assert.ok(yield* pirateGenerators.play(p));
      const panel = p.observe().pileDriver;
      assert.equal(panel.active, 4);
      assert.deepEqual(panel.subjects.map(s => [s.state, s.progress, s.limit]),
        Array.from({ length: 4 }, () => [4, 1, 1]));
      yield* p.chargeAndShoot(panel.subjects[1].home, 2, 28);
      assert.equal(p.summary().strikes, 5);
      assert.equal(p.summary().connected, 4);
      assert.equal(p.observe().pileDriver.subjects[1].progress, 1);
    });
  } finally {
    fs.rmSync(path.join(out, 'battery.sav'), { force: true });
    fs.rmdirSync(out);
  }
});

test('Pile Driver shadow knockback counts as a contact and boosts the drain', {
  skip: ![pirateShadow.save, ...fixture.slice(1)].every(file => fs.existsSync(file)),
}, async () => {
  const out = fs.mkdtempSync(path.resolve('build/pilot-test-'));
  try {
    const host = await openPilot({ save: pirateShadow.save, out });
    host.run(function* (p) {
      assert.ok(yield* pirateShadow.play(p));
      const panel = p.observe().pileDriver;
      assert.equal(panel.rig.state, 2);
      assert.equal(panel.active, 4);
      assert.equal(panel.darkness, 1580);
      assert.equal(p.summary().connected, 1);
    });
  } finally {
    fs.rmSync(path.join(out, 'battery.sav'), { force: true });
    fs.rmdirSync(out);
  }
});

const deckSave = 'build/saves/0045.sav';
test('a deck cannon credits the swing only when its cooldown allows it to fire', {
  skip: ![deckSave, ...fixture.slice(1)].every(file => fs.existsSync(file)),
}, async () => {
  const out = fs.mkdtempSync(path.resolve('build/pilot-test-'));
  try {
    const host = await openPilot({ save: deckSave, out });
    host.run(function* (p) {
      yield* p.continueSave();
      yield* p.wait(20);
      const boss = () => p.observe().enemies.find(e => e.kind === 'Nidhoggr' && e.form === 'deck');
      assert.equal(boss().life, 6609);
      assert.equal(boss().tell, 'Nidhoggr_UpdateEntrance');
      assert.deepEqual(boss().targets, []);
      p.beginSegment();
      p.checkpoint('entry');
      const swing = function* () {
        assert.ok(yield* p.walkTo(4224, 2688, { frames: 55, tolerance: 17 }));
        yield* p.strike({ x: 3968, z: 2688 });
        return p.summary();
      };
      const reloading = yield* swing();
      assert.equal(reloading.strikes, 1);
      assert.equal(reloading.connected, 0);
      p.rewind('entry');
      yield* p.wait(214);
      const opened = boss();
      assert.equal(opened.tell, 'Nidhoggr_UpdateFirstPartPhase');
      assert.deepEqual(opened.targets.map(part => [part.slot, part.life]),
        [[0, 291], [1, 291], [2, 291], [3, 291], [8, 291]]);
      assert.ok(opened.targets.every(part => Number.isInteger(part.z) && Number.isInteger(part.phase)));
      const ready = yield* swing();
      assert.equal(ready.strikes, 1);
      assert.equal(ready.connected, 1);
      assert.ok(yield* p.until(() => boss().life < opened.life, 100));
      assert.ok(boss().targets.length < opened.targets.length);
    });
  } finally {
    fs.rmSync(path.join(out, 'battery.sav'), { force: true });
    fs.rmdirSync(out);
  }
});
