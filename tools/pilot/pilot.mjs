import fs from 'node:fs';
import path from 'node:path';
import { openSession, png } from '../../port/agent/session.mjs';
import { clock, lux, root } from '../autopilot/lib/rom.mjs';
import { readPressedKeys } from '../autopilot/lib/tick-samples.mjs';
import { WARM_POLL, libraries, prepareBattery } from './record.mjs';
import { activeColliders, collider, dialogue, enemies, overlaps, pileDriver, player, sceneProps } from './observe.mjs';
import { assess, lifeGainCauses, limits, newMetrics, recordStoryLossFrame, sampleFrame, scriptedStrike, storyLossFights, summarize } from './standards.mjs';

const directions = [
  ['down+right', 1, 0], ['down', 1, 1], ['down+left', 0, 1], ['left', -1, 1],
  ['up+left', -1, 0], ['up', -1, -1], ['up+right', 0, -1], ['right', 1, -1],
];

export function toward(from, to) {
  const dx = to.x - from.x, dz = to.z - from.z;
  if (!dx && !dz) return 0;
  const octant = Math.round(Math.atan2(dz, dx) / (Math.PI / 4));
  return directions[(octant + 8) % 8][0];
}

// `rawBattery` loads the bank battery unchanged, so the ledger recipe needs no
// `solarBaseline` edit and counts as ordinary play. The bank batteries hold the
// never-calibrated baseline -2 in their header, which the boot keeps (it shows no
// calibration screen for a valid header), and with it Solar_GetIntensity is 0
// whatever the sensor reads. `calibrateSensor` makes continueSave calibrate first
// the way a player does, from the title's Options (see calibrateSensor below);
// the baseline is then 230 (the fixed sensor reading 232 minus 2), the value the
// old edit wrote (notes/raw-battery_2026-12-06.md).
export async function openPilot({ save, out, wasm, stages, render = false, from = null, rawBattery = false,
  calibrateSensor = false, time = clock, onBoot = null, solarIrqs = null, vblanks = null }) {
  if (!out) throw new Error('Pilot requires a private output directory');
  fs.mkdirSync(out, { recursive: true });
  const battery = rawBattery ? path.relative(root, path.resolve(save)) : prepareBattery(save, out);
  const stageFile = path.join(root, 'build/assets/stages.json');
  const stageIndex = new Map((stages ?? (fs.existsSync(stageFile) ?
    JSON.parse(fs.readFileSync(stageFile, 'utf8')) : [])).map(s => [s.scene, s]));
  let take, hookError, driver;
  // from.checkpoint: a verified port snapshot at the end of from.movie (tools/pilot/checkpoint.mjs);
  // the session replays only the first WARM_POLL polls (to reach the main loop's VBlank
  // wait, where the snapshot was taken) and jumps there instead of replaying the movie.
  const jump = from?.checkpoint ?? null;
  if (jump && jump.frame !== from.movie.length) throw new Error('The checkpoint is not at the end of the movie');
  // solarIrqs/vblanks: the ROM's recorded timing from an earlier take of the same segment
  // (run.mjs --schedule): the live run then follows the ROM's sensor and lag timing (ledger 16).
  const session = await openSession({ save: battery, wasm, render, time, solar: lux,
    ...(solarIrqs && { solarIrqs }), ...(vblanks && { vblanks }),
    movie: jump ? from.movie.slice(0, from.readFrames[WARM_POLL] + 1) : from?.movie, solarLog: from?.solar, lib: libraries,
    onWrite: (address) => { throw new Error('A pilot may only use pad inputs, attempted RAM write at ' + address.toString(16)); },
    print: text => { if (text.startsWith('[hook ')) hookError = text; },
    onBoot(g, s) {
      s.snapshot = snapshot;
      s.restore = restore;
      take = new Pilot(g, s, stageIndex, out);
      take.calibrateOnContinue = calibrateSensor;
      // Probes only (tools/pilot/probes): read-only function hooks, g.on(name, fn).
      onBoot?.(g);
    },
    onFrame(frame) { take?.sample(frame); },
  });
  const { snapshot, restore } = session;
  return {
    run(generator) {
      hookError = null;
      const outcome = session.run(function* () {
        if (driver) take.resumeDriver(driver);
        else if (jump) {
          restore({ ...jump, keys: from.movie.slice(0, jump.movie) });
          take.adoptPolls(from.readFrames);
        }
        try {
          return yield* generator(take);
        } finally {
          driver = take.saveDriver();
        }
      }, { atBoundary: Boolean(driver || from) });
      if (hookError) throw new Error(hookError);
      return outcome;
    },
    recording({ id, title, result, witnesses, policy }) {
      return { goal: id, title, save: battery, ...(time !== clock && { time }), movie: session.movie.slice(), solar: session.solarLog,
        ...(solarIrqs && { solarIrqs }), ...(vblanks && { vblanks }),
        frames: session.movie.length, readFrames: take.readFrames.filter(f => f < session.movie.length),
        start: take.metrics?.start ?? 0, end: take.status(), captions: take.captions, reviews: take.reviews, witnesses,
        objective: result === true, ...(take.metrics ? { metrics: take.summary(), quality: assess(take.summary(), { ...limits, ...policy }) } : {}) };
    },
  };
}

class Pilot {
  #g;
  #s;
  #stages;
  #out;
  #strikes;
  #hazards = [];
  #lastHazards = [];
  #projectiles = new Map();
  #lastProjectiles = [];
  #forces = {};
  #lastForces = {};
  #inDanger = false;
  #shotPlayer = 0;
  #shotColliders = [];
  #message = { open: false, id: null };
  #checkpoints = new Map();
  #lifeWriters = new Set();
  #readKeys = [];
  readFrames = [];
  captions = [];
  reviews = [];
  metrics = null;
  calibrateOnContinue = false;

  constructor(g, session, stages, out) {
    this.#g = g;
    this.#s = session;
    this.#stages = stages;
    this.#out = out;
    this.#strikes = { combo: -1, swing: null, shots: new Map(), contact: null };
    g.on('MessageWindow_ShowMessage', () => { this.#message = { open: true, id: null }; });
    g.on('Text_LookupString', ([id]) => { if (this.#message.open) this.#message.id = id; });
    g.on('MessageWindow_Clear', () => { this.#message = { open: false, id: null }; });
    const ram = new DataView(session.memory.buffer);
    g.on('Input_UpdatePadStates', () => {
      this.readFrames.push(this.frame);
      this.#readKeys.push(readPressedKeys(ram));
    });
    g.on('Collision_ProcessPairs', ([attackHead, targetHead]) => this.#contactAreas(attackHead, targetHead));

    // Record the force that the game actually added. For example, the
    // coffin can ignore a gust when the next terrain cell is uphill.
    const windStrength = g.addr('gPlayerBackgroundState');
    const trackForce = (routine, key, bodyDelta) => {
      let before;
      g.on(routine, ([address]) => {
        before = g.u16(windStrength) ? bodyDelta(address) : null;
      });
      g.on(routine, () => {
        if (!before) return;
        const after = bodyDelta(before.address);
        if (!after) return;
        const x = after.x - before.x, z = after.z - before.z;
        if (x || z) {
          const previous = this.#forces[key] ?? { x: 0, z: 0 };
          this.#forces[key] = { x: previous.x + x, z: previous.z + z };
        }
      }, { exit: true });
    };
    trackForce('Player_ApplyDirectionalForce', 'player', address => {
      const p = g.$.gPlayers[0];
      return p?.$addr === address ? { address, x: p.velocityX, z: p.velocityZ } : null;
    });
    trackForce('TetherActor_AdjustSlopeMovement', 'coffin', address => {
      const t = g.$.gTetherActor;
      return t?.$addr === address ? { address, x: t.movementDelta.x, z: t.movementDelta.z } : null;
    });

    const own = addr => g.$.gPlayers[0]?.$addr === addr;
    g.on('Player_InitializeActionContact', ([addr]) => {
      if (own(addr)) this.#strikes.combo = -1;
    });
    g.on('Player_UpdateAttackColliderMotion', ([addr]) => {
      if (!this.metrics || !own(addr)) return;
      const p = g.$.gPlayers[0];
      if (p.actionResetCounter === this.#strikes.combo) return;
      this.#strikes.combo = p.actionResetCounter;
      this.#strikes.swing = this.#strike('sword');
    });
    g.on('ActorSequence_Begin', ([addr, mode, phase]) => {
      if (!this.metrics || !own(addr)) return;
      if (mode === 38 && g.$.gPlayers[0].actionMode === 2)
        this.#strikes.flare = this.#strike('solar trance');
      // Dark Trance (Player_UpdateGrabMotion): Dark Claw starts in phase 3
      // and strikes with the cue collider; Dark Fang starts in phase 0 and
      // connects when the bite latches on (phase 1 to 2).
      if (mode === 12 && phase === 3) this.#strikes.flare = this.#strike('dark claw');
      if (mode === 12 && phase === 0) this.#strikes.fang = this.#strike('dark fang');
    });
    g.on('Player_SetActionPhase', ([addr, phase]) => {
      if (!this.metrics || !own(addr)) return;
      const p = g.$.gPlayers[0];
      // A buffered Sol Flare becomes another attack when it leaves the
      // impact phase to seek a target again.
      if (p.actionMode === 2 && p.tetherMode === 38 && p.tetherPhase === 2 && phase === 1)
        this.#strikes.flare = this.#strike('solar trance');
      if (p.tetherMode === 12 && p.tetherPhase === 1 && phase === 2) this.#hitStrike(this.#strikes.fang);
    });

    g.on('Player_SpawnSelectedAttackProjectile', ([addr]) => {
      if (this.metrics && own(addr)) { this.#shotPlayer = addr; this.#shotColliders.length = 0; }
    });
    let shotManager;
    g.on('TimedEffect_SpawnProjectile', ([manager]) => {
      shotManager = this.#shotPlayer ? manager : 0;
    });
    g.on('TimedEffect_SpawnProjectile', ([result]) => {
      if (!shotManager || (result | 0) < 0) return;
      const base = g.at(shotManager, 'struct TimedEffectManager').entries.$addr;
      const size = g.types.types['struct Task4E01Projectile'].size;
      const projectile = g.at(base + result * size, 'struct Task4E01Projectile');
      this.#shotColliders.push(projectile.colliders[0].$addr);
    }, { exit: true });
    g.on('Player_SpawnSelectedAttackProjectile', ([result]) => {
      if (!this.#shotPlayer) return;
      if (result && this.#shotColliders.length) {
        const strike = this.#strike('gun');
        for (const id of this.#shotColliders) this.#strikes.shots.set(id, strike);
      }
      this.#shotPlayer = 0;
    }, { exit: true });
    const projectileCollider = address => g.at(address, 'struct Task4E01Projectile').colliders[0].$addr;
    const explosionCollider = address => g.at(address, 'struct Explosion').collider.$addr;
    g.on('TimedEffect_RemoveFromManager', ([, projectile]) => {
      this.#strikes.shots.delete(projectileCollider(projectile));
    });
    g.on('Boss_FinalExplosions', ([projectile]) => {
      this.#strikes.explosion = this.#strikes.shots.get(projectileCollider(projectile));
    });
    g.on('Boss_FinalExplosions', () => {
      this.#strikes.explosion = undefined;
    }, { exit: true });
    g.on('Explosion_CreateWithCollisionFlags', ([address]) => {
      if (address && this.#strikes.explosion !== undefined)
        this.#strikes.shots.set(explosionCollider(address), this.#strikes.explosion);
    }, { exit: true });
    g.on('Explosion_Destroy', ([address]) => {
      this.#strikes.shots.delete(explosionCollider(address));
    });
    g.on('QuestBarrier_RequestBreakOnContact', ([attack, , address]) => {
      if (this.#attackFrom(attack) && !g.at(address, 'struct BreakableProp').destroyRequested)
        this.#strikes.barrier = { attack, address };
    });
    g.on('QuestBarrier_RequestBreakOnContact', () => {
      const hit = this.#strikes.barrier;
      if (hit && g.at(hit.address, 'struct BreakableProp').destroyRequested) this.#hit(hit.attack);
      this.#strikes.barrier = null;
    }, { exit: true });
    // A hit switch (src/objects/hit_switch.c) counts a hit when the attack
    // carries reaction flag 0x20 (the Earth lens) and its cooldown is clear:
    // a shot that raised hitCount connected.
    g.on('HitSwitch_ReceiveCollision', ([attack, , address]) => {
      if (this.#attackFrom(attack)) this.#strikes.hitSwitch = { attack, address, count: g.at(address, 'struct HitSwitchEntry').hitCount };
    });
    g.on('HitSwitch_ReceiveCollision', () => {
      const hit = this.#strikes.hitSwitch;
      if (hit && g.at(hit.address, 'struct HitSwitchEntry').hitCount > hit.count) this.#hit(hit.attack);
      this.#strikes.hitSwitch = null;
    }, { exit: true });
    // A light fixture (src/objects/light_fixtures.c) answers only the reaction flag its state
    // needs (Flame lights it, Frost puts it out): a shot that changed its state connected.
    g.on('LightFixture_OnHit', ([attack, , address]) => {
      if (this.#attackFrom(attack)) this.#strikes.fixture = { attack, address, state: g.at(address, 'struct PooledInteractable').state };
    });
    g.on('LightFixture_OnHit', () => {
      const hit = this.#strikes.fixture;
      if (hit && g.at(hit.address, 'struct PooledInteractable').state !== hit.state) this.#hit(hit.attack);
      this.#strikes.fixture = null;
    }, { exit: true });
    g.on('CallbackSlot_StartWhenTimerReady', ([attack, , address]) => {
      if (this.#attackFrom(attack) && g.at(address, 'struct CallbackSlot').state === 0)
        this.#strikes.cannon = { attack, address };
    });
    g.on('CallbackSlot_StartWhenTimerReady', () => {
      const shot = this.#strikes.cannon;
      if (shot && g.at(shot.address, 'struct CallbackSlot').state === 1) this.#hit(shot.attack);
      this.#strikes.cannon = null;
    }, { exit: true });

    for (const fn of ['Collision_CalculateDamageResponse', 'Collision_CalculateElementalResponse']) {
      g.on(fn, ([attack, target]) => {
        this.#strikes.contact = this.#attackFrom(attack) && { attack, target };
      });
      g.on(fn, () => {
        const c = this.#strikes.contact;
        if (c) {
          const target = g.at(c.target, 'struct ContactCollider');
          // Cannon activation is gated by its cooldown after contact response.
          if (target.cost > 0 && g.name(target.callback) !== 'CallbackSlot_StartWhenTimerReady') this.#hit(c.attack);
        }
        this.#strikes.contact = null;
      }, { exit: true });
    }
    g.on('IceBoulder_ApplyContactDamage', ([attack, , actor]) => {
      if (!this.#attackFrom(attack)) return;
      this.#strikes.ice = { attack, actor, health: g.at(actor, 'struct RegionActor').health };
    });
    g.on('IceBoulder_ApplyContactDamage', () => {
      const ice = this.#strikes.ice;
      if (ice && g.at(ice.actor, 'struct RegionActor').health < ice.health) this.#hit(ice.attack);
      this.#strikes.ice = null;
    }, { exit: true });
    g.on('SolarRoot_ApplyAnimationEvent', ([attack, , address]) => {
      if (!this.#attackFrom(attack)) return;
      const root = g.at(address, 'struct SolarRootEntry');
      this.#strikes.root = { attack, address, hits: root.hitCount, life: root.health };
    });
    g.on('SolarRoot_ApplyAnimationEvent', () => {
      const hit = this.#strikes.root;
      if (hit) {
        const root = g.at(hit.address, 'struct SolarRootEntry');
        if (root.hitCount > hit.hits || root.health < hit.life) this.#hit(hit.attack);
      }
      this.#strikes.root = null;
    }, { exit: true });
    g.on('PileDriverSubject_ApplyContact', ([attack, , address]) => {
      if (!this.#attackFrom(attack)) return;
      const subject = g.at(address, 'struct PileDriverSubject');
      this.#strikes.generator = { attack, address, state: subject.state, progress: subject.contactProgress };
    });
    g.on('PileDriverSubject_ApplyContact', () => {
      const hit = this.#strikes.generator;
      if (hit) {
        const subject = g.at(hit.address, 'struct PileDriverSubject');
        if (subject.contactProgress > hit.progress || (hit.state === 2 && subject.state === 3)) this.#hit(hit.attack);
      }
      this.#strikes.generator = null;
    }, { exit: true });
    g.on('PileDriverRig_ApplyContact', ([attack, , address]) => {
      if (this.#attackFrom(attack) && !g.at(address, 'struct PileDriverRig').contactForce)
        this.#strikes.rig = { attack, address };
    });
    g.on('PileDriverRig_ApplyContact', () => {
      const hit = this.#strikes.rig;
      if (hit && g.at(hit.address, 'struct PileDriverRig').contactForce) this.#hit(hit.attack);
      this.#strikes.rig = null;
    }, { exit: true });

    // Life gains (standards.mjs lifeGainCauses): every routine that can raise
    // the player's life marks the frame; sample() records each frame on which
    // life rose with the routines that ran, so a segment's healing is counted
    // by the tool, whatever the segment's code did. (HealthBurstEffect_Create,
    // hooked here before, never runs: BUGS D8.)
    for (const name of Object.keys(lifeGainCauses))
      g.on(name, () => { this.#lifeWriters.add(name); });
    // Every item applied from the pause menu, healing or not.
    g.on('PauseMenu_ApplyItemSlot', ([hud, slot]) => {
      if (!this.metrics) return;
      const category = g.at(hud, 'struct SceneHudState').actionCategory;
      const state = g.u32(g.addr('gGameState'));
      const item = g.u16(state + (category ? 0x838 : 0xa0) + slot * 2);
      this.metrics.itemUses.push({ frame: this.frame, scene: this.scene, category, slot, item, life: this.life });
    });

    // Keep the host's rewind and every JS observer on the same timeline.
    const snapshot = session.snapshot, restore = session.restore;
    session.snapshot = () => ({ game: snapshot(), observations: this.#snapshotObservations() });
    session.restore = saved => {
      restore(saved.game);
      this.#restoreObservations(saved.observations);
    };
    g.lib.session = session;
  }

  #snapshotObservations() {
    const state = structuredClone({
      metrics: this.metrics, strikes: this.#strikes, hazards: this.#hazards, lastHazards: this.#lastHazards,
      projectiles: this.#projectiles, lastProjectiles: this.#lastProjectiles,
      forces: this.#forces, lastForces: this.#lastForces,
      inDanger: this.#inDanger, message: this.#message, lifeWriters: [...this.#lifeWriters] });
    return { reads: this.readFrames.slice(), keys: this.#readKeys.slice(), captions: this.captions.slice(),
      reviews: this.reviews.slice(), state };
  }

  #restoreObservations(saved) {
    const state = structuredClone(saved.state);
    this.readFrames = saved.reads.slice();
    this.#readKeys = saved.keys.slice();
    this.captions = saved.captions.slice();
    this.reviews = (saved.reviews ?? []).slice();
    this.metrics = state.metrics;
    this.#strikes = state.strikes;
    this.#hazards = state.hazards;
    this.#lastHazards = state.lastHazards;
    this.#projectiles = state.projectiles;
    this.#lastProjectiles = state.lastProjectiles;
    this.#forces = state.forces;
    this.#lastForces = state.lastForces;
    this.#inDanger = state.inDanger;
    this.#message = state.message;
    this.#lifeWriters = new Set(state.lifeWriters ?? []);
  }

  saveDriver() {
    return { frame: this.frame, observations: this.#snapshotObservations(), checkpoints: this.#checkpoints };
  }

  // After a jump to a checkpoint: the polls of the movie before it (their keys are the
  // movie's; only polls from here on are sampled).
  adoptPolls(readFrames) {
    this.readFrames = readFrames.slice();
    this.#readKeys = readFrames.map(() => null);
  }

  resumeDriver(driver) {
    if (driver.frame !== this.frame) throw new Error('The replay ended at a different frame than the operator');
    this.#restoreObservations(driver.observations);
    this.#checkpoints = driver.checkpoints;
  }

  get frame() { return this.#s.frame; }
  get tick() { return this.readFrames.length - 1; }
  get scene() { return this.#g.$.gGameState?.unk5A4 ?? 0; }
  get story() { return this.#g.lib.story(); }
  get position() {
    const p = this.#g.$.gPlayers[0]?.position;
    return p && { x: p.x, y: p.y, z: p.z };
  }
  get life() { return this.#g.$.gPlayers[0]?.currentStatA; }
  // The agent library (port/agent/lib, tools/autopilot/lib): typed readers
  // and pad-only skills such as menuStep and advanceText. RAM writes still
  // throw (openPilot's onWrite).
  get lib() { return this.#g.lib; }
  // Typed globals, read only (`p.$.gGameState`).
  get $() { return this.#g.$; }

  status() { return { frame: this.frame, tick: this.tick, scene: this.scene, story: this.story, player: player(this.#g) }; }
  observe() {
    const g = this.#g;
    const stage = this.#stages.get(this.scene) ?? {};
    const doors = (stage.doors ?? []).map(d => ({ ...d, allowed: !d.cond?.length || g.lib.conditionsAllow(d.cond) }));
    const directionalForce = {
      magnitude: this.u16('gPlayerBackgroundState'), angle: this.u16('gPlayerBackgroundMode'),
      threshold: this.u16('gPlayerDirectionLatch'),
      player: this.#lastForces.player ?? null, coffin: this.#lastForces.coffin ?? null,
    };
    return { ...this.status(), enemies: enemies(g), ...sceneProps(g, doors), boxes: g.lib.boxes(),
      hazards: this.#lastHazards, projectiles: this.#lastProjectiles, directionalForce, pileDriver: pileDriver(g),
      dialogue: dialogue(g, this.#message), menu: g.lib.menuState(), bags: g.$.gGameState && g.lib.bags() };
  }

  tasks() { return this.#g.lib.tasks(); }
  blocks() {
    return this.#g.lib.blocks().map(({ slot, name, type, kind, x, z, top, health, pushes }) =>
      ({ slot, name, type, kind, x, z, top, health, pushes }));
  }
  platforms() {
    const g = this.#g, routeBase = g.$.gTerrainMap?.routes?.$addr ?? g.$.gTerrainMap?.routes;
    if (!routeBase) return [];
    const manager = g.$.gNamedActorManager;
    return g.lib.movingFloors().map(floor => {
      const route = routeBase + 4 + floor.routeId * 4;
      const offset = g.u16(route + 2);
      const points = Array.from({ length: g.u8(route) }, (_, i) => {
        const address = routeBase + offset + 8 * i;
        return { x: g.s16(address), z: g.s16(address + 2), wait: g.u8(address + 4) };
      });
      const { x, y, z } = floor.body.position;
      return { id: floor.name, x, y, z, state: floor.state, docked: floor.state === 3 && Boolean(floor.flags & 1),
        timer: floor.route.unknown3, points, player: manager.followName === floor.name, coffin: manager.tetherName === floor.name };
    });
  }
  read(addressOrSymbol, type) { return this.#g.at(addressOrSymbol, type).$get(); }
  u16(addressOrSymbol) { return this.#g.u16(this.#g.addr(addressOrSymbol)); }
  u32(addressOrSymbol) { return this.#g.u32(this.#g.addr(addressOrSymbol)); }
  grid() {
    const grid = this.#g.lib.grid();
    return grid && { w: grid.w, h: grid.h, cells: grid.cells };
  }

  sample(frame) {
    this.#applySun();
    const p = this.#g.$.gPlayers[0];
    const fight = this.metrics?.fights[this.metrics.activeFight];
    if (fight?.storyLoss && p && frame > this.metrics.start)
      recordStoryLossFrame(fight, frame, storyLossFights[fight.storyLoss].guard(this.#memoryReader()));
    if (this.metrics && p)
      sampleFrame(this.metrics, frame, this.scene, { life: p.currentStatA, maxLife: p.maximumStatA }, this.#inDanger,
        this.#message.open || Boolean(this.#g.u32(this.#g.addr('gEngineFlags')) & 0x200), [...this.#lifeWriters],
        p.currentStatA < this.metrics.previousLife ? this.#damageCauses() : []);
    this.#lifeWriters.clear();
    // A probe's per-frame watch (trial frames too: a rewound trial's frames
    // are sampled again on the kept path, so key what it records by frame).
    this.onSample?.(frame);
    this.#inDanger = false;
    this.#lastHazards = this.#hazards;
    this.#hazards = [];
    this.#lastProjectiles = [...this.#projectiles.values()];
    this.#projectiles.clear();
    this.#lastForces = this.#forces;
    this.#forces = {};
  }

  // The attacks touching Django on this frame or the one before, as
  // { actor, attack }: the owner's enemy kind (observe.mjs enemies) or its
  // collider callback's object, and the collider callback.
  #damageCauses() {
    const kinds = new Map(enemies(this.#g).map(e => [Number(e.id), e.kind]));
    const seen = new Map();
    for (const c of [...this.#hazards, ...this.#lastHazards].filter(h => h.touching)) {
      const actor = kinds.get(c.owner) ?? c.callback?.split('_')[0] ?? 'unknown';
      seen.set(`${actor}:${c.callback}`, { actor, attack: c.callback });
    }
    return [...seen.values()];
  }

  // Mark a walk the walk guard flagged (story.mjs): damage taken until it is
  // cleared must carry a recorded cause (standards.mjs flaggedWalkCause).
  flagWalk(on) { if (this.metrics) this.metrics.flaggedWalk = Boolean(on); }

  #contactAreas(attackHead, targetHead) {
    const g = this.#g, p = g.$.gPlayers[0];
    if (!p) return;
    const body = collider(g, g.at(p.collider.$addr, 'struct ContactCollider'));
    const attacks = activeColliders(g, attackHead, { listA: true });
    for (const c of attacks) {
      if (/Projectile|Shot|Missile|Bullet|TimedEffect_OnContact/.test(c.callback)) {
        this.#projectiles.set(c.id, { ...c, fromPlayer: this.#strikes.shots.has(c.id),
          friendly: Boolean(c.contactFlags & body.contactFlags) });
      }
    }
    const hazards = attacks.filter(c => c.owner !== p.$addr && !(c.contactFlags & body.contactFlags) &&
      (!body.collisionId || c.collisionId !== body.collisionId) &&
      (c.power > 0 || c.callback === 'Lun_HandlePlayerContact'));
    const impacts = activeColliders(g, targetHead).filter(c => /IceBoulder|Hazard|DamageController/.test(c.callback));
    for (const c of [...hazards, ...impacts]) c.touching = overlaps(c, body);
    this.#hazards.push(...hazards, ...impacts);
    if (this.metrics && hazards.some(c => c.touching)) this.#inDanger = true;
  }

  #strike(kind) {
    // A cutscene moves Django through attack sequences of its own (cutscene 107's
    // Player.motion38_to begins mode 38 in Sol form): under script control (gEngineFlags
    // 0x200) with no attack button read just before, no input made the strike, so it is
    // kept apart and not scored (play27; narrowed in ledger 22, standards.scriptedStrike).
    if (scriptedStrike(this.#g.u32(this.#g.addr('gEngineFlags')), this.frame, this.readFrames, this.#readKeys)) {
      (this.metrics.scriptedStrikes ??= []).push({ kind, frame: this.frame });
      return undefined;
    }
    const index = this.metrics.strikes.length;
    this.metrics.strikes.push({ kind, frame: this.frame, hit: false });
    return index;
  }

  #attackFrom(address) {
    return Number.isInteger(this.#attackIndex(address));
  }

  #attackIndex(address) {
    if (!this.metrics) return undefined;
    const p = this.#g.$.gPlayers[0];
    if (address === p?.statModifierContext.attackCollider.$addr) return this.#strikes.swing;
    if (address === p?.cueCollider.$addr) return this.#strikes.flare;
    return this.#strikes.shots.get(address);
  }

  #hit(address) { this.#hitStrike(this.#attackIndex(address)); }

  #hitStrike(index) {
    const strike = this.metrics.strikes[index];
    if (strike && !strike.hit) { strike.hit = true; strike.hitFrame = this.frame; }
  }

  beginSegment() {
    const p = player(this.#g);
    if (!p?.maxLife) throw new Error('Wait for the field before starting a segment');
    this.metrics = newMetrics(this.frame, this.scene, p);
    this.#strikes = { combo: -1, swing: null, shots: new Map(), contact: null };
  }

  // `storyLoss`: the key of a fight the story requires Django to lose
  // (standards.mjs storyLossFights: its evidence and its per-frame guard).
  beginFight(name, { storyLoss = null } = {}) {
    if (!this.metrics || this.metrics.activeFight !== null) throw new Error('Begin one fight inside a segment');
    if (storyLoss !== null && !Object.hasOwn(storyLossFights, storyLoss))
      throw new Error(`storyLoss must name an entry of storyLossFights (standards.mjs), not ${storyLoss}`);
    this.metrics.activeFight = this.metrics.fights.length;
    this.metrics.fights.push({ name, maxLife: player(this.#g).maxLife, frames: 0, damage: 0,
      attackAreaFrames: 0, completed: false,
      ...(storyLoss && { storyLoss, startScene: this.scene, startStory: this.story,
        storyLossDamage: 0, storyLossAttackAreaFrames: 0 }) });
  }

  endFight(completed) {
    if (this.metrics?.activeFight == null) throw new Error('No active fight');
    const fight = this.metrics.fights[this.metrics.activeFight];
    fight.completed = completed;
    if (fight.storyLoss) fight.endStory = this.story;
    this.metrics.activeFight = null;
  }

  // Game memory for a story-loss guard (standards.mjs).
  #memoryReader() {
    const g = this.#g;
    const u32 = a => g.u32(a);
    return {
      u8: a => g.u8(a), u16: a => g.u16(a), u32,
      task(list, destroy) {
        for (let t = u32(0x03005280 + list * 8), n = 0; t && n < 1024; t = u32(t + 4), n++)
          if (!(g.u16(t + 0x12) & 1) && ((u32(t + 0xc) & ~1) >>> 0) === ((destroy & ~1) >>> 0)) return t;
        return 0;
      },
    };
  }

  summary() { return summarize(this.metrics); }
  checkpoint(label) { this.#checkpoints.set(label, this.#s.snapshot()); }
  rewind(label) {
    const saved = this.#checkpoints.get(label);
    if (!saved) throw new Error('Unknown checkpoint ' + label);
    this.#s.restore(saved);
  }

  caption(text) { this.captions.push({ frame: this.frame, text }); }
  // Mark the latest input poll for a reviewed outcome in the coverage recipe.
  // `fields` are projection fields (see tools/portcov/README.md).
  review(kind, fields) { this.reviews.push({ kind, tick: this.tick, frame: this.frame, ...fields }); }

  *inspect({ filename } = {}) {
    const state = { ...this.observe(), terrain: this.grid() ?? null };
    if (!filename) return state;
    if (!this.#s.render) return { ...state, screenshot: null, screenshotReason: 'Current frame was not rendered' };
    const file = yield* this.screenshot(filename);
    return { ...state, screenshot: { file, frame: state.frame, tick: state.tick } };
  }

  *screenshot(filename = 'shot.png') {
    const dest = path.join(this.#out, path.basename(filename));
    if (this.#s.render) {
      fs.writeFileSync(dest, png(this.#s.pixels()));
      return dest;
    }
    const view = this.#s.snapshot();
    try {
      this.#s.setRender(true);
      yield* this.wait(1);
      fs.writeFileSync(dest, png(this.#s.pixels()));
      return dest;
    } finally {
      this.#s.restore(view);
      this.#s.setRender(false);
    }
  }

  *hold(keys, frames = 1) {
    if (!Number.isInteger(frames) || frames < 0) throw new RangeError('Expected a nonnegative number of frames');
    const mask = this.#g.keyMask(keys);
    if (mask > 0x3ff) throw new RangeError('Expected a GBA keypad mask');
    yield this.#g.press(mask, frames);
  }

  *wait(frames) { yield* this.hold(0, frames); }
  *tap(keys, rest = 6) { yield* this.hold(keys, 2); yield* this.wait(rest); }

  *until(test, frames = 120) {
    return yield this.#g.until(() => test(this), frames);
  }

  *act(kind, options = {}) {
    const from = this.status();
    const first = this.readFrames.length;
    const grossDamage = () => this.metrics?.rooms.reduce((total, room) => total + room.damage, 0);
    const damageBefore = grossDamage();
    let ok = true, reason = 'completed', outcome = null;
    switch (kind) {
      case 'hold':
        yield* this.hold(options.keys, options.frames);
        break;
      case 'release':
        yield* this.wait(options.frames ?? 1);
        break;
      case 'walk': {
        if (!from.player) { ok = false; reason = 'player absent'; break; }
        let movedAt = this.frame, position = this.position;
        const stop = () => {
          const p = this.#g.$.gPlayers[0];
          if (this.#message.open) reason = 'dialogue';
          else if (p.statusFlags & 0x40000) reason = 'movement locked';
          else if (p.position.x !== position.x || p.position.z !== position.z) {
            movedAt = this.frame;
            position = this.position;
          } else if (this.frame - movedAt >= 15) reason = 'blocked';
          return reason !== 'completed';
        };
        ok = yield* this.walkTo(options.x, options.z, { ...options, stop });
        outcome = this.position ?? null;
        if (!ok && reason === 'completed') reason = 'deadline';
        break;
      }
      case 'face':
        if (from.player) yield* this.face(options.target);
        outcome = this.status().player?.facing ?? null;
        ok = outcome !== null;
        if (!ok) reason = 'player absent';
        break;
      case 'dodge':
        ok = yield* this.dodge(options.direction, options.frames, { dash: options.dash });
        outcome = this.position ?? null;
        if (!ok) reason = from.player ? 'dash unavailable' : 'player absent';
        break;
      case 'attack': {
        if (!from.player) { ok = false; reason = 'player absent'; break; }
        const start = this.metrics?.strikes.length;
        if (from.player.weapon.kind === 'sword') yield* this.strike(options.target);
        else yield* this.chargeAndShoot(options.target, 2, options.frames ?? 46);
        const strikes = this.metrics?.strikes;
        if (!strikes) { ok = false; reason = 'attack outcome unknown outside a measured segment'; break; }
        const flying = new Set(this.#strikes.shots.values());
        outcome = strikes.slice(start).map((attack, index) => ({ ...attack,
          result: attack.hit ? 'hit' : flying.has(start + index) ? 'pending' : 'miss' }));
        ok = outcome.length > 0;
        if (!ok) reason = 'attack did not start';
        break;
      }
      case 'interact':
        yield* this.interact(options.target);
        outcome = { dialogue: this.#message.open };
        break;
      case 'wait':
        ok = yield* this.until(options.event, options.frames);
        reason = ok ? 'event' : 'deadline';
        break;
      default: throw new RangeError('Unknown pilot action ' + kind);
    }
    const to = this.status();
    if (to.scene !== from.scene) reason = 'scene changed';
    const samples = this.readFrames.slice(first).map((frame, index) => ({ frame, tick: first + index,
      keys: this.#readKeys[first + index] }));
    return { kind, ok, reason, outcome, from, to, elapsedTicks: samples.length, samples,
      damage: damageBefore === undefined ? null : grossDamage() - damageBefore };
  }

  // Calibrate the solar sensor from the title screen, as a player does: title
  // entry 1 (Options, src/ui/title/options.c), its first entry (Solar Sensor
  // Settings), confirm the prompt (Solar_CaptureBaseline stores the reading
  // minus 2 and writes the save header), then B back to the title. Returns the
  // new baseline.
  *calibrateSensor(frames = 3600) {
    const g = this.#g, end = this.frame + frames;
    const live = name => g.lib.tasks().find(t => !t.dead && t.update === name);
    const waitFor = function* (what, test) {
      while (!test() && this.frame < end) yield* this.wait(1);
      if (!test()) throw new Error('Sensor calibration did not reach ' + what);
    }.bind(this);
    while (!live('Options_UpdateScreen') && this.frame < end) {
      const step = yield* g.lib.menuStep({ title: 1 }, Math.min(250, end - this.frame));
      if (!step) yield* this.wait(1);
    }
    yield* waitFor('Options', () => live('Options_UpdateScreen'));
    const options = g.at(Number(live('Options_UpdateScreen').task), 'struct OptionsScreen');
    yield* waitFor('the Options prompt', () => options.state === 0);
    if (options.selection !== 0) throw new Error('Options did not open on Solar Sensor Settings');
    yield* this.wait(3);
    yield* this.hold('a', 1);
    yield* waitFor('the calibration menu', () => live('SolarCalibration_Update'));
    const step = yield* g.lib.menuStep({}, Math.max(1, end - this.frame));
    if (!step?.done) throw new Error('Sensor calibration menu did not finish');
    const baseline = g.$.gSessionState.solarBaseline;
    yield* waitFor('Options again', () => live('Options_UpdateScreen'));
    const back = g.at(Number(live('Options_UpdateScreen').task), 'struct OptionsScreen');
    yield* waitFor('the Options prompt again', () => back.state === 0);
    yield* this.wait(3);
    yield* this.hold('b', 1);
    yield* waitFor('the title', () => !live('Options_UpdateScreen'));
    return baseline;
  }

  *continueSave(frames = 3600) {
    if (this.calibrateOnContinue) {
      this.calibrateOnContinue = false;
      const baseline = yield* this.calibrateSensor();
      if (baseline !== 230) throw new Error(`Sensor calibration stored ${baseline}, not 230`);
    }
    const end = this.frame + frames;
    while (!this.position && this.frame < end) {
      // Dispatch the actual title, calibration and Continue menus. A bank
      // save can have additional setup screens on a fresh session.
      yield* this.#g.lib.menuStep({ gameStart: 'continue' }, Math.min(250, end - this.frame));
      if (!this.position) yield* this.wait(24);
    }
    if (!this.position) throw new Error('Continue did not reach the field');
    return this.status();
  }

  *walkTo(x, z, { tolerance = 24, frames = 180, held = 0, stop } = {}) {
    const scene = this.scene, end = this.frame + frames;
    const modifier = this.#g.keyMask(held);
    while (this.position && scene === this.scene) {
      const distance = Math.hypot(x - this.position.x, z - this.position.z);
      if (distance <= tolerance) return true;
      if (this.frame >= end || stop?.()) break;
      const keys = this.#g.keyMask(toward(this.position, { x, z })) | modifier;
      // A three-frame step can jump across a tight target in both directions.
      yield* this.hold(keys, Math.min(distance <= 24 ? 1 : 3, end - this.frame));
    }
    return false;
  }

  // Walk a known door box or route on the terrain. The pilot chooses the
  // destination and avoids all other known scene exits.
  *navigate(target, options = {}) {
    const avoid = this.observe().doors.map(d => d.name);
    // `allowPush`/`allowBreak`: let the navigator push blocks or break
    // crates in the way (lib.navigate plans the pushes from the terrain).
    const { allowPush = false, allowBreak = false, ...rest } = options;
    const plan = { avoid, avoidEnemies: true, ...rest, noPush: !allowPush, noBreak: !allowBreak };
    const r = yield* this.#g.lib.navigate(target, plan);
    // Enemy cells can close the only corridor (3091's door to the Iron Armor hall
    // planned no path while a registered actor stood in it, with no living enemy
    // listed): plan again through them. Damage on the way is the caller's watch
    // (story.mjs guardedNavigate).
    if (r.reason === 'no path' && !r.frames && plan.avoidEnemies && options.avoidEnemies === undefined)
      return yield* this.#g.lib.navigate(target, { ...plan, avoidEnemies: false });
    return r;
  }

  *face(target) {
    const key = typeof target === 'string' ? target : toward(this.position, target);
    if (key) yield* this.hold(key, 1);
  }

  *strike(target, { combo = 1, rest = true } = {}) {
    if (![1, 2, 3].includes(combo)) throw new RangeError('Expected a one- to three-strike combo');
    if (target) yield* this.face(target);
    yield* this.hold('b', 2);
    yield* this.wait(1);
    for (let i = 1; i < combo; i++) {
      const ready = yield* this.until(() => {
        const p = this.#g.$.gPlayers[0];
        return p?.tetherMode === 3 && p?.actionResetCounter === i - 1 && p?.tetherPhase === 2;
      }, 60);
      if (!ready) break;
      yield* this.hold('b', 2);
      yield* this.wait(1);
    }
    if (rest) yield* this.until(() => (this.#g.$.gPlayers[0]?.tetherMode ?? 255) <= 1, 120);
  }

  *guard(target, frames = 12) {
    if (target) yield* this.face(target);
    yield* this.hold('r', frames);
  }

  *dodge(direction, frames = 12, { dash = false } = {}) {
    const before = this.status().player;
    if (!before) return false;
    if (dash) {
      if (before.ability !== 0 || before.mode > 1 || (before.flags & 0x40000)) return false;
      const move = this.#g.keyMask(direction);
      yield* this.hold(move | this.#g.keyMask('l'), 2);
      const after = this.status().player;
      if (after?.mode !== 2 || after.phase !== 0) return false;
    }
    yield* this.hold(direction, frames);
    return true;
  }

  *chargeAndShoot(target, frames = 2, rest = 20) {
    if (target) yield* this.face(target);
    yield* this.hold('b', frames);
    yield* this.wait(rest);
  }

  *interact(target) {
    if (target) yield* this.face(target);
    yield* this.tap('a');
  }

  *pushBlock(name, direction) {
    const dir = ['north', 'east', 'south', 'west'].indexOf(direction);
    if (dir < 0) throw new RangeError('Expected a cardinal block push');
    const block = this.blocks().find(b => b.name === name && b.kind === 0);
    if (!block) return false;
    const { x, z } = block;
    const from = [[x, z + 1], [x - 1, z], [x, z - 1], [x + 1, z]][dir];
    const avoid = this.observe().doors.map(d => d.name);
    const result = yield* this.#g.lib.push({ x, z, dir, from }, { avoid, noBreak: true });
    return result.done;
  }

  *menuChoice(keys, rest = 24) {
    for (const key of keys) yield* this.tap(key, rest);
    return this.#g.lib.menuState();
  }

  *useItem(id) {
    const g = this.#g;
    const count = () => g.lib.bags().items.filter(item => item === id).length;
    const before = count();
    if (!before) return false;
    const result = yield* g.lib.menuSearch(() => count() < before, { max: 100, page: 1,
      keys: ['down', 'right', 'up', 'left', 'a', 'b'], settle: 16 });
    return result.done;
  }

  *quickChange(loadout) { return yield* this.#g.lib.quickChange(loadout); }

  *equipFrame(id) { return yield* this.#g.lib.equipFrame(id); }

  *equipLens(id) { return yield* this.#g.lib.equipLens(id); }

  *selectAbility(id) {
    const selected = () => this.#g.$.gPlayers[0]?.actionRequest.kind;
    for (let i = 0; i < 4 && selected() !== id; i++) {
      yield* this.hold('select', 6);
      yield* this.hold('select+l', 4);
      yield* this.wait(20);
    }
    return selected() === id;
  }

  *drag(keys, frames) { yield* this.hold(this.#g.keyMask(keys) | 1, frames); }

  *dragTo(target, options = {}) {
    const g = this.#g, previous = g.keys;
    g.keys = previous | 1;
    // A held through a scripted dialogue leaves advanceText's taps without an
    // edge: navigate then spends 20 x 900 frames per interruption on one page
    // (6201's trap and Pile Driver, 3124's cutscene: about 18,000 frames
    // each). The script has taken the coffin by then; let go before reading.
    const beforeText = () => { g.keys = previous; options.beforeText?.(); };
    try {
      return yield* this.navigate(target, { ...options, beforeText });
    } finally {
      g.keys = previous;
    }
  }

  setSun(threshold) { this.#s.setSolar(threshold); }

  // A sensor change held until the game's measurement is off (gSolarEnabled
  // 0: about 30 frames of each room transition). The ROM's sensor converts
  // over many timer interrupts and the port's reads at once, so a change while
  // a measurement runs gives the two engines different readings for some
  // frames (gGameState+0x876). A change made while it is off starts both at
  // the next measurement.
  setSunWhenIdle(threshold) { this.#pendingSun = threshold; this.#applySun(); }
  get sun() { return this.#pendingSun ?? this.#s.solar; }
  get sunPending() { return this.#pendingSun !== null; }
  #pendingSun = null;
  #applySun() {
    if (this.#pendingSun === null || this.#g.$.gSolarEnabled) return;
    this.#s.setSolar(this.#pendingSun);
    this.#pendingSun = null;
  }
}
