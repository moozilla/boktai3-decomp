// Thresholds are set before a take. A room and a fight each get their own
// damage budget; a life gain never cancels a previous loss.
// `healingItems` bounds the life gains whose cause is an item. The other
// healing causes (see lifeGainCauses) are bounded twice, both named for what
// they count: `lifeGainEvents` by gain events, `lifeGainLife` by life points
// gained. A segment that allows one Dark Trance bite of +43 sets
// { lifeGainEvents: { drain: 1 }, lifeGainLife: { drain: 43 } }. A cause class
// missing from both (script, scene, link) is reported in the summary but not
// limited: the story, not the player, chose it. The old single `lifeGains`
// limit was compared with the event count although segments wrote it as life
// points (audit 5); assess refuses it.
//
// `flaggedWalkCause`: damage taken on a walk the walk guard had flagged
// (story.mjs: after three damage warnings with no enemy near, walk on
// unguarded) must have a recorded cause, an actor and an attack kind touching
// Django on the frame or the one before (notes/audit5-fixes_2026-12-07.md).
export const limits = Object.freeze({
  roomDamageFraction: 0.12,
  fightDamageFraction: 0.12,
  hitFraction: 0.75,
  attackAreaFraction: 0.08,
  healingItems: 0,
  lifeGainEvents: Object.freeze({ drain: 0, ability: 0, pickup: 0, regeneration: 0, unknown: 0 }),
  lifeGainLife: Object.freeze({ drain: 0, ability: 0, pickup: 0, regeneration: 0, unknown: 0 }),
  flaggedWalkCause: true,
});

// Every routine of the matched C that can raise the player's life
// (Player.currentStatA, +0x424), by the class of the gain. The pilot hooks
// each one (tools/pilot/pilot.mjs) and sampleFrame records every frame on
// which life rose, with the routines that ran since the previous frame as its
// cause; a rise with none of them is `unknown`. Found by every store to
// currentStatA in src/ (notes/audit-fixes_2026-12-07.md):
//   item: the pause menu's item effects (PauseMenu_ApplyItemSlot calls the
//     effect table at 08611BF0: Inventory_RestoreLifePercent[Timed]); the
//     revive item 0x26 at zero life (PlayerContact_ApplyTerrainDamage creates
//     the HealthRestoreEffect); a script's item effect (`E` keyword); the
//     menu meter transitions of item kinds 10-14 (BUGS D8: never run).
//   drain: a Dark Fang bite (Player_UpdateGrabMotion adds the damage dealt);
//     life drain on contact (accessory reaction flag 0x20).
//   ability: Player_UpdateStatARestoreAction (spends 2 energy for 40 life).
//   pickup: Player_RestoreLifeWithModifier, the hit callback of a type-1 homing
//     particle (homing_effect.c: strike crystal and area-effect life particles)
//     when it reaches the player; it calls Player_IncreaseLifeTowardLimit.
//   regeneration: Player_IncreaseLifeTowardLimit (stat bonus flag 4 every
//     period, flag 0 while moving; the status timers items start in modes
//     1, 3, 4 and 5 instead of healing at once).
//   script, scene: story scripts that set life or level, and the player's
//     stats taken from GameState (or full, keyword `l`) when a scene starts.
//   link: the wireless game's player setup.
export const lifeGainCauses = Object.freeze({
  Inventory_RestoreLifePercent: 'item', Inventory_RestoreLifePercentTimed: 'item',
  HealthRestoreEffect_UpdateRestoration: 'item', ScriptActor_ApplyItemFromScript: 'item',
  MenuTransition_AnimateMetersToTarget: 'item', MenuTransition_UpdateWidgetFlicker: 'item',
  PlayerStatusPanel_RestoreStats: 'item',
  Player_UpdateGrabMotion: 'drain', Player_RestoreHealthFromContact: 'drain',
  Player_UpdateStatARestoreAction: 'ability',
  Player_RestoreLifeWithModifier: 'pickup',
  Player_IncreaseLifeTowardLimit: 'regeneration',
  ScriptActor_SetLifeEnergyFromScript: 'script', ScriptActor_SetLevelFromScript: 'script',
  PlayerOrbitEffect_UpdateStatTransfer: 'script',
  Player_InitializeStatsFromScript: 'scene',
  Player_RestoreLinkedActionState: 'link', LinkPlayer_InitHealth: 'link',
});

// The class of a gain whose frame ran `routines` (healing classes first, so a
// frame that ran an item effect and a scene setup counts as the item).
const classOrder = ['item', 'drain', 'ability', 'pickup', 'regeneration', 'script', 'scene', 'link'];
export function gainClass(routines) {
  const classes = new Set(routines.map(name => lifeGainCauses[name]).filter(Boolean));
  return classOrder.find(c => classes.has(c)) ?? 'unknown';
}

export function assess(metrics, policy = limits) {
  const failures = [];
  for (const room of metrics.rooms) {
    if (room.damage > Math.floor(room.maxLife * policy.roomDamageFraction))
      failures.push(`scene ${room.scene}: room damage ${room.damage}`);
    if (room.frames && room.attackAreaFrames / room.frames > policy.attackAreaFraction)
      failures.push(`scene ${room.scene}: attack area ${room.attackAreaFrames}/${room.frames} frames`);
  }
  for (const fight of metrics.fights) {
    if (fight.storyLoss) {
      if (fight.completed !== true) failures.push(`${fight.name}: the story did not move on`);
      continue;
    }
    if (fight.damage > Math.floor(fight.maxLife * policy.fightDamageFraction))
      failures.push(`${fight.name}: fight damage ${fight.damage}`);
    if (fight.completed !== true) failures.push(`${fight.name}: objective unfinished`);
    if (fight.frames && fight.attackAreaFrames / fight.frames > policy.attackAreaFraction)
      failures.push(`${fight.name}: attack area ${fight.attackAreaFrames}/${fight.frames} frames`);
  }
  if (metrics.strikes && metrics.connected / metrics.strikes < policy.hitFraction)
    failures.push(`connected ${metrics.connected}/${metrics.strikes} strikes`);
  if (metrics.healingItems > policy.healingItems) failures.push(`${metrics.healingItems} healing items used`);
  if (policy.lifeGains) throw new Error('policy.lifeGains is ambiguous: use lifeGainEvents (events) and lifeGainLife (life points)');
  const gains = metrics.lifeGainsByClass ?? {};
  for (const [kind, allowed] of Object.entries({ ...limits.lifeGainEvents, ...policy.lifeGainEvents }))
    if ((gains[kind]?.events ?? 0) > allowed)
      failures.push(`${gains[kind].events} life gains from ${kind} (+${gains[kind].life}), ${allowed} allowed`);
  for (const [kind, allowed] of Object.entries({ ...limits.lifeGainLife, ...policy.lifeGainLife }))
    if ((gains[kind]?.life ?? 0) > allowed)
      failures.push(`+${gains[kind].life} life from ${kind} (${gains[kind].events} gains), +${allowed} allowed`);
  if (policy.flaggedWalkCause !== false)
    for (const hit of metrics.flaggedDamage ?? [])
      if (!hit.causes?.length)
        failures.push(`scene ${hit.scene}: ${hit.damage} damage on a flagged walk at frame ${hit.frame}, no recorded cause`);
  if (!metrics.frames) failures.push('empty segment');
  if (metrics.died) failures.push('Django fell');
  return { pass: failures.length === 0, failures };
}

export function newMetrics(frame, scene, player) {
  return { start: frame, scene, previousLife: player.life, frames: 0, rooms: [], fights: [], activeFight: null,
    strikes: [], attackAreaFrames: 0, combatFrames: 0, healingItems: 0, died: false, lifeGains: [], itemUses: [],
    flaggedWalk: false, flaggedDamage: [] };
}

// One life gain: consecutive frames with the same class make one event (the
// revive item refills over about 150 frames).
function recordGain(metrics, frame, scene, from, to, routines) {
  const kind = gainClass(routines);
  const last = metrics.lifeGains.at(-1);
  if (last && last.class === kind && last.scene === scene && last.lastFrame === frame - 1) {
    last.to = to;
    last.lastFrame = frame;
    for (const name of routines) if (!last.routines.includes(name)) last.routines.push(name);
  } else {
    metrics.lifeGains.push({ frame, lastFrame: frame, scene, from, to, class: kind, routines: [...routines] });
    if (kind === 'item') metrics.healingItems++;
  }
}

// `scripted`: the frame runs under script control (gEngineFlags 0x200,
// ScriptUtility_IsControlFlagSet) or with a message window open. Life lost
// then is the story's doing (Lita's "shock therapy" in San Miguel sets it
// to 1), not a fight's: it is kept in `scriptedDamage` and reported, outside
// the room and fight budgets.
//
// A fight begun with `{ storyLoss: true }` (pilot beginFight) is one the
// story only lets Django lose: its script moves on only once his life is low
// (the Count's first half in 6231, story 87: proc 6230's 780-frame check
// `life < max / 5`, then cutscene 39). Its damage is kept in
// `storyLossDamage` (fight, room and segment) and its frames count no attack
// area; assess requires only that the story moved on (the segment's
// `completed`) and, as everywhere, that Django did not fall.
//
// `routines`: the life writers (lifeGainCauses) that ran since the previous
// frame. Every frame whose life is above the previous frame's is recorded in
// `lifeGains`, a scene change included, whatever its cause.
//
// `causes`: when life fell, the attacks touching Django ({ actor, attack });
// damage while `metrics.flaggedWalk` is set is kept in `flaggedDamage` with them.
export function sampleFrame(metrics, frame, scene, player, inDanger = false, scripted = false, routines = [], causes = []) {
  if (!metrics || !player?.maxLife || frame <= metrics.start) return;
  const { life, maxLife } = player;
  if (life > metrics.previousLife) recordGain(metrics, frame, scene, metrics.previousLife, life, routines);
  let room = metrics.rooms.at(-1);
  if (!room || room.scene !== scene) {
    room = { scene, maxLife, damage: 0, frames: 0, attackAreaFrames: 0 };
    metrics.rooms.push(room);
  }
  let damage = scene === metrics.scene ? Math.max(0, metrics.previousLife - life) : 0;
  const fight = metrics.fights[metrics.activeFight];
  if (scripted && damage) {
    room.scriptedDamage = (room.scriptedDamage ?? 0) + damage;
    metrics.scriptedDamage = (metrics.scriptedDamage ?? 0) + damage;
    damage = 0;
  }
  if (fight?.storyLoss) {
    // A fight the story requires Django to lose: its damage and attack-area
    // frames are kept on the fight and reported, outside every budget.
    fight.storyLossDamage += damage;
    room.storyLossDamage = (room.storyLossDamage ?? 0) + damage;
    metrics.storyLossDamage = (metrics.storyLossDamage ?? 0) + damage;
    if (inDanger) fight.storyLossAttackAreaFrames++;
    fight.frames++;
    metrics.combatFrames++;
    room.frames++;
    metrics.frames++;
    metrics.died ||= !life;
    metrics.scene = scene;
    metrics.previousLife = life;
    return;
  }
  room.damage += damage;
  if (damage && metrics.flaggedWalk)
    (metrics.flaggedDamage ??= []).push({ frame, scene, damage, causes: [...causes] });
  room.frames++;
  if (inDanger) room.attackAreaFrames++;
  metrics.frames++;
  if (fight) {
    fight.damage += damage;
    fight.frames++;
    metrics.combatFrames++;
    if (inDanger) {
      fight.attackAreaFrames++;
      metrics.attackAreaFrames++;
    }
  }
  metrics.died ||= !life;
  metrics.scene = scene;
  metrics.previousLife = life;
}

export function summarize(metrics) {
  const { start, frames, rooms, fights, strikes, combatFrames, attackAreaFrames, healingItems, died } = metrics;
  const lifeGains = metrics.lifeGains ?? [];
  const lifeGainsByClass = {};
  for (const gain of lifeGains) {
    const total = lifeGainsByClass[gain.class] ??= { events: 0, life: 0 };
    total.events++;
    total.life += gain.to - gain.from;
  }
  return { start, frames, rooms, fights, combatFrames, attackAreaFrames, healingItems, died,
    lifeGains, lifeGainsByClass, itemUses: metrics.itemUses ?? [],
    scriptedDamage: metrics.scriptedDamage ?? 0, storyLossDamage: metrics.storyLossDamage ?? 0, flaggedDamage: metrics.flaggedDamage ?? [],
    strikes: strikes.length, connected: strikes.filter(s => s.hit).length, attacks: strikes };
}
