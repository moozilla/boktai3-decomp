const cloudArmor = p => p.observe().enemies.find(e => e.kind === 'Armor' && e.type === 4);

export function* enterCloudArmorRoom(p) {
  const route = yield* p.navigate('CD23', { frames: 450, eventWait: 45 });
  if (!route.reached || p.scene !== 5524) return false;
  for (let i = 0; i < 64; i++) {
    const room = p.observe();
    if (room.enemies.some(e => e.kind === 'Armor' && e.type === 4) && room.player &&
        !(room.player.flags & 0x40000) && !room.dialogue.open) return true;
    if (room.dialogue.open) yield* p.tap('a', 16);
    else yield* p.wait(16);
  }
  return false;
}

// The kind-4 update in Armor_UpdateMeleeDecision aligns the wind attack with a world
// axis. Cross on the east edge, then meet the Armor as it starts to turn.
// Strike once at each opening and move off the line before the counter.
export function* counterCloudArmor(p) {
  const life = p.life;
  const intercept = function* (reach, frames) {
    return yield* p.until(() => {
      const boss = cloudArmor(p), pos = p.position;
      return boss?.vulnerable && boss.mode === 32 && boss.action === 37 &&
        Math.hypot(boss.x - pos.x, boss.z - pos.z) <= reach;
    }, frames);
  };
  const counter = function* (expected) {
    const boss = cloudArmor(p);
    if (!boss?.vulnerable || boss.mode !== 32) return false;
    yield* p.strike(boss);
    return p.life === life && cloudArmor(p)?.life === expected;
  };

  p.caption('Stay east as the armor advances');
  yield* p.hold('up+right', 142);
  p.caption('Strike during the turn, then step east');
  if (!(yield* counter(1801))) return false;
  yield* p.hold('down+right', 18);
  yield* p.wait(64);
  if (!(yield* counter(1682))) return false;
  yield* p.hold('down+right', 18);
  yield* p.wait(120);
  p.caption('Meet the next turn and cross behind the gust');
  if (!(yield* counter(1563))) return false;
  yield* p.hold('up+left', 44);
  for (const hp of [1444, 1325]) {
    if (!(yield* intercept(430, 170)) || !(yield* counter(hp))) return false;
  }
  p.caption('Five clean hits. Leave the westward wind lane');
  yield* p.hold('up', 42);
  return yield* p.until(() => cloudArmor(p)?.mode === 32, 140);
}
