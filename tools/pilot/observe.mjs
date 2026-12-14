const point = (p) => p && { x: p.x, y: p.y, z: p.z };
const name = (g, p) => p ? g.name(p) : null;
const ptr = (g, symbol) => g.types.globals[symbol] ? g.u32(g.addr(symbol)) : 0;
const view = (g, symbol, type) => ptr(g, symbol) && g.at(ptr(g, symbol), 'struct ' + type);
const hex = (n) => n.toString(16).toUpperCase().padStart(4, '0');

export function player(g) {
  const p = g.$.gPlayers[0];
  if (!p) return null;
  const weapon = g.lib.weapon();
  const game = g.$.gGameState;
  const slot = weapon.slot >= 0 && weapon.slot < 8 ? game.equippedSlots[weapon.slot] : -1;
  return { ...point(p.position), life: p.life, maxLife: p.maxLife, energy: p.energy,
    maxEnergy: p.maxEnergy, facing: p.facing, heading: p.heading, mode: p.tetherMode, phase: p.tetherPhase,
    phaseFrame: p.tetherFrame, animation: p.animationIndex, actionMode: p.actionMode, flags: p.statusFlags,
    comboIndex: p.actionResetCounter, element: p.statModifierContext.statBOverrideMode,
    tranceGauge: p.statHundredths, ability: p.actionRequest.kind,
    weapon: { kind: weapon.gun ? 'gun' : 'sword', slot: weapon.slot,
      sword: slot >= 0 && slot < 8 ? g.u8(game.$addr + 0x1c0 + 16 * slot) : null,
      frame: weapon.frame, lens: weapon.lens }, sun: game.sunLevel };
}

function deckNidhoggr(g, a) {
  // The damage callback maps separate sprite rows to the nine HP slots
  // during each cannon phase. The suspended body uses rows zero and one.
  const opening = [2, 3, 8].includes(a.mode);
  const second = [4, 5, 9].includes(a.mode);
  const rows = opening ? [6, 7, 8, 9, 14, 15, 16, 17, 19] :
    second ? [2, 3, 4, 5, 10, 11, 12, 13, 18] : a.mode === 6 ? [0, 1] : [];
  const health = a.mode === 6 ? a.groupHp : a.hp;
  const targets = rows.flatMap((row, slot) => {
    const life = health[slot];
    if (life <= 0) return [];
    const body = a.colliders[row];
    const origin = body.position, offset = body.offset;
    return [{ id: body.$addr, slot, kind: a.mode === 6 ? 'weak point' : 'attack part',
      x: origin.x + offset.x, y: origin.y + offset.y, z: origin.z + offset.z, life,
      phase: a.partState[row], phaseFrame: a.rowCounter[row], vulnerable: !(body.flags & 4) }];
  });
  return { id: a.$addr, kind: 'Nidhoggr', form: 'deck', ...point(a.pos),
    life: a.life, maxLife: a.maxLife, mode: a.mode, phase: a.state, phaseFrame: a.timer,
    tell: a.mode < 19 ? name(g, g.u32(0x0824f5c0 + 4 * a.mode)) : null,
    bridgePhase: a.suspendedState,
    attackActive: Boolean(a.attackActive), targets };
}

export function pileDriver(g) {
  const panel = g.$.gPileDriver;
  if (!panel) return null;
  const subjects = Array.from(panel.subjects).slice(0, panel.subjectCount).filter(Boolean).map(subject => ({
    id: subject.$addr, home: point(subject.home), state: subject.state,
    progress: subject.contactProgress, limit: subject.contactLimit, cooldown: subject.contactCooldown,
  }));
  const r = panel.rig;
  const rig = panel.initialMode === 1 ? { ...point(r.position), origin: point(r.origin), state: r.state,
    phaseFrame: r.stateFrame, cooldown: r.colliderHold, target: r.selectedSubject } : null;
  return { id: panel.$addr, mode: panel.initialMode, phase: panel.effectState, phaseFrame: panel.effectFrame,
    center: point(panel.center), approach: point(panel.approachPosition), active: panel.activeCount,
    subjects, darkness: g.$.gGameState?.unk618, rig };
}

export function enemies(g) {
  const out = new Map();
  for (const a of g.lib.enemies()) {
    if (!a.alive || g.lib.skeletonDefeated(a.view)) continue;
    const v = a.view;
    const update = name(g, v.onUpdate || v.update);
    const behavior = v.behaviorCallbacks?.[v.behavior];
    const phase = v.scriptedPhaseCallbacks?.[v.phase];
    out.set(a.addr, { id: a.addr, kind: update?.split('_')[0] ?? 'RoomActor', category: a.category,
      x: a.x, y: a.y, z: a.z, life: a.health, hitLock: a.hitLock, facing: v.body.direction,
      mode: a.state, phase: v.phase, behavior: v.behavior, animation: v.animationIndex,
      control: v.controlKind, stateFrame: v.stateTimer,
      update, tell: name(g, v.target || behavior || phase) });
  }
  for (const task of g.lib.tasks()) {
    if (task.dead) continue;
    const id = Number(task.task);
    if (task.update === 'Armor_Update') {
      const combatant = g.lib.armorCombatant(id);
      if (!combatant.alive) continue;
      const a = g.at(id, 'struct SceneCombatActor');
      const body = a.colliderGroup.colliders[2];
      out.set(id, { id, kind: 'Armor', ...point(body.position), life: combatant.health,
        hitLock: combatant.hitLock, guard: combatant.guard, mode: a.behavior, phase: a.behaviorPhase,
        phaseFrame: a.behaviorCounter, action: a.action, actionPhase: a.actionPhase,
        vulnerable: !(body.flags & 4) && !combatant.hitLock,
        animation: a.animationFrame, facing: a.heading, type: a.kind });
    }
    if (task.update === 'Sabata_Update') {
      const a = g.at(id, 'struct Sabata'), b = a.base;
      if (b.health <= 0 || (b.actionFlags & 2)) continue;
      out.set(id, { id, kind: 'Sabata', ...point(b.body.position), life: b.health, hitLock: a.contactHoldoff,
        mode: b.actionState, phase: b.reactionPhase, phaseFrame: b.reactionTimer, animation: b.animationSequence,
        facing: b.animationFacing8, step: b.actionPhase, stage: a.stage, flags: b.actionFlags,
        tell: name(g, b.actionCallback) });
    }
    if (task.update === 'Nidhoggr_Update') {
      const a = g.at(id, 'struct Nidhoggr');
      if (a.life > 0) out.set(id, deckNidhoggr(g, a));
    }
    if (task.update === 'NidhoggrDuel_Update') {
      const a = g.at(id, 'struct NidhoggrDuel'), b = a.base;
      if (b.locked || b.health <= 0) continue;
      out.set(id, { id, kind: 'Nidhoggr', form: 'interior', ...point(b.body.position), life: b.health, maxLife: b.maxHealth,
        facing: b.animationFacing8, mode: b.actionState, phase: b.actionPhase, phaseFrame: b.actionTimer, stage: a.movePhase,
        hitLock: a.hitInvulnerableFrames, vulnerable: !(a.damageCollider.flags & 4), flags: b.actionFlags,
        tell: name(g, b.actionCallback) });
    }
    if (task.update === 'NidhoggrDuelMinionPool_Update') {
      const pool = g.at(id, 'struct ContactSequenceOwner');
      for (let slot = 0; slot < 8; slot++) {
        const a = pool.actors[slot];
        if (!a.active || a.health <= 0) continue;
        out.set(a.$addr, { id: a.$addr, kind: 'Nidhoggr grid minion', ...point(a.position), life: a.health,
          phase: a.state, phaseFrame: a.stateFrame, animation: a.sequence.index, hitLock: a.cooldown });
      }
    }
    if (task.update === 'Ratatosk_Update' &&
        id === g.u32(g.addr('gSceneActorRegistry') + 4 * 4)) {
      const a = g.at(id, 'struct Ratatosk');
      if (a.base.health <= 0 || (a.base.actionFlags & 2)) continue;
      // sRatatoskAttackHandlers is a static table of Ratatosk_UpdateAttackSelection.c (no
      // symbol on the port): its entries by name, in source order.
      const handlers = ['Ratatosk_UpdateDebugMoveViewer', 'Ratatosk_UpdateFacePlayer',
        'Ratatosk_UpdateRelocate', 'Ratatosk_UpdateHomingRingAttack',
        'Ratatosk_UpdateShadowPuppeteer', 'Ratatosk_UpdatePuppeteer',
        'Ratatosk_UpdateSunOrbPlacement', 'Ratatosk_UpdateChakramAttack',
        'Ratatosk_UpdateSunOrbRelocation', 'Ratatosk_UpdateTaunt',
        'Ratatosk_UpdateRetreatSequence', 'Ratatosk_UpdateRepeatedRetreat'];
      const callback = a.base.actionState === 18 || a.base.actionPhase >= 17 ? a.base.actionCallback :
        handlers[a.base.actionPhase] ? g.addr(handlers[a.base.actionPhase]) : 0;
      out.set(id, { id, kind: 'Ratatosk', ...point(a.hurtCollider.position), life: a.base.health,
        maxLife: a.base.maxHealth, facing: a.base.animationFacing8, mode: a.base.actionState,
        phase: a.base.actionPhase, phaseFrame: a.base.callbackFrame, sequence: a.sequence, healthPhase: a.healthPhase,
        vulnerable: !(a.hurtCollider.flags & 4) && !(a.base.actionFlags & 0x80000),
        interruptible: Boolean(a.base.actionFlags & 16) || a.interruptLock > 0, flags: a.base.actionFlags,
        tell: name(g, callback) });
    }
    if (task.update === 'Sword_UpdateTask') {
      // The Sword mini-boss (DB8D, 4649): its body (the hilt) takes the hits; its four blades
      // (components) fly the attacks.
      const a = g.at(id, 'struct SwordTask');
      if (a.health <= 0) continue;
      out.set(id, { id, kind: 'Sword', ...point(a.body.position), life: a.health,
        vulnerable: !(a.body.flags & 4), update: name(g, a.update), tell: name(g, a.attackUpdate),
        blades: Array.from({ length: a.count }, (_, i) => a.components[i]).map(c => ({ ...point(c.attack.position),
          update: name(g, c.update), armed: !(c.attack.flags & 4) })) });
    }
    if (task.update === 'Vanargand_Update') {
      const a = g.at(id, 'struct VanargandPairAttack');
      if (a.base.health <= 0 || (a.base.actionFlags & 2)) continue;
      const part = a.part, center = part.collider;
      const targets = [];
      if (a.pair) for (let side = 0; side < 2; side++) {
        const half = a.pair.halves[side], c = half.damageCollider;
        if (half.health > 0) targets.push({ id: c.$addr, side, ...point(c.position),
          life: half.health, maxLife: half.maxHealth, active: Boolean(half.active),
          vulnerable: !(c.flags & 4), state: half.requestedState, stateFrame: half.stateTimer,
          phase: half.actionCounters[0], phaseFrame: half.actionCounters[1] });
      }
      out.set(id, { id, kind: 'Vanargand', ...point(center.position), life: a.base.health,
        mode: a.base.actionMode, phase: a.base.actionPhase, phaseFrame: a.base.actionTimer, state: a.base.actionState,
        stateFrame: a.base.callbackFrame, flags: a.base.actionFlags, vulnerable: !(center.flags & 4), hitLock: part.contactCooldown,
        breaks: part.breaks, targets,
        tell: name(g, a.base.actionCallback) });
    }
    if (task.update === 'MuspellHead_UpdateState') {
      const a = g.at(id, 'struct MuspellHead');
      if (a.health <= 0 || a.dead) continue;
      out.set(id, { id, kind: 'MuspellHead', ...point(a.origin), life: a.health,
        active: Boolean(a.active), enabled: Boolean(a.enabled), phase: a.phase,
        phaseFrame: a.timer, tell: name(g, a.action) });
    }
  }
  for (const a of [...g.lib.vampireTargets(), ...g.lib.axeArmorTargets()]) {
    const axe = a.category === 'AxeArmor' && g.at(a.addr, 'struct AxeArmor');
    // The Count runs a scripted command queue; its current action state
    // (SceneActorAnimation_*, SceneActors_*) is the tell.
    const count = a.boss === 'Vampire' && g.at(a.addr, 'struct StateActor');
    out.set(a.addr, { id: a.addr, kind: a.boss ?? a.category, x: a.x, y: a.y, z: a.z, life: a.health,
      hitLock: a.hitLock, tell: axe ? name(g, axe.update) : count ? name(g, count.actionCallback) : null,
      ...(count && { phase: count.actionState, phaseFrame: count.actionTimer, hidden: a.hidden,
        solarWeak: a.solarWeak }) });
  }
  const h = view(g, 'gHresvelgr', 'HresvelgrTravelActor');
  if (h && h.base.health > 0 && !(h.base.actionFlags & 2)) {
    out.set(h.$addr, { id: h.$addr, kind: 'Hresvelgr', ...point(h.base.body.position), life: h.base.health,
      facing: h.base.animationFacing8, mode: h.base.actionState, phase: h.action.state, phaseFrame: h.action.frame,
      behavior: h.behavior.state, tell: name(g, h.base.actionCallback), flags: h.base.actionFlags,
      hitLock: h.invulnerabilityTimer,
      trinityHits: g.lib.hresvelgrTrinityHits() });
  }
  return [...out.values()];
}

export function collider(g, c) {
  return { id: c.$addr, owner: Number(c.owner), callback: name(g, c.callback), flags: c.flags,
    collisionId: c.collisionId, contactFlags: c.contactFlags, element: c.reactionFlags,
    power: c.unknown3C, bounds: point(c.bounds), pos: point(c.position), offset: point(c.offset) };
}

// Pending colliders are flushed at the end of a scheduler pass. This reader
// runs at Collision_ProcessPairs entry to see the same list the game will use.
// Collision_ProcessPairs skips flag 4 only on the list-B (target) collider; a
// list-A (pending/attack) collider with flag 4 still overlaps and calls back,
// so an attack list is read with { listA: true } to keep those.
export function activeColliders(g, head, { listA = false } = {}) {
  const out = [];
  for (let c = g.at(head, 'struct ContactCollider').next, i = 0; c && i < 512; c = c.next, i++) {
    if (listA || !(c.flags & 4)) out.push(collider(g, c));
  }
  return out;
}

// The game's pair test (Collision_ProcessPairs -> Box_Overlaps): centers at
// position + offset (PositionList_UpdateTranslatedCoordinates), half extents
// summed into an s16, for every collider. Flag 0x200 does not change it: the
// segment test (Collider_TestSegmentCollision, start at x, end at offset) has
// no caller. Reading 0x200 colliders as a box from the offset (0) to the
// position flagged a charging golem (0x2301) as covering the whole room
// corner toward the origin: 3441's "attack area" frames with no contact.
export function overlaps(attack, body) {
  return ['x', 'y', 'z'].every(axis => {
    const e = ((attack.bounds[axis] + body.bounds[axis]) << 16) >> 16;
    const a = attack.pos[axis] + attack.offset[axis], b = body.pos[axis] + body.offset[axis];
    return a - e <= b && b - e <= a;
  });
}

export function sceneProps(g, doors) {
  const switches = [];
  const hit = view(g, 'gHitSwitchManager', 'HitSwitchManager');
  if (hit) for (let i = 0; i < Math.min(hit.count, 8); i++) {
    const s = hit.entries[i];
    switches.push({ kind: 'hit', id: s.$addr, ...point(s.world), hits: s.hitCount, required: s.requiredHits,
      complete: Boolean(s.completed), update: name(g, s.update) });
  }
  for (const s of g.lib.floorSwitches()) switches.push({ ...s, kind: 'floor', id: hex(s.name) });
  const crates = view(g, 'gWoodenCrateManager', 'WoodenCrateManager');
  if (crates) for (let i = 0; i < 12; i++) {
    if (!(crates.used & (1 << i))) continue;
    const c = crates.slots[i];
    if (c.releaseScript) switches.push({ kind: 'crate', id: hex(c.name), ...point(c.origin),
      active: Boolean(c.crateFlags & 16), cooldown: c.collider.responseValue });
    // A crate with a toggle script is a lever: a strike runs the script
    // (WoodenCrate_UpdateToggleAnimation).
    if (c.toggleScript) switches.push({ kind: 'lever', id: hex(c.name), ...point(c.origin),
      state: c.state, toggles: c.triggerCount, script: c.toggleScript });
  }
  const chests = [];
  const manager = view(g, 'gTriggerManager', 'TriggerManager');
  for (let c = manager?.head, n = 0; c && n < 128; c = c.next, n++) {
    if (c.type === 1 && !(c.flags & 1)) chests.push({ id: c.id, kind: c.kind, ...point(c.position),
      visible: Boolean(c.visible), state: name(g, c.update) });
  }
  const t = view(g, 'gTetherActor', 'TetherActor');
  const coffin = t ? { ...point(t.position), mode: t.state, phase: t.statePhase, script: t.interactionScriptId,
    grip: t.secondaryValue, gripMax: t.secondaryMaximum, locked: Boolean(t.interactionLock),
    life: t.currentValue, maxLife: t.maximumValue, attached: g.$.gPlayers[0]?.tetherMode === 6 } : null;
  const solarAreas = [];
  const areas = view(g, 'gAreaEffectManager', 'AreaEffectManager');
  if (areas) for (let i = 0; i < Math.min(areas.count, 16); i++) {
    const a = areas.entries[i];
    solarAreas.push({ id: a.tag, enabled: Boolean(a.enabled), kind: a.kind,
      x0: a.xMin, x1: a.xMax, z0: a.zMin, z1: a.zMax });
  }
  const roots = [];
  const growth = view(g, 'gGrowthHazardManager', 'SolarRootManager');
  if (growth) for (let i = 0; i < Math.min(growth.count, 4); i++) {
    const entry = growth.entries[i];
    roots.push({ index: i, ...point(entry.position), state: entry.state, life: entry.health,
      hits: entry.hitCount, required: entry.hitsRequired, occupiesCell: Boolean(entry.occupiesCell) });
  }
  const boulders = [];
  const pool = view(g, 'gRegionActorPool', 'RegionSpriteManager');
  if (pool && g.name(pool.task.update) === 'IceBoulderPool_UpdateActors') {
    for (let i = 0; i < 32; i++) {
      if (!(pool.used & (1 << i))) continue;
      const b = pool.actors[i];
      boulders.push({ id: b.$addr, ...point(b.origin), life: b.health, variant: b.variant,
        mode: b.mode, flags: b.behaviorFlags, frame: b.frames });
    }
  }
  return { chests, switches, coffin, solarAreas, roots, boulders, doors: g.lib.boxes().filter(b => doors.some(d => d.box === b.name))
    .map(box => ({ ...box, links: doors.filter(d => d.box === box.name) })) };
}

export function dialogue(g, message) {
  const w = view(g, 'gMessageWindow', 'MessageWindow');
  return { ...message, index: w?.messageIndex, choices: w?.state?.choiceCount,
    selected: w?.state?.selectedChoices?.[0], callback: name(g, w?.callback) };
}
