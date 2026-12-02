export function* clearPirateSlimes(p) {
  const slimes = () => p.observe().enemies.filter(actor => actor.kind === 'Slime');
  const life = p.life;
  const walk = function* (x, z) {
    return (yield* p.walkTo(x, z, { frames: 100, tolerance: 18 })) && p.life === life;
  };
  const strike = function* (target, tells, combo, range) {
    if (!target || target.hitLock || !tells.includes(target.tell) ||
        Math.hypot(target.x - p.position.x, target.z - p.position.z) >= range) return false;
    yield* p.strike(target, { combo });
    return p.life === life && !slimes().some(actor => actor.id === target.id);
  };
  const at = (x, z) => slimes().find(actor => actor.x === x && actor.z === z);

  p.caption('Approach while the north Slime is waiting');
  if (!(yield* walk(1680, 1100)) || !(yield* walk(1440, 1180)) ||
      !(yield* strike(at(1408, 1408), ['Slime_PlayWaitAnimation'], 2, 245))) return false;
  p.caption('Give the small Slime room, then meet its roll');
  if (!(yield* walk(1440, 1400)) ||
      !(yield* strike(slimes().find(actor => actor.life === 5), ['Slime_ResetAnimation'], 1, 190)))
    return false;
  p.caption('Clear the last two Slimes before gripping the coffin');
  if (!(yield* walk(1450, 1830)) ||
      !(yield* strike(at(1664, 1920), ['Slime_TickWaitTimer'], 2, 245)) ||
      !(yield* walk(1400, 2210)) ||
      !(yield* strike(at(1408, 2432), ['Slime_PlayWaitAnimation'], 2, 250))) return false;
  return slimes().length === 0;
}
