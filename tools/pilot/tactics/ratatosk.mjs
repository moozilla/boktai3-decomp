export function* clearFirstVolley(p) {
  const start = p.frame;
  const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Ratatosk');
  const life = p.life;
  const walk = function* (x, z, frames) {
    return (yield* p.walkTo(x, z, { frames, tolerance: 20 })) && p.life === life;
  };
  p.caption('Take the west flank while Ratatosk is moving');
  if (!(yield* walk(1480, 2480, 120)) || !(yield* walk(1220, 2300, 120))) return false;
  if (!(yield* p.until(() => {
    const enemy = boss(), player = p.position;
    return enemy?.phase === 3 && enemy.sequence === 2 && enemy.vulnerable &&
      Math.hypot(enemy.x - player.x, enemy.z - player.z) <= 292;
  }, 195))) return false;

  p.caption('His volley opens the flank. Land one combo and reassess');
  for (const remaining of [3668, 3296]) {
    const enemy = boss();
    if (!enemy?.vulnerable || enemy.phase !== 3 || p.life !== life) return false;
    yield* p.strike(enemy, { combo: 3 });
    if (boss()?.life !== remaining || p.life !== life) return false;
  }
  p.caption('Back south to draw the falling shot away from the boss');
  if (!(yield* walk(1300, 2900, 85)) || p.frame > start + 460) return false;
  yield* p.wait(start + 460 - p.frame);
  const shot = p.observe().hazards.find(hazard => hazard.callback === 'SpriteActor_AdvanceContactState');
  if (!shot || shot.pos.y <= p.position.y || shot.pos.z < 2400) return false;

  p.caption('The shot is committed. Move east across its approach');
  if (!(yield* walk(1960, 2888, 85)) ||
      !(yield* p.until(() => boss()?.phase === 2, 45)) || p.life !== life) return false;
  p.caption('Six hits land. Ratatosk moves on and Django stays unharmed');
  return boss()?.life === 3296;
}
