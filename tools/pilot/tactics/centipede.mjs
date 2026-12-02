export function lavaCells(p) {
  return new Set(p.grid().cells.filter(c => c.flags === 0x48a).map(c => `${c.x},${c.z}`));
}

// CentipedeBody_BeginDirectedAttack commits the arc toward the player.
// Wait on the entry shelf until its head has moved south of the upper
// fork. The west corridor then separates Django from its segment trail.
export function* crossWestRamp(p) {
  p.caption('Wait above the Centipede for an opening on the west ramp');
  const clear = yield* p.until(() => {
    const head = p.observe().enemies.find(e => e.kind === 'Centipede');
    return head?.behavior === 2 && head.x <= 1962 && head.z >= 2124;
  }, 360);
  if (!clear) return false;
  p.caption('Take the west corridor around the lava');
  yield* p.navigate('CD24', { avoidCells: lavaCells(p), frames: 900, eventWait: 50 });
  return p.scene === 3949;
}

// From the north entrance, stay outside the fork while the Centipede
// starts its directional windup on the far side of the lava.
export function* returnAcrossLava(p) {
  const clear = yield* p.until(() => {
    const head = p.observe().enemies.find(e => e.kind === 'Centipede');
    return head?.control === 1 && head.stateFrame >= 47 && head.x >= 1773;
  }, 180);
  if (!clear) return false;
  yield* p.navigate('CD24', { avoidCells: lavaCells(p), frames: 1800, depth: 4, beam: 3, eventWait: 55 });
  return p.scene === 3949;
}
