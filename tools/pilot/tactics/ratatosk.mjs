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

export function* counterOrbit(p) {
  const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Ratatosk');
  const life = p.life;
  const walk = function* (x, z) {
    return (yield* p.walkTo(x, z, { frames: 140, tolerance: 20 })) && p.life === life;
  };
  const inReach = (phase, mode) => {
    const enemy = boss(), player = p.position;
    return enemy?.phase === phase && enemy.mode === mode && enemy.vulnerable &&
      Math.hypot(enemy.x - player.x, enemy.z - player.z) < 315;
  };
  p.caption('Go north of Ratatosk while he crosses the south lane');
  if (!(yield* walk(2350, 2530)) || !(yield* walk(3080, 2700)) ||
      !(yield* p.until(() => inReach(2, 4), 100))) return false;
  p.caption('Start the combo before his orbit volley fires');
  yield* p.strike(boss(), { combo: 3 });
  if (p.life !== life || boss()?.life !== 2924) return false;
  p.caption('Cross west before the shots can pull Django into the orbit');
  if (!(yield* walk(2250, 2520)) || !(yield* walk(1948, 2310)) ||
      !(yield* p.until(() => inReach(5, 4), 100))) return false;
  p.caption('Counter his second approach with two strikes');
  yield* p.strike(boss(), { combo: 2 });
  if (p.life !== life || boss()?.life !== 2681) return false;
  p.caption('Retreat south as Ratatosk reaches his next health phase');
  return (yield* walk(2140, 2830)) && boss()?.healthPhase === 1;
}

export function* counterClones(p) {
  const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Ratatosk');
  const life = p.life;
  const walk = function* (x, z) {
    return (yield* p.walkTo(x, z, { frames: 125, tolerance: 20 })) && p.life === life;
  };
  p.caption('Stay northwest of the last orbit volley');
  if (!(yield* walk(1940, 2490)) || !(yield* p.until(() => boss()?.phase === 2, 200))) return false;
  p.caption('Follow his westward move from the north side');
  if (!(yield* walk(1350, 2495)) ||
      !(yield* p.until(() => boss()?.phase === 4 && boss().vulnerable, 85))) return false;
  p.caption('Strike from the flank before the clone windup');
  yield* p.strike(boss(), { combo: 3 });
  if (p.life !== life || boss()?.life !== 2309 || boss().vulnerable) return false;
  p.caption('Wait through the closed collider before swinging again');
  if (!(yield* p.until(() => boss()?.phase === 4 && boss().vulnerable, 80))) return false;
  p.caption('Land the second combo, then step away from the clones');
  yield* p.strike(boss(), { combo: 3 });
  return p.life === life && boss()?.life === 1937 && (yield* walk(1760, 2480));
}
