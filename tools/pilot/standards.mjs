// Thresholds are set before a take. A room and a fight each get their own
// damage budget; a life gain never cancels a previous loss.
export const limits = Object.freeze({
  roomDamageFraction: 0.12,
  fightDamageFraction: 0.12,
  hitFraction: 0.75,
  attackAreaFraction: 0.08,
  healingItems: 0,
});

export function assess(metrics, policy = limits) {
  const failures = [];
  for (const room of metrics.rooms) {
    if (room.damage > Math.floor(room.maxLife * policy.roomDamageFraction))
      failures.push(`scene ${room.scene}: room damage ${room.damage}`);
    if (room.frames && room.attackAreaFrames / room.frames > policy.attackAreaFraction)
      failures.push(`scene ${room.scene}: attack area ${room.attackAreaFrames}/${room.frames} frames`);
  }
  for (const fight of metrics.fights) {
    if (fight.damage > Math.floor(fight.maxLife * policy.fightDamageFraction))
      failures.push(`${fight.name}: fight damage ${fight.damage}`);
    if (fight.completed !== true) failures.push(`${fight.name}: objective unfinished`);
    if (fight.frames && fight.attackAreaFrames / fight.frames > policy.attackAreaFraction)
      failures.push(`${fight.name}: attack area ${fight.attackAreaFrames}/${fight.frames} frames`);
  }
  if (metrics.strikes && metrics.connected / metrics.strikes < policy.hitFraction)
    failures.push(`connected ${metrics.connected}/${metrics.strikes} strikes`);
  if (metrics.healingItems > policy.healingItems) failures.push(`${metrics.healingItems} healing items used`);
  if (!metrics.frames) failures.push('empty segment');
  if (metrics.died) failures.push('Django fell');
  return { pass: failures.length === 0, failures };
}

export function newMetrics(frame, scene, player) {
  return { start: frame, scene, previousLife: player.life, frames: 0, rooms: [], fights: [], activeFight: null,
    strikes: [], attackAreaFrames: 0, combatFrames: 0, healingItems: 0, died: false };
}

export function sampleFrame(metrics, frame, scene, player, inDanger = false) {
  if (!metrics || !player?.maxLife || frame <= metrics.start) return;
  const { life, maxLife } = player;
  let room = metrics.rooms.at(-1);
  if (!room || room.scene !== scene) {
    room = { scene, maxLife, damage: 0, frames: 0, attackAreaFrames: 0 };
    metrics.rooms.push(room);
  }
  const damage = scene === metrics.scene ? Math.max(0, metrics.previousLife - life) : 0;
  const fight = metrics.fights[metrics.activeFight];
  room.damage += damage;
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
  return { start, frames, rooms, fights, combatFrames, attackAreaFrames, healingItems, died,
    strikes: strikes.length, connected: strikes.filter(s => s.hit).length, attacks: strikes };
}
