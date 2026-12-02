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
  const lava = new Set(p.grid().cells.filter(c => c.flags === 0x48a).map(c => `${c.x},${c.z}`));
  yield* p.navigate('CD24', { avoidCells: lava, frames: 900, eventWait: 50 });
  return p.scene === 3949;
}
