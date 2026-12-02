// Keep just beyond the first orbit, then step north as the thrown orb
// clears the northeast landing. The farther south tile catches its blast.
export function* evadeFirstOrbRing(p, boss, start) {
  const summon = 'Sabata_UpdateSummonSpinSequence';
  while (p.frame < start + 680) {
    if (p.observe().dialogue.open) {
      yield* p.tap('a', 8);
      yield* p.wait(18);
    } else {
      yield* p.wait(6);
    }
    if (boss()?.tell === summon && !(p.status().player?.flags & 0x40000)) break;
  }
  if (boss()?.tell !== summon || p.frame !== start + 650 || p.life !== 280) return false;

  const step = z => p.act('walk', { x: 3252, z, tolerance: 16, frames: 54 });
  p.caption('Step south outside the ring and wait for the blast');
  if (!(yield* step(1750)).ok) return false;
  yield* p.wait(start + 775 - p.frame);
  p.caption('Move back in as the first orb flies past');
  return (yield* step(1540)).ok && p.life === 280;
}
