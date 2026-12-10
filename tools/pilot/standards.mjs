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
  lifeGainEvents: Object.freeze({ drain: 0, contact: 0, ability: 0, pickup: 0, regeneration: 0, unknown: 0 }),
  lifeGainLife: Object.freeze({ drain: 0, contact: 0, ability: 0, pickup: 0, regeneration: 0, unknown: 0 }),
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
//   drain: a Dark Fang bite (Player_UpdateGrabMotion adds the damage dealt).
//     A segment may allow drain gains only for the bites it makes: assess
//     fails when there are more drain gains than connected Dark Fang strikes
//     (ledger 22, DECISIONS row 23).
//   contact: life drain on contact (Player_RestoreHealthFromContact, accessory
//     reaction flag 0x20). Its own class so that a bite allowance never admits
//     it; no segment allows it.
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
  Player_UpdateGrabMotion: 'drain', Player_RestoreHealthFromContact: 'contact',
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
const classOrder = ['item', 'contact', 'drain', 'ability', 'pickup', 'regeneration', 'script', 'scene', 'link'];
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
      failures.push(...storyLossFailures(fight));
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
  if (policy.lifeGainEvents?.contact || policy.lifeGainLife?.contact)
    throw new Error('contact drain is never allowed: a drain allowance is for Dark Fang bites only (DECISIONS row 23)');
  // Every drain gain must pair with a Dark Fang strike that latched on: a bite
  // allowance is the bites' own effect, not healing in general.
  if (gains.drain?.events && metrics.attacks) {
    const bites = metrics.attacks.filter(s => s.kind === 'dark fang' && s.hit).length;
    if (gains.drain.events > bites)
      failures.push(`${gains.drain.events} drain gains but ${bites} connected Dark Fang bites`);
  }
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

// Fights the story requires Django to lose. A segment marks one with
// `p.beginFight(name, { storyLoss: KEY })`; KEY must name an entry here, so a
// new story-loss fight is a reviewed change to this table with its evidence
// (ledger 12, DECISIONS row 16). Each entry gives the scene and story the
// fight starts in, the story value the loss must reach, the evidence from the
// game's scripts and code that the fight cannot be won, and `guard`, a live
// reading of the state that evidence depends on. The pilot runs the guard on
// every frame of the fight; assess fails the fight if the guard ever fails,
// if the enemy's health ever falls below its value on the first frame, or if
// the story did not reach `storyAfter` when the fight ended.
//
// `guard(read)`: read = { u8, u16, u32, task(list, destroy) } over game memory;
// returns { ok, health, reason }.
const TASK_LIST_COUNT = 8, COUNT_DESTROY = 0x08028f48, PLAYERS = 0x02000580,
  PLAYER_EFFECT_PENDING = 0x02000590, AREA_EFFECT_MANAGER = 0x0200010c;
export const storyLossFights = Object.freeze({
  'count-first-half': Object.freeze({
    scene: 6231,
    story: 87,
    storyAfter: 88,
    evidence: [
      'Script: proc 6231 at story < 88 schedules, from frame 780, a check every 6 frames of gs[0x28] < gs[0x2a] / 5 (life under a fifth of the maximum); only then does it set the first half\'s end (story 88 via the kneel, cutscene 39). Proc 6226 places the Count with -B 1 (kind, +0x358) and -s 1000.',
      'Contact damage: SceneActorGraphics_OnDamageContact (the overlay collider\'s callback) sets the cost to 0 when kind == 1 and gPlayers[0]->actionMode != 2; SceneActors_HandleDamageReaction shows 0 likewise. actionMode 2 is the Sol Trance (Player_UpdateAlternateFormCue), learned in cutscene 39, after this fight.',
      'Other damage in Count_ApplyPendingDamage: the forced hit needs damageGuard (+0x384, 4 at creation, lowered only by breakable_barrier through Count_DecrementBarrierCount) at 0; the effect hit needs SceneActorGraphics_GetEffectState: gPlayerEffectPendingCount (raised only by the Sol Trance transformation and RadialBurstEffect_DrainEnergyAndStartCue) or an area effect covering him.',
      'A health of 0 would run the Count\'s first event script, proc 6228 (story 91), the rematch\'s ending: winning would skip the story, which is why the guard below must hold on every frame.',
    ],
    guard(read) {
      const count = read.task(TASK_LIST_COUNT, COUNT_DESTROY);
      if (!count) return { ok: false, health: null, reason: 'no Count task' };
      const health = read.u16(count + 0x94);
      const player = read.u32(PLAYERS);
      const reasons = [];
      if (read.u32(count + 0x358) !== 1) reasons.push(`Count kind ${read.u32(count + 0x358)}`);
      if (!player || read.u8(player + 0x418) === 2) reasons.push('player actionMode 2 (Sol Trance)');
      if (read.u8(count + 0x384) === 0) reasons.push('Count damageGuard 0 (forced hit possible)');
      if (read.u16(PLAYER_EFFECT_PENDING) !== 0) reasons.push('gPlayerEffectPendingCount set');
      const areas = read.u32(AREA_EFFECT_MANAGER);
      if (areas && read.u8(areas + 0x26) !== 0) reasons.push(`${read.u8(areas + 0x26)} area effects`);
      return { ok: reasons.length === 0, health, reason: reasons.join(', ') };
    },
  }),
});

// One frame of a story-loss fight: the pilot's guard reading.
export function recordStoryLossFrame(fight, frame, { ok, health, reason }) {
  if (fight.enemyHealthStart === undefined) fight.enemyHealthStart = health;
  if (health !== null && (fight.enemyHealthMin === undefined || health < fight.enemyHealthMin))
    fight.enemyHealthMin = health;
  if (!ok) {
    fight.guardFailures = (fight.guardFailures ?? 0) + 1;
    fight.firstGuardFailure ??= { frame, reason };
  }
}

function storyLossFailures(fight) {
  const entry = storyLossFights[fight.storyLoss];
  if (!entry) return [`${fight.name}: story-loss key ${fight.storyLoss} is not in storyLossFights`];
  const failures = [];
  if (fight.startScene !== entry.scene || fight.startStory !== entry.story)
    failures.push(`${fight.name}: began in scene ${fight.startScene} story ${fight.startStory}, not ${entry.scene}/${entry.story}`);
  if (!fight.frames || fight.enemyHealthStart === undefined) failures.push(`${fight.name}: no guarded frame`);
  if (fight.guardFailures)
    failures.push(`${fight.name}: the enemy could be damaged on ${fight.guardFailures} frames (first ${fight.firstGuardFailure.frame}: ${fight.firstGuardFailure.reason})`);
  if (fight.enemyHealthStart !== null && fight.enemyHealthMin < fight.enemyHealthStart)
    failures.push(`${fight.name}: enemy health fell ${fight.enemyHealthStart} -> ${fight.enemyHealthMin}`);
  if (!(fight.endStory >= entry.storyAfter) || fight.completed !== true)
    failures.push(`${fight.name}: the story did not move on (story ${fight.endStory})`);
  return failures;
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
// A fight begun with `{ storyLoss: KEY }` (pilot beginFight; KEY names an
// entry of storyLossFights) is one the story only lets Django lose: its
// script moves on only once his life is low (the Count's first half in 6231,
// story 87: proc 6231's 780-frame check `life < max / 5`, then cutscene 39).
// Its damage is kept in `storyLossDamage` (fight, room and segment) and its
// frames count no attack area; assess requires the entry's guard on every
// frame, an enemy whose health never fell, the story at the entry's
// `storyAfter` when the fight ended, the segment's `completed` and, as
// everywhere, that Django did not fall.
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
    strikes: strikes.length, connected: strikes.filter(s => s.hit).length, attacks: strikes,
    scriptedStrikes: metrics.scriptedStrikes ?? [] };
}

// A strike that begins while a script holds the controls (gEngineFlags 0x200,
// SCRIPT_ENGINE_CONTROL_LOCK: cutscene 107's Player.motion38_to begins Django's
// Sol attack sequence) is the script's, not the player's, and is kept apart
// from the hit fraction (play27). Only when no attack button (B, R, L) was read
// in the SCRIPTED_STRIKE_WINDOW frames before it: a strike the player could
// have started is always scored (ledger 22, DECISIONS row 23). Damage is not
// affected here (sampleFrame's `scripted` is a separate, older rule).
export const SCRIPT_CONTROL_LOCK = 0x200;
export const ATTACK_KEYS = 0x0302; // B, R, L
export const SCRIPTED_STRIKE_WINDOW = 30;
export function scriptedStrike(engineFlags, frame, readFrames, readKeys) {
  if (!(engineFlags & SCRIPT_CONTROL_LOCK)) return false;
  for (let i = readFrames.length - 1; i >= 0 && readFrames[i] >= frame - SCRIPTED_STRIKE_WINDOW; i--)
    if (readKeys[i] & ATTACK_KEYS) return false;
  return true;
}
